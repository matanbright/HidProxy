/*
 * MIT License
 * 
 * Copyright © 2025 Matan Brightbert.
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */



#include "btstack_hid_pairer.hpp"


volatile bool BtstackHidPairer::initialized = false;

volatile BtstackHidPairer::State BtstackHidPairer::state;

btstack_packet_callback_registration_t BtstackHidPairer::hci_event_callback_registration;

uint8_t BtstackHidPairer::hid_report_descriptor_storage[];

BluetoothInquiryResult* BtstackHidPairer::hid_device_inquiry_results[];

uint8_t BtstackHidPairer::hid_device_inquiry_result_count;

BluetoothDevice* BtstackHidPairer::found_hid_devices[];

uint8_t BtstackHidPairer::found_hid_device_count;

const BluetoothDevice* BtstackHidPairer::hid_device_being_paired;

alarm_id_t BtstackHidPairer::hid_device_pairing_timer_id;

BtstackHidPairer::OnHidDevicesScanningEndedEvent* BtstackHidPairer::on_hid_devices_scanning_ended_event;

BtstackHidPairer::OnHidDevicePairingEndedEvent* BtstackHidPairer::on_hid_device_pairing_ended_event;

void BtstackHidPairer::init(OnHidDevicesScanningEndedEvent* on_hid_devices_scanning_ended_event,
                            OnHidDevicePairingEndedEvent* on_hid_device_pairing_ended_event)
{
    if (!initialized)
    {
        state = State::NOT_RUNNING;
        hci_event_callback_registration =
        {
            .callback = &on_packet_received_event
        };
        hid_device_inquiry_result_count = 0;
        found_hid_device_count = 0;
        hid_device_being_paired = nullptr;
        hid_device_pairing_timer_id = 0;
        BtstackHidPairer::on_hid_devices_scanning_ended_event = on_hid_devices_scanning_ended_event;
        BtstackHidPairer::on_hid_device_pairing_ended_event = on_hid_device_pairing_ended_event;
        initialized = true;
    }
}

void BtstackHidPairer::deinit()
{
    if (initialized)
    {
        abort();
        initialized = false;
    }
}

void BtstackHidPairer::run()
{
    if (initialized && state == State::NOT_RUNNING)
    {
        state = State::RUNNING;
        hci_set_master_slave_policy(HCI_ROLE_MASTER);
        hci_add_event_handler(&hci_event_callback_registration);
        l2cap_init();
        gap_set_local_name(DEVICE_NAME);
        gap_set_allow_role_switch(true);
        gap_discoverable_control(false);
        gap_ssp_set_auto_accept(true);
        gap_set_default_link_policy_settings(
            (LM_LINK_POLICY_ENABLE_SNIFF_MODE |
             LM_LINK_POLICY_ENABLE_ROLE_SWITCH)
        );
        hid_host_init(
            hid_report_descriptor_storage,
            sizeof(hid_report_descriptor_storage)
        );
        hid_host_register_packet_handler(&on_packet_received_event);
        hci_power_control(HCI_POWER_ON);
        btstack_run_loop_execute();
        hci_power_control(HCI_POWER_OFF);
        hid_host_deinit();
        l2cap_deinit();
        clear_memory();
        state = State::NOT_RUNNING;
    }
}

void BtstackHidPairer::abort(bool do_not_wait)
{
    if (initialized && state == State::RUNNING)
    {
        state = State::BEING_STOPPED;
        btstack_run_loop_trigger_exit();
        if (!do_not_wait)
            while (state != State::NOT_RUNNING);
    }
}

void BtstackHidPairer::initiate_hid_device_pairing(const BluetoothDevice& hid_device)
{
    if (initialized && state == State::RUNNING)
    {
        if (hid_device_being_paired == nullptr)
        {
            hid_device_being_paired = &hid_device;
            const BluetoothAddress& hid_device_address = hid_device.get_address();
            uint16_t hid_cid; // Ignored
            hid_host_connect(
                (uint8_t*)hid_device_address.get_bytes(),
                HID_PROTOCOL_MODE_REPORT_WITH_FALLBACK_TO_BOOT,
                &hid_cid
            );
            hid_device_pairing_timer_id = add_alarm_in_ms(
                HID_DEVICE_PAIRING_TIMEOUT_IN_MILLISECONDS,
                [](alarm_id_t id, void* user_data)
                {
                    abort(true);
                    return (int64_t)0;
                },
                nullptr,
                false
            );
        }
    }
}

