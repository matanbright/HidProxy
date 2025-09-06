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



#include "btstack_hid_host.hpp"
#include "../../data_types/bluetooth_address.hpp"


volatile bool BtstackHidHost::initialized = false;

volatile BtstackHidHost::State BtstackHidHost::state;

btstack_packet_callback_registration_t BtstackHidHost::hci_event_callback_registration;

uint8_t BtstackHidHost::hid_report_descriptor_storage[];

volatile BtstackHidHost::HidDeviceState BtstackHidHost::hid_device_state;

uint16_t BtstackHidHost::connected_hid_device_cid;

volatile bool BtstackHidHost::hid_device_is_ready;

BtstackHidHost::OnHidConnectionRequestReceivedEvent* BtstackHidHost::on_hid_connection_request_received_event;

BtstackHidHost::OnHidConnectionOpenedEvent* BtstackHidHost::on_hid_connection_opened_event;

BtstackHidHost::OnHidReportDescriptorReceivedEvent* BtstackHidHost::on_hid_report_descriptor_received_event;

BtstackHidHost::OnHidReportReceivedEvent* BtstackHidHost::on_hid_report_received_event;

BtstackHidHost::OnHidConnectionClosedEvent* BtstackHidHost::on_hid_connection_closed_event;

void BtstackHidHost::init(OnHidConnectionRequestReceivedEvent* on_hid_connection_request_received_event,
                          OnHidConnectionOpenedEvent* on_hid_connection_opened_event,
                          OnHidReportDescriptorReceivedEvent* on_hid_report_descriptor_received_event,
                          OnHidReportReceivedEvent* on_hid_report_received_event,
                          OnHidConnectionClosedEvent* on_hid_connection_closed_event)
{
    if (!initialized)
    {
        state = State::NOT_RUNNING;
        hci_event_callback_registration =
        {
            .callback = &on_packet_received_event
        };
        hid_device_state = HidDeviceState::NOT_CONNECTED;
        connected_hid_device_cid = 0;
        hid_device_is_ready = false;
        BtstackHidHost::on_hid_connection_request_received_event = on_hid_connection_request_received_event;
        BtstackHidHost::on_hid_connection_opened_event = on_hid_connection_opened_event;
        BtstackHidHost::on_hid_report_descriptor_received_event = on_hid_report_descriptor_received_event;
        BtstackHidHost::on_hid_report_received_event = on_hid_report_received_event;
        BtstackHidHost::on_hid_connection_closed_event = on_hid_connection_closed_event;
        initialized = true;
    }
}

void BtstackHidHost::deinit()
{
    if (initialized)
    {
        stop();
        initialized = false;
    }
}

void BtstackHidHost::start()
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
        gap_ssp_set_auto_accept(false);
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
        state = State::NOT_RUNNING;
    }
}

void BtstackHidHost::stop()
{
    if (initialized && state == State::RUNNING)
    {
        state = State::BEING_STOPPED;
        btstack_run_loop_trigger_exit();
        while (state != State::NOT_RUNNING);
    }
}

bool BtstackHidHost::is_hid_device_connected()
{
    return (hid_device_state == HidDeviceState::CONNECTED);
}

void BtstackHidHost::send_hid_report_to_hid_device(const HidReport& hid_report)
{
    if (initialized && state == State::RUNNING)
    {
        if (hid_device_state == HidDeviceState::CONNECTED && hid_device_is_ready)
        {
            uint8_t report_id = hid_report.get_report_id();
            const uint8_t* report_data = hid_report.get_data();
            uint16_t report_data_size = hid_report.get_data_size();
            hid_host_send_report(
                connected_hid_device_cid,
                report_id,
                report_data,
                report_data_size
            );
        }
    }
}

void BtstackHidHost::disconnect_hid_device()
{
    if (initialized && state == State::RUNNING)
    {
        if (hid_device_state == HidDeviceState::CONNECTED)
        {
            hid_device_state = HidDeviceState::BEING_DISCONNECTED;
            hid_host_disconnect(connected_hid_device_cid);
        }
    }
}

void BtstackHidHost::on_packet_received_event(uint8_t packet_type, uint16_t channel, uint8_t* packet, uint16_t size)
{
    if (packet_type == HCI_EVENT_PACKET)
    {
        uint8_t hci_event = hci_event_packet_get_type(packet);
        switch (hci_event)
        {
            case HCI_EVENT_HID_META:
            {
                uint8_t hid_event = hci_event_hid_meta_get_subevent_code(packet);
                switch (hid_event)
                {
                    case HID_SUBEVENT_INCOMING_CONNECTION:
                    {
                        uint16_t hid_cid = hid_subevent_incoming_connection_get_hid_cid(packet);
                        if (on_hid_connection_request_received_event != nullptr)
                        {
                            bd_addr_t address;
                            hid_subevent_incoming_connection_get_address(packet, address);
                            BluetoothAddress hid_device_address((BluetoothAddress::AddressBytes&)address);
                            HidConnectionRequest hid_connection_request(hid_device_address);
                            (*on_hid_connection_request_received_event)(hid_connection_request);
                            bool hid_report_mode_is_allowed;
                            if (hid_connection_request.is_accepted(&hid_report_mode_is_allowed))
                            {
                                hid_host_accept_connection(
                                    hid_cid,
                                    (hid_report_mode_is_allowed ?
                                        HID_PROTOCOL_MODE_REPORT_WITH_FALLBACK_TO_BOOT :
                                        HID_PROTOCOL_MODE_BOOT)
                                );
                                break;
                            }
                        }
                        hid_host_decline_connection(hid_cid);
                        break;
                    }
                    case HID_SUBEVENT_CONNECTION_OPENED:
                    {
                        uint16_t hid_cid = hid_subevent_connection_opened_get_hid_cid(packet);
                        connected_hid_device_cid = hid_cid;
                        hid_device_state = HidDeviceState::CONNECTED;
                        if (on_hid_connection_opened_event != nullptr)
                            (*on_hid_connection_opened_event)();
                        break;
                    }
                    case HID_SUBEVENT_DESCRIPTOR_AVAILABLE:
                    {
                        if (on_hid_report_descriptor_received_event != nullptr)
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
                            (*on_hid_report_descriptor_received_event)(hid_report_descriptor);
                        }
                        hid_device_is_ready = true;
                        break;
                    }
                    case HID_SUBEVENT_REPORT:
                    {
                        if (hid_device_is_ready)
                        {
                            if (on_hid_report_received_event != nullptr)
                            {
                                /**
                                 * Note: The first byte in the data is not part of the report.
                                 */
                                const uint8_t* report = hid_subevent_report_get_report(packet) + 1;
                                uint16_t report_len = hid_subevent_report_get_report_len(packet) - 1;
                                /**
                                 * Note: The first byte in the report's data is the report-ID.
                                 */
                                HidReport hid_report(report[0], report + 1, report_len - 1);
                                (*on_hid_report_received_event)(hid_report);
                            }
                        }
                        break;
                    }
                    case HID_SUBEVENT_CONNECTION_CLOSED:
                    {
                        hid_device_is_ready = false;
                        hid_device_state = HidDeviceState::NOT_CONNECTED;
                        connected_hid_device_cid = 0;
                        if (on_hid_connection_closed_event != nullptr)
                            (*on_hid_connection_closed_event)();
                        break;
                    }
                }
                break;
            }
        }
    }
}
