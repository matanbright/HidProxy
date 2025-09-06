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



#pragma once

#include <cinttypes>
#include "../../components/tusb/tusb_hid_proxy.hpp"
#include "../../components/btstack/btstack_hid_host.hpp"
#include "../../components/led.hpp"
#include "../../data_types/hid_connection_request.hpp"
#include "../../data_types/hid_report_descriptor.hpp"
#include "../../data_types/hid_report.hpp"


class HidDongleRunning
{
    private:
        static constexpr uint32_t USB_HOST_WAKEUP_TIMEOUT_IN_MILLISECONDS = 5000;
        static constexpr uint32_t HID_REPORT_DESCRIPTOR_MISMATCH_INDICATION_TIME_IN_MILLISECONDS = 2000;
        static constexpr Led::Behavior LED_BEHAVIOR__WHEN_THERE_IS_AN_ERROR =       { Led::Color::RED,  250  };
        static constexpr Led::Behavior LED_BEHAVIOR__WHEN_DEVICE_IS_NOT_CONNECTED = { Led::Color::BLUE, 1000 };
        static constexpr Led::Behavior LED_BEHAVIOR__WHEN_DEVICE_IS_CONNECTED =     { Led::Color::BLUE, 0    };

    public:
        static void start();
    
    private:
        static bool initialize_tusb_hid_proxy();
        static void initialize_btstack_hid_host();
        static void start_hid_dongle_run_task();
        static void update_led_state(bool there_is_an_error = false);
        static void on_tusb_hid_proxy_usb_host_connected_event();
        static void on_tusb_hid_proxy_usb_host_disconnected_event();
        static void on_tusb_hid_proxy_hid_report_received_event(const HidReport& hid_report);
        static void on_btstack_hid_host_hid_connection_request_received_event(HidConnectionRequest& hid_connection_request);
        static void on_btstack_hid_host_hid_connection_opened_event();
        static void on_btstack_hid_host_hid_report_descriptor_received_event(const HidReportDescriptor& hid_report_descriptor);
        static void on_btstack_hid_host_hid_report_received_event(const HidReport& hid_report);
        static void on_btstack_hid_host_hid_connection_closed_event();

    private:
        HidDongleRunning() = delete;
        ~HidDongleRunning() = delete;
};
