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



#include "tusb_hid_proxy.hpp"
#include <bsp/board_api.h>
#include <pico/time.h>


volatile bool TusbHidProxy::initialized = false;

volatile TusbHidProxy::State TusbHidProxy::state;

TusbHidProxy::StringDescriptor TusbHidProxy::serial_number_string_descriptor;

uint8_t TusbHidProxy::configuration_descriptor_data[];

uint8_t TusbHidProxy::hid_report_descriptor_data[];

TusbHidProxy::OnUsbHostConnectedEvent* TusbHidProxy::on_usb_host_connected_event;

TusbHidProxy::OnUsbHostDisconnectedEvent* TusbHidProxy::on_usb_host_disconnected_event;

TusbHidProxy::OnHidReportReceivedEvent* TusbHidProxy::on_hid_report_received_event;

void TusbHidProxy::init(const HidReportDescriptor& hid_report_descriptor,
                        bool enable_keyboard_support_in_boot_mode,
                        OnUsbHostConnectedEvent* on_usb_host_connected_event,
                        OnUsbHostDisconnectedEvent* on_usb_host_disconnected_event,
                        OnHidReportReceivedEvent* on_hid_report_received_event)
{
    if (!initialized)
    {
        state = State::NOT_RUNNING;
        serial_number_string_descriptor =
        {
            .bLength = 2,
            .bDescriptorType = TUSB_DESC_STRING
        };
        size_t serial_number_character_count =
            board_usb_get_serial(
                serial_number_string_descriptor.bString,
                count_of(serial_number_string_descriptor.bString)
            );
        serial_number_string_descriptor.bLength +=
            serial_number_character_count * sizeof(serial_number_string_descriptor.bString[0]);
        const uint8_t* hid_report_descriptor_data = hid_report_descriptor.get_data();
        uint16_t hid_report_descriptor_data_size = hid_report_descriptor.get_data_size();
        memcpy(
            TusbHidProxy::hid_report_descriptor_data,
            hid_report_descriptor_data,
            hid_report_descriptor_data_size
        );
        const uint8_t configuration_descriptor_data[] =
        {
            TUD_CONFIG_DESCRIPTOR(
                1,
                1,
                0,
                TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN,
                TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP,
                100
            ),
            TUD_HID_DESCRIPTOR(
                0,
                0,
                (enable_keyboard_support_in_boot_mode ?
                    HID_ITF_PROTOCOL_KEYBOARD :
                    HID_ITF_PROTOCOL_NONE),
                hid_report_descriptor_data_size,
                EPNUM_HID,
                CFG_TUD_HID_EP_BUFSIZE,
                1
            )
        };
        memcpy(
            TusbHidProxy::configuration_descriptor_data,
            configuration_descriptor_data,
            sizeof(configuration_descriptor_data)
        );
        TusbHidProxy::on_usb_host_connected_event = on_usb_host_connected_event;
        TusbHidProxy::on_usb_host_disconnected_event = on_usb_host_disconnected_event;
        TusbHidProxy::on_hid_report_received_event = on_hid_report_received_event;
        initialized = true;
    }
}

void TusbHidProxy::deinit()
{
    if (initialized)
    {
        stop();
        initialized = false;
    }
}

const TusbHidProxy::DeviceDescriptor* TusbHidProxy::get_device_descriptor()
{
    return &DEVICE_DESCRIPTOR;
}

const TusbHidProxy::StringDescriptor* TusbHidProxy::get_string_descriptor(uint8_t index)
{
    if (index == (int)StringId::SERIAL_NUMBER)
        return &serial_number_string_descriptor;
    return &STRING_DESCRIPTORS[index];
}

const uint8_t* TusbHidProxy::get_configuration_descriptor_data()
{
    return configuration_descriptor_data;
}

const uint8_t* TusbHidProxy::get_hid_report_descriptor_data()
{
    return hid_report_descriptor_data;
}

TusbHidProxy::OnUsbHostConnectedEvent* TusbHidProxy::get_on_usb_host_connected_event()
{
    return on_usb_host_connected_event;
}

