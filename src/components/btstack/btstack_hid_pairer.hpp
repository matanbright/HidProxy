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

#include <cstdlib>
#include <cinttypes>
#include <pico/time.h>
#include <btstack.h>
#include "../../data_types/hid_report_descriptor.hpp"
#include "../../data_types/bluetooth_address.hpp"
#include "../../data_types/bluetooth_device.hpp"
#include "../../data_types/bluetooth_inquiry_result.hpp"


/**
 * Important Note: Before using this class, you must initialize the CYW43 SoC by calling the
 *                 'cyw43_arch_init' function (which is located in '<pico/cyw43_arch.h>').
 */
class BtstackHidPairer
{
    private:
        enum class State
        {
            NOT_RUNNING,
            RUNNING,
            BEING_STOPPED
        };
    public:
        typedef void OnHidDevicesScanningEndedEvent(const BluetoothDevice* const*, uint8_t);
        typedef void OnHidDevicePairingEndedEvent(bool, const BluetoothAddress&, const HidReportDescriptor*);
    
    private:
        static constexpr char DEVICE_NAME[] = "Bluetooth<->USB HID Proxy";
        static constexpr uint16_t MAX_FOUND_HID_DEVICE_COUNT = 256;
        static constexpr uint8_t BLUETOOTH_INQUIRY_DURATION_IN_SECONDS = 5;
        static constexpr uint32_t BLUETOOTH_HID_DEVICE_CLASS_CODE = 0x500;
        static constexpr uint32_t HID_DEVICE_PAIRING_TIMEOUT_IN_MILLISECONDS = 10000;

    private:
        static volatile bool initialized;
        static volatile State state;
        static btstack_packet_callback_registration_t hci_event_callback_registration;
        static uint8_t hid_report_descriptor_storage[HidReportDescriptor::MAX_DATA_SIZE];
        static BluetoothInquiryResult* hid_device_inquiry_results[MAX_FOUND_HID_DEVICE_COUNT];
        static uint8_t hid_device_inquiry_result_count;
        static BluetoothDevice* found_hid_devices[MAX_FOUND_HID_DEVICE_COUNT];
        static uint8_t found_hid_device_count;
        static const BluetoothDevice* hid_device_being_paired;
        static alarm_id_t hid_device_pairing_timer_id;
        static OnHidDevicesScanningEndedEvent* on_hid_devices_scanning_ended_event;
        static OnHidDevicePairingEndedEvent* on_hid_device_pairing_ended_event;

    public:
        static void init(OnHidDevicesScanningEndedEvent* on_hid_devices_scanning_ended_event = nullptr,
                         OnHidDevicePairingEndedEvent* on_hid_device_pairing_ended_event = nullptr);
        static void deinit();
        static void run();
        static void abort(bool do_not_wait = false);
        static void initiate_hid_device_pairing(const BluetoothDevice& hid_device);
    private:
        static void request_device_name(const BluetoothInquiryResult& bluetooth_inquiry_result);
        static void clear_memory();
        static void on_initialized_event();
        static void on_terminating_event();
        static void on_packet_received_event(uint8_t packet_type, uint16_t channel, uint8_t* packet, uint16_t size);
        static void on_hid_device_pairing_ending_event(bool pairing_is_successful,
                                                       const HidReportDescriptor* hid_report_descriptor = nullptr);
        
    private:
        BtstackHidPairer() = delete;
        ~BtstackHidPairer() = delete;
};