void BtstackHidPairer::request_device_name(const BluetoothInquiryResult& bluetooth_inquiry_result)
{
    const BluetoothAddress& device_address = bluetooth_inquiry_result.get_device_address();
    uint8_t page_scan_repetition_mode = bluetooth_inquiry_result.get_page_scan_repetition_mode();
    uint16_t clock_offset = bluetooth_inquiry_result.get_clock_offset();
    gap_remote_name_request(
        device_address.get_bytes(),
        page_scan_repetition_mode,
        clock_offset
    );
}

void BtstackHidPairer::clear_memory()
{
    for (BluetoothInquiryResult* hid_device_inquiry_result : hid_device_inquiry_results)
    {
        if (hid_device_inquiry_result != nullptr)
        {
            delete hid_device_inquiry_result;
            hid_device_inquiry_result = nullptr;
        }
    }
    hid_device_inquiry_result_count = 0;
    for (BluetoothDevice* found_hid_device : found_hid_devices)
    {
        if (found_hid_device != nullptr)
        {
            delete found_hid_device;
            found_hid_device = nullptr;
        }
    }
    found_hid_device_count = 0;
    hid_device_being_paired = nullptr;
}

void BtstackHidPairer::on_initialized_event()
{
    gap_inquiry_start(BLUETOOTH_INQUIRY_DURATION_IN_SECONDS);
}

void BtstackHidPairer::on_terminating_event()
{
    gap_inquiry_stop();
    if (hid_device_being_paired != nullptr)
        on_hid_device_pairing_ending_event(false);
}