TusbHidProxy::OnUsbHostDisconnectedEvent* TusbHidProxy::get_on_usb_host_disconnected_event()
{
    return on_usb_host_disconnected_event;
}

TusbHidProxy::OnHidReportReceivedEvent* TusbHidProxy::get_on_hid_report_received_event()
{
    return on_hid_report_received_event;
}

void TusbHidProxy::start()
{
    if (initialized && state == State::NOT_RUNNING)
    {
        tud_init(USB_PORT_NUMBER);
        state = State::RUNNING;
        while (state == State::RUNNING)
            tud_task();
        state = State::NOT_RUNNING;
    }
}

void TusbHidProxy::stop()
{
    if (initialized && state == State::RUNNING)
    {
        state = State::BEING_STOPPED;
        tud_deinit(USB_PORT_NUMBER);
        while (state != State::NOT_RUNNING);
    }
}

bool TusbHidProxy::is_usb_host_connected()
{
    return (tud_mounted() && !tud_suspended());
}

bool TusbHidProxy::wake_usb_host(uint32_t timeout_in_milliseconds)
{
    absolute_time_t wakeup_attemption_time = get_absolute_time();
    tud_remote_wakeup();
    while (!is_usb_host_connected())
    {
        absolute_time_t current_time = get_absolute_time();
        if (current_time - wakeup_attemption_time >= timeout_in_milliseconds * 1000)
            return false;
    }
    return true;
}

bool TusbHidProxy::is_usb_host_operating_in_hid_report_mode()
{
    return (tud_hid_get_protocol() == HID_PROTOCOL_REPORT);
}

void TusbHidProxy::send_hid_report_to_usb_host(const HidReport& hid_report)
{
    if (initialized && state == State::RUNNING)
    {
        uint8_t report_id = hid_report.get_report_id();
        const uint8_t* report_data = hid_report.get_data();
        uint16_t report_data_size = hid_report.get_data_size();
        tud_hid_report(report_id, report_data, report_data_size);
    }
}


void tud_resume_cb(void)
{
    TusbHidProxy::OnUsbHostConnectedEvent* on_usb_host_connected_event =
        TusbHidProxy::get_on_usb_host_connected_event();
    if (on_usb_host_connected_event != nullptr)
        (*on_usb_host_connected_event)();
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    TusbHidProxy::OnUsbHostDisconnectedEvent* on_usb_host_disconnected_event =
        TusbHidProxy::get_on_usb_host_disconnected_event();
    if (on_usb_host_disconnected_event != nullptr)
        (*on_usb_host_disconnected_event)();
}

void tud_mount_cb(void)
{
    tud_resume_cb();
}

const uint8_t* tud_descriptor_device_cb(void)
{
    return (const uint8_t*)TusbHidProxy::get_device_descriptor();
}

const uint16_t* tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    return (const uint16_t*)TusbHidProxy::get_string_descriptor(index);
}

const uint8_t* tud_descriptor_configuration_cb(uint8_t index)
{
    return TusbHidProxy::get_configuration_descriptor_data();
}

const uint8_t* tud_hid_descriptor_report_cb(uint8_t instance)
{
    return TusbHidProxy::get_hid_report_descriptor_data();
}

uint16_t tud_hid_get_report_cb(uint8_t instance,
                               uint8_t report_id,
                               tusb__hid_report_type_t report_type,
                               uint8_t* buffer,
                               uint16_t reqlen)
{
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance,
                           uint8_t report_id,
                           tusb__hid_report_type_t report_type,
                           const uint8_t* buffer,
                           uint16_t bufsize)
{
    TusbHidProxy::OnHidReportReceivedEvent* on_hid_report_received_event =
        TusbHidProxy::get_on_hid_report_received_event();
    if (on_hid_report_received_event != nullptr)
    {
        HidReport hid_report(report_id, buffer, bufsize);
        (*on_hid_report_received_event)(hid_report);
    }
}
