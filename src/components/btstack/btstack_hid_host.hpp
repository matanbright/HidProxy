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
#include <btstack.h>
#include "../../data_types/hid_connection_request.hpp"
#include "../../data_types/hid_report_descriptor.hpp"
#include "../../data_types/hid_report.hpp"


/**
 * Important Note: Before using this class, you must initialize the CYW43 SoC by calling the
 *                 'cyw43_arch_init' function (which is located in '<pico/cyw43_arch.h>').
 */
class BtstackHidHost
{
    private:
        enum class State
        {
            NOT_RUNNING,
            RUNNING,
            BEING_STOPPED
        };
        enum class HidDeviceState
        {
            NOT_CONNECTED,
            CONNECTED,
            BEING_DISCONNECTED
        };
    public:
        typedef void OnHidConnectionRequestReceivedEvent(HidConnectionRequest&);
        typedef void OnHidConnectionOpenedEvent();
        typedef void OnHidReportDescriptorReceivedEvent(const HidReportDescriptor&);
        typedef void OnHidReportReceivedEvent(const HidReport&);
        typedef void OnHidConnectionClosedEvent();
    
    private:
        static constexpr char DEVICE_NAME[] = "Bluetooth<->USB HID Proxy";
    
    private:
        static volatile bool initialized;
        static volatile State state;
        static btstack_packet_callback_registration_t hci_event_callback_registration;
        static uint8_t hid_report_descriptor_storage[HidReportDescriptor::MAX_DATA_SIZE];
        static volatile HidDeviceState hid_device_state;
        static uint16_t connected_hid_device_cid;
        static volatile bool hid_device_is_ready;
        static OnHidConnectionRequestReceivedEvent* on_hid_connection_request_received_event;
        static OnHidConnectionOpenedEvent* on_hid_connection_opened_event;
        static OnHidReportDescriptorReceivedEvent* on_hid_report_descriptor_received_event;
        static OnHidReportReceivedEvent* on_hid_report_received_event;
        static OnHidConnectionClosedEvent* on_hid_connection_closed_event;

    public:
        static void init(OnHidConnectionRequestReceivedEvent* on_hid_connection_request_received_event = nullptr,
                         OnHidConnectionOpenedEvent* on_hid_connection_opened_event = nullptr,
                         OnHidReportDescriptorReceivedEvent* on_hid_report_descriptor_received_event = nullptr,
                         OnHidReportReceivedEvent* on_hid_report_received_event = nullptr,
                         OnHidConnectionClosedEvent* on_hid_connection_closed_event = nullptr);
        static void deinit();
        static void start();
        static void stop();
        static bool is_hid_device_connected();
        static void send_hid_report_to_hid_device(const HidReport& hid_report);
        static void disconnect_hid_device();
    private:
        static void on_packet_received_event(uint8_t packet_type, uint16_t channel, uint8_t* packet, uint16_t size);
        
    private:
        BtstackHidHost() = delete;
        ~BtstackHidHost() = delete;
};
