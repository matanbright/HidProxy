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



#include "hid_dongle_configurating.hpp"
#include <pico/time.h>
#include <pico/flash.h>
#include <pico/multicore.h>
#include <pico/cyw43_arch.h>
#include "../../components/button.hpp"
#include "../../components/storage.hpp"


HidReportDescriptor HidDongleConfigurating::EmulatedKeyboard::get_hid_report_descriptor()
{
    return HidReportDescriptor(HID_REPORT_DESCRIPTOR_DATA, sizeof(HID_REPORT_DESCRIPTOR_DATA));
}

void HidDongleConfigurating::EmulatedKeyboard::type(const char* text)
{
    size_t text_length = strlen(text);
    for (size_t i = 0; i < text_length; i++)
    {
        char character = text[i];
        CharacterKey character_key = CHARACTER_KEYS[(uint8_t)character];
        uint8_t character_key_code = character_key.code;
        if (character_key_code != HID_KEY_NONE)
        {
            uint8_t modifier_key_code = (character_key.need_shift ? SHIFT_MODIFIER_KEY_CODE : 0);
            const uint8_t key_press_hid_report_data[] =
            {
                modifier_key_code, 0, character_key_code, 0, 0, 0, 0, 0
            };
            TusbHidProxy::send_hid_report_to_usb_host(
                HidReport(
                    HID_REPORT_IDENTIFIER,
                    key_press_hid_report_data,
                    sizeof(key_press_hid_report_data)
                )
            );
            sleep_ms(KEY_PRESS_DURATION_IN_MILLISECONDS);
            const uint8_t key_release_hid_report_data[] =
            {
                0, 0, 0, 0, 0, 0, 0, 0
            };
            TusbHidProxy::send_hid_report_to_usb_host(
                HidReport(
                    HID_REPORT_IDENTIFIER,
                    key_release_hid_report_data,
                    sizeof(key_release_hid_report_data)
                )
            );
            sleep_ms(KEY_PRESS_INTERVAL_IN_MILLISECONDS);
        }
    }
}

void HidDongleConfigurating::start()
{
    initialize_tusb_hid_proxy();
    initialize_btstack_hid_pairer();
    multicore_launch_core1(
        []()
        {
            flash_safe_execute_core_init();
            TusbHidProxy::start();
        }
    );
    sleep_ms(1000);
    Led::turn_on(LED_BEHAVIOR__WHEN_CONFIGURING);
    cyw43_arch_init();
    sleep_ms(100);
    start_hid_dongle_configuration_task();
    cyw43_arch_deinit();
    TusbHidProxy::stop();
    multicore_reset_core1();
    BtstackHidPairer::deinit();
    TusbHidProxy::deinit();
    Led::turn_off();
}

void HidDongleConfigurating::initialize_tusb_hid_proxy()
{
    TusbHidProxy::init(
        EmulatedKeyboard::get_hid_report_descriptor(),
        true
    );
}

void HidDongleConfigurating::initialize_btstack_hid_pairer()
{
    BtstackHidPairer::init(
        &on_btstack_hid_pairer_hid_devices_scanning_ended_event,
        &on_btstack_hid_pairer_hid_device_pairing_ended_event
    );
}

uint16_t HidDongleConfigurating::get_selection_from_user(const char* message, uint16_t selection_count)
{
    EmulatedKeyboard::type("----------\n");
    if (message != nullptr)
    {
        char* text_buffer = new char[TEXT_BUFFER_LENGTH];
        snprintf(
            text_buffer,
            TEXT_BUFFER_LENGTH,
            "%s\n",
            message
        );
        EmulatedKeyboard::type(text_buffer);
        delete [] text_buffer;
    }
    EmulatedKeyboard::type("> To select the 'n'th item, press the button 'n' times.\n");
    uint16_t button_press_count;
    while (true)
    {
        button_press_count = Button::get_press_count(
            SELECTING_BUTTON_INACTIVITY_DURATION_IN_MILLISECONDS
        );
        if (button_press_count > selection_count)
        {
            EmulatedKeyboard::type("(!) Error: Invalid Selection! Please try again.\n");
            continue;
        }
        break;
    }
    char* text_buffer = new char[TEXT_BUFFER_LENGTH];
    snprintf(
        text_buffer,
        TEXT_BUFFER_LENGTH,
        "@ Selected item #%d.\n",
        button_press_count
    );
    EmulatedKeyboard::type(text_buffer);
    delete [] text_buffer;
    EmulatedKeyboard::type("----------\n");
    return button_press_count - 1;
}