void BtstackHidPairer::on_packet_received_event(uint8_t packet_type, uint16_t channel, uint8_t* packet, uint16_t size)
{
    if (packet_type == HCI_EVENT_PACKET)
    {
        uint8_t hci_event = hci_event_packet_get_type(packet);
        switch (hci_event)
        {
            case BTSTACK_EVENT_STATE:
            {
                uint8_t hci_state = btstack_event_state_get_state(packet);
                switch (hci_state)
                {
                    case HCI_STATE_WORKING:
                    {
                        on_initialized_event();
                        break;
                    }
                    case HCI_STATE_HALTING:
                    {
                        on_terminating_event();
                        break;
                    }
                }
                break;
            }
            case GAP_EVENT_INQUIRY_RESULT:
            {
                if (hid_device_inquiry_result_count < count_of(hid_device_inquiry_results))
                {
                    uint32_t class_of_device = gap_event_inquiry_result_get_class_of_device(packet);
                    if ((class_of_device & BLUETOOTH_HID_DEVICE_CLASS_CODE) == BLUETOOTH_HID_DEVICE_CLASS_CODE)
                    {
                        bd_addr_t bd_addr;
                        gap_event_inquiry_result_get_bd_addr(packet, bd_addr);
                        uint8_t page_scan_repetition_mode = gap_event_inquiry_result_get_page_scan_repetition_mode(packet);
                        uint16_t clock_offset = gap_event_inquiry_result_get_clock_offset(packet);
                        BluetoothAddress hid_device_address((BluetoothAddress::AddressBytes&)bd_addr);
                        BluetoothInquiryResult* hid_device_inquiry_result = new BluetoothInquiryResult(
                            hid_device_address,
                            page_scan_repetition_mode,
                            clock_offset
                        );
                        hid_device_inquiry_results[hid_device_inquiry_result_count++] = hid_device_inquiry_result;
                    }
                }
                break;
            }
            case GAP_EVENT_INQUIRY_COMPLETE:
            {
                if (hid_device_inquiry_result_count > 0)
                {
                    BluetoothInquiryResult* last_hid_device_inquiry_result =
                        hid_device_inquiry_results[hid_device_inquiry_result_count - 1];
                    request_device_name(*last_hid_device_inquiry_result);
                }
                else
                {
                    if (on_hid_devices_scanning_ended_event != nullptr)
                        (*on_hid_devices_scanning_ended_event)(nullptr, 0);
                    abort(true);
                }
                break;
            }
            case HCI_EVENT_REMOTE_NAME_REQUEST_COMPLETE:
            {
                bd_addr_t bd_addr;
                hci_event_remote_name_request_complete_get_bd_addr(packet, bd_addr);
                const char* remote_name = hci_event_remote_name_request_complete_get_remote_name(packet);
                BluetoothAddress found_hid_device_address((BluetoothAddress::AddressBytes&)bd_addr);
                BluetoothDevice* found_hid_device = new BluetoothDevice(
                    found_hid_device_address,
                    remote_name
                );
                found_hid_devices[found_hid_device_count++] = found_hid_device;
                delete hid_device_inquiry_results[hid_device_inquiry_result_count - 1];
                hid_device_inquiry_results[hid_device_inquiry_result_count - 1] = nullptr;
                hid_device_inquiry_result_count--;
                if (hid_device_inquiry_result_count > 0)
                {
                    BluetoothInquiryResult* last_hid_device_inquiry_result =
                        hid_device_inquiry_results[hid_device_inquiry_result_count - 1];
                    request_device_name(*last_hid_device_inquiry_result);
                }
                else
                {
                    if (on_hid_devices_scanning_ended_event != nullptr)
                    {
                        (*on_hid_devices_scanning_ended_event)(
                            found_hid_devices,
                            found_hid_device_count
                        );
                    }
                    if (hid_device_being_paired == nullptr)
                        abort(true);
                }
                break;
            }
            case HCI_EVENT_HID_META:
            {
                uint8_t hid_event = hci_event_hid_meta_get_subevent_code(packet);
                switch (hid_event)
                {
                    case HID_SUBEVENT_INCOMING_CONNECTION:
                    {
                        uint16_t hid_cid = hid_subevent_incoming_connection_get_hid_cid(packet);
                        hid_host_decline_connection(hid_cid);
                        break;
                    }
                    case HID_SUBEVENT_CONNECTION_OPENED:
                    {
                        uint16_t hid_cid = hid_subevent_connection_opened_get_hid_cid(packet);
                        hid_host_disconnect(hid_cid);
                        break;
                    }
                    case HID_SUBEVENT_DESCRIPTOR_AVAILABLE:
                    {
                        if (hid_device_being_paired != nullptr)
                        {
                            uint8_t status = hid_subevent_descriptor_available_get_status(packet);
                            bool available = (status == ERROR_CODE_SUCCESS);
                            const uint8_t* descriptor_data = nullptr;
                            uint16_t descriptor_len = 0;
                            if (available)
                            {
                                uint16_t hid_cid = hid_subevent_descriptor_available_get_hid_cid(packet);
                                descriptor_data = hid_descriptor_storage_get_descriptor_data(hid_cid);
                                descriptor_len = hid_descriptor_storage_get_descriptor_len(hid_cid);
                            }
                            HidReportDescriptor hid_report_descriptor(descriptor_data, descriptor_len);
                            on_hid_device_pairing_ending_event(true, &hid_report_descriptor);
                            abort(true);
                        }
                        break;
                    }
                }
                break;
            }
        }
    }
}

void BtstackHidPairer::on_hid_device_pairing_ending_event(bool pairing_is_successful,
                                                          const HidReportDescriptor* hid_report_descriptor)
{
    const BluetoothDevice& hid_device = *hid_device_being_paired;
    hid_device_being_paired = nullptr;
    const BluetoothAddress& hid_device_address = hid_device.get_address();
    cancel_alarm(hid_device_pairing_timer_id);
    hid_device_pairing_timer_id = 0;
    if (on_hid_device_pairing_ended_event != nullptr)
    {
        (*on_hid_device_pairing_ended_event)(
            pairing_is_successful,
            hid_device_address,
            hid_report_descriptor
        );
    }
}
