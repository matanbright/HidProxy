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



#include "hid_dongle_running.hpp"
#include <pico/time.h>
#include <pico/multicore.h>
#include <pico/cyw43_arch.h>
#include "../../components/storage.hpp"
#include "../../data_types/bluetooth_address.hpp"


void HidDongleRunning::start()
{
    if (!initialize_tusb_hid_proxy())
    {
        update_led_state(true);
        while (true)
            sleep_ms(UINT32_MAX);
    }
    initialize_btstack_hid_host();
    multicore_launch_core1(TusbHidProxy::start);
    sleep_ms(1000);
    cyw43_arch_init();
    sleep_ms(100);
    start_hid_dongle_run_task();
    cyw43_arch_deinit();
    TusbHidProxy::stop();
    multicore_reset_core1();
    BtstackHidHost::deinit();
    TusbHidProxy::deinit();
    Led::turn_off();
}

bool HidDongleRunning::initialize_tusb_hid_proxy()
{
    bool succeeded = false;
    uint8_t* cached_hid_report_descriptor_data = new uint8_t[HidReportDescriptor::MAX_DATA_SIZE];
    uint16_t cached_hid_report_descriptor_data_size =
        Storage::retrieve_cached_hid_report_descriptor_data(
            cached_hid_report_descriptor_data,
            HidReportDescriptor::MAX_DATA_SIZE
        );
    if (cached_hid_report_descriptor_data_size > 0)
    {
        HidReportDescriptor cached_hid_report_descriptor(
            cached_hid_report_descriptor_data,
            cached_hid_report_descriptor_data_size
        );
        TusbHidProxy::init(
            cached_hid_report_descriptor,
            true,
            &on_tusb_hid_proxy_usb_host_connected_event,
            &on_tusb_hid_proxy_usb_host_disconnected_event,
            &on_tusb_hid_proxy_hid_report_received_event
        );
        succeeded = true;
    }
    delete [] cached_hid_report_descriptor_data;
    return succeeded;
}

void HidDongleRunning::initialize_btstack_hid_host()
{
    BtstackHidHost::init(
        &on_btstack_hid_host_hid_connection_request_received_event,
        &on_btstack_hid_host_hid_connection_opened_event,
        &on_btstack_hid_host_hid_report_descriptor_received_event,
        &on_btstack_hid_host_hid_report_received_event,
        &on_btstack_hid_host_hid_connection_closed_event
    );
}

void HidDongleRunning::start_hid_dongle_run_task()
{
    BtstackHidHost::start();
}

void HidDongleRunning::update_led_state(bool there_is_an_error)
{
    if (there_is_an_error)
        Led::turn_on(LED_BEHAVIOR__WHEN_THERE_IS_AN_ERROR);
    else
    {
        if (BtstackHidHost::is_hid_device_connected())
            Led::turn_on(LED_BEHAVIOR__WHEN_DEVICE_IS_CONNECTED);
        else
        {
            if (TusbHidProxy::is_usb_host_connected())
                Led::turn_on(LED_BEHAVIOR__WHEN_DEVICE_IS_NOT_CONNECTED);
            else
                Led::turn_off();
        }
    }
}

void HidDongleRunning::on_tusb_hid_proxy_usb_host_connected_event()
{
    update_led_state();
}

void HidDongleRunning::on_tusb_hid_proxy_usb_host_disconnected_event()
{
    BtstackHidHost::disconnect_hid_device();
    update_led_state();
}

void HidDongleRunning::on_tusb_hid_proxy_hid_report_received_event(const HidReport& hid_report)
{
    if (BtstackHidHost::is_hid_device_connected())
    {
        if (TusbHidProxy::is_usb_host_operating_in_hid_report_mode())
            BtstackHidHost::send_hid_report_to_hid_device(hid_report);
        else
        {
            /**
             * Note: When the USB host doesn't operate in HID report mode, the report-ID in incoming USB HID reports is always zero.
             *       Since Bluetooth HID reports must always contain a non-zero report-ID, we must "restore" the report-ID
             *       in incoming USB HID reports before sending them to the Bluetooth device.
             *       Since in boot mode we only support keyboards, we set the report-ID to the standard keyboards one.
             */
            HidReport bluetooth_compatible_hid_boot_report(
                HidReportDescriptor::DEFAULT_KEYBOARD_REPORT_ID,
                hid_report.get_data(),
                hid_report.get_data_size()
            );
            BtstackHidHost::send_hid_report_to_hid_device(bluetooth_compatible_hid_boot_report);
        }
    }
}

void HidDongleRunning::on_btstack_hid_host_hid_connection_request_received_event(HidConnectionRequest& hid_connection_request)
{
    const BluetoothAddress& device_address = hid_connection_request.get_device_address();
    BluetoothAddress paired_device_address = Storage::retrieve_paired_device_address();
    if (device_address.equals(paired_device_address))
    {
        hid_connection_request.accept(
            TusbHidProxy::is_usb_host_operating_in_hid_report_mode()
        );
    }
}

void HidDongleRunning::on_btstack_hid_host_hid_connection_opened_event()
{
    update_led_state();
    if (!TusbHidProxy::is_usb_host_connected())
    {
        if (!TusbHidProxy::wake_usb_host(USB_HOST_WAKEUP_TIMEOUT_IN_MILLISECONDS))
            BtstackHidHost::disconnect_hid_device();
    }
}

void HidDongleRunning::on_btstack_hid_host_hid_report_descriptor_received_event(const HidReportDescriptor& hid_report_descriptor)
{
    if (TusbHidProxy::is_usb_host_operating_in_hid_report_mode())
    {
        const uint8_t* hid_report_descriptor_data = hid_report_descriptor.get_data();
        uint16_t hid_report_descriptor_data_size = hid_report_descriptor.get_data_size();
        const uint8_t* current_hid_report_descriptor_data = TusbHidProxy::get_hid_report_descriptor_data();
        if (
            memcmp(
                hid_report_descriptor_data,
                current_hid_report_descriptor_data,
                hid_report_descriptor_data_size
            ) != 0
        )
        {
            update_led_state(true);
            sleep_ms(HID_REPORT_DESCRIPTOR_MISMATCH_INDICATION_TIME_IN_MILLISECONDS);
            BtstackHidHost::disconnect_hid_device();
        }
    }
}

void HidDongleRunning::on_btstack_hid_host_hid_report_received_event(const HidReport& hid_report)
{
    if (TusbHidProxy::is_usb_host_connected())
    {
        if (TusbHidProxy::is_usb_host_operating_in_hid_report_mode())
            TusbHidProxy::send_hid_report_to_usb_host(hid_report);
        else
        {
            /**
             * Note: When the USB host doesn't operate in HID report mode, the report-ID in sent USB HID reports must always be zero.
             *       Since Bluetooth HID reports always contain a non-zero report-ID, we must "zeroize" the report-ID in the
             *       incoming Bluetooth HID reports before sending them to the USB host.
             */
            HidReport usb_compatible_hid_boot_report(
                0,
                hid_report.get_data(),
                hid_report.get_data_size()
            );
            TusbHidProxy::send_hid_report_to_usb_host(usb_compatible_hid_boot_report);
        }
    }
}

void HidDongleRunning::on_btstack_hid_host_hid_connection_closed_event()
{
    update_led_state();
}
