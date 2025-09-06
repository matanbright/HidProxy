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
#include <tusb.h>
#include "../../data_types/hid_report_descriptor.hpp"
#include "../../data_types/hid_report.hpp"


class TusbHidProxy
{
    private:
        typedef tusb_desc_device_t DeviceDescriptor;
        struct StringDescriptor
        {
            uint8_t bLength;
            uint8_t bDescriptorType;
            uint16_t bString[256];
        };
        enum class State
        {
            NOT_RUNNING,
            RUNNING,
            BEING_STOPPED
        };
        enum class StringId
        {
            LANGUAGE_ID,
            MANUFACTURER,
            PRODUCT,
            SERIAL_NUMBER
        };
    public:
        typedef void OnUsbHostConnectedEvent();
        typedef void OnUsbHostDisconnectedEvent();
        typedef void OnHidReportReceivedEvent(const HidReport&);

    private:
        static constexpr uint8_t USB_PORT_NUMBER = 0;
        static constexpr uint16_t USB_BCD = 0x0200;
        static constexpr uint16_t USB_VID = 0xCAFE;
        static constexpr uint16_t USB_PID = 0x0001;
        static constexpr uint8_t EPNUM_HID = 0x81;
        static constexpr DeviceDescriptor DEVICE_DESCRIPTOR =
        {
            .bLength            = sizeof(DeviceDescriptor),
            .bDescriptorType    = TUSB_DESC_DEVICE,
            .bcdUSB             = USB_BCD,
            .bDeviceClass       = 0x00,
            .bDeviceSubClass    = 0x00,
            .bDeviceProtocol    = 0x00,
            .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
            .idVendor           = USB_VID,
            .idProduct          = USB_PID,
            .bcdDevice          = 0x0100,
            .iManufacturer      = (uint8_t)StringId::MANUFACTURER,
            .iProduct           = (uint8_t)StringId::PRODUCT,
            .iSerialNumber      = (uint8_t)StringId::SERIAL_NUMBER,
            .bNumConfigurations = 1
        };
        static constexpr StringDescriptor STRING_DESCRIPTORS[] =
        {
            { // "Language ID":
                .bLength = 2 + 2 * sizeof(uint16_t),
                .bDescriptorType = TUSB_DESC_STRING,
                .bString = { 0x09, 0x04 }
            },
            { // "Manufacturer":
                .bLength = 2 + 0 * sizeof(uint16_t),
                .bDescriptorType = TUSB_DESC_STRING,
                .bString = { }
            },
            { // "Product":
                .bLength = 2 + 25 * sizeof(uint16_t),
                .bDescriptorType = TUSB_DESC_STRING,
                .bString = { 'B', 'l', 'u', 'e', 't', 'o', 'o', 't', 'h', '<', '-', '>', 'U', 'S', 'B', ' ', 'H', 'I', 'D', ' ', 'P', 'r', 'o', 'x', 'y' }
            }
            // Note: The "Serial Number" string is determined dynamically at run-time.
        };
    
    private:
        static volatile bool initialized;
        static volatile State state;
        static StringDescriptor serial_number_string_descriptor;
        static uint8_t configuration_descriptor_data[UsbDescriptor::MAX_DATA_SIZE];
        static uint8_t hid_report_descriptor_data[HidReportDescriptor::MAX_DATA_SIZE];
        static OnUsbHostConnectedEvent* on_usb_host_connected_event;
        static OnUsbHostDisconnectedEvent* on_usb_host_disconnected_event;
        static OnHidReportReceivedEvent* on_hid_report_received_event;
    
    public:
        static void init(const HidReportDescriptor& hid_report_descriptor,
                         bool enable_keyboard_support_in_boot_mode = false,
                         OnUsbHostConnectedEvent* on_usb_host_connected_event = nullptr,
                         OnUsbHostDisconnectedEvent* on_usb_host_disconnected_event = nullptr,
                         OnHidReportReceivedEvent* on_hid_report_received_event = nullptr);
        static void deinit();
        static const DeviceDescriptor* get_device_descriptor();
        static const StringDescriptor* get_string_descriptor(uint8_t index);
        static const uint8_t* get_configuration_descriptor_data();
        static const uint8_t* get_hid_report_descriptor_data();
        static OnUsbHostConnectedEvent* get_on_usb_host_connected_event();
        static OnUsbHostDisconnectedEvent* get_on_usb_host_disconnected_event();
        static OnHidReportReceivedEvent* get_on_hid_report_received_event();
        static void start();
        static void stop();
        static bool is_usb_host_connected();
        static bool wake_usb_host(uint32_t timeout_in_milliseconds = 0);
        static bool is_usb_host_operating_in_hid_report_mode();
        static void send_hid_report_to_usb_host(const HidReport& hid_report);

    private:
        TusbHidProxy() = delete;
        ~TusbHidProxy() = delete;
};