void HidDongleConfigurating::start_hid_dongle_configuration_task()
{
    char title_border[count_of(TITLE)];
    for (int i = 0; i < count_of(title_border) - 1; i++)
        title_border[i] = '-';
    title_border[count_of(TITLE) - 1] = '\0';
    char* text_buffer = new char[TEXT_BUFFER_LENGTH];
    snprintf(
        text_buffer,
        TEXT_BUFFER_LENGTH,
        "%s\n%s\n%s\n",
        title_border,
        TITLE,
        title_border
    );
    EmulatedKeyboard::type(text_buffer);
    delete [] text_buffer;
    EmulatedKeyboard::type("\n");
    sleep_ms(1000);
    start_hid_devices_scanning_task();
    EmulatedKeyboard::type("Exited configuration mode.\n");
    EmulatedKeyboard::type("\n");
    EmulatedKeyboard::type("\n");
}

void HidDongleConfigurating::start_hid_devices_scanning_task()
{
    EmulatedKeyboard::type("Scanning for Bluetooth HID devices...\n");
    EmulatedKeyboard::type("\n");
    BtstackHidPairer::run();
}

void HidDongleConfigurating::start_hid_device_pairing_task(const BluetoothDevice& hid_device)
{
    const char* device_name = hid_device.get_name();
    char* text_buffer = new char[TEXT_BUFFER_LENGTH];
    snprintf(
        text_buffer,
        TEXT_BUFFER_LENGTH,
        "Pairing with \"%s\"... ",
        device_name
    );
    EmulatedKeyboard::type(text_buffer);
    delete [] text_buffer;
    BtstackHidPairer::initiate_hid_device_pairing(hid_device);
}

void HidDongleConfigurating::on_btstack_hid_pairer_hid_devices_scanning_ended_event(const BluetoothDevice* const* found_hid_devices,
                                                                                    uint8_t found_hid_device_count)
{
    if (found_hid_device_count == 0)
    {
        EmulatedKeyboard::type("No devices were found!\n");
        EmulatedKeyboard::type("\n");
        return;
    }
    EmulatedKeyboard::type("Found devices:\n");
    for (int i = 0; i < found_hid_device_count; i++)
    {
        const BluetoothDevice* found_hid_device = found_hid_devices[i];
        const char* device_name = found_hid_device->get_name();
        const BluetoothAddress& device_address = found_hid_device->get_address();
        BluetoothAddress::AddressString device_address_string;
        device_address.to_string(&device_address_string);
        char* text_buffer = new char[TEXT_BUFFER_LENGTH];
        snprintf(
            text_buffer,
            TEXT_BUFFER_LENGTH,
            "%d. \"%s\" [%s]\n",
            i + 1,
            device_name,
            device_address_string
        );
        EmulatedKeyboard::type(text_buffer);
        delete [] text_buffer;
    }
    uint16_t selection = get_selection_from_user(
        "Please select the device to pair with.",
        found_hid_device_count
    );
    const BluetoothDevice* selected_hid_device =
        found_hid_devices[selection];
    EmulatedKeyboard::type("\n");
    start_hid_device_pairing_task(*selected_hid_device);
}

void HidDongleConfigurating::on_btstack_hid_pairer_hid_device_pairing_ended_event(bool succeeded,
                                                                                  const BluetoothAddress& hid_device_address,
                                                                                  const HidReportDescriptor* hid_report_descriptor)
{
    if (succeeded)
    {
        Storage::save_paired_device_address(hid_device_address);
        Storage::save_cached_hid_report_descriptor_data(*hid_report_descriptor);
    }
    EmulatedKeyboard::type(succeeded ? "SUCCEEDED!\n" : "FAILED!\n");
    EmulatedKeyboard::type("\n");
}
