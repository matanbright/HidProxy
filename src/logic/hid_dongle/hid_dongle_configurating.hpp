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
#include "../../components/tusb/tusb_hid_proxy.hpp"
#include "../../components/btstack/btstack_hid_pairer.hpp"
#include "../../components/led.hpp"
#include "../../data_types/bluetooth_address.hpp"
#include "../../data_types/bluetooth_device.hpp"
#include "../../data_types/hid_report_descriptor.hpp"


class HidDongleConfigurating
{
    private:
        class EmulatedKeyboard
        {
            private:
                struct CharacterKey
                {
                    const uint8_t code;
                    const bool need_shift;
                };
                
            private:
                static constexpr uint8_t HID_REPORT_IDENTIFIER = 1;
                static constexpr uint8_t HID_REPORT_DESCRIPTOR_DATA[] =
                {
                    TUD_HID_REPORT_DESC_KEYBOARD(
                        HID_REPORT_ID(HID_REPORT_IDENTIFIER)
                    )
                };
                static constexpr uint8_t SHIFT_MODIFIER_KEY_CODE = KEYBOARD_MODIFIER_LEFTSHIFT;
                static constexpr CharacterKey CHARACTER_KEYS[] =
                {
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_ENTER, 0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_SPACE,     0 }, { HID_KEY_1,             1 }, { HID_KEY_APOSTROPHE, 1 }, { HID_KEY_3,             1 }, { HID_KEY_4,      1 }, { HID_KEY_5,     1 }, { HID_KEY_7,         1 }, { HID_KEY_APOSTROPHE, 0 },
                    { HID_KEY_9,     1 }, { HID_KEY_0,            1 }, { HID_KEY_8,         1 }, { HID_KEY_EQUAL,         1 }, { HID_KEY_COMMA,      0 }, { HID_KEY_MINUS,         0 }, { HID_KEY_PERIOD, 0 }, { HID_KEY_SLASH, 0 }, { HID_KEY_0,         0 }, { HID_KEY_1,          0 },
                    { HID_KEY_2,     0 }, { HID_KEY_3,            0 }, { HID_KEY_4,         0 }, { HID_KEY_5,             0 }, { HID_KEY_6,          0 }, { HID_KEY_7,             0 }, { HID_KEY_8,      0 }, { HID_KEY_9,     0 }, { HID_KEY_SEMICOLON, 1 }, { HID_KEY_SEMICOLON,  0 },
                    { HID_KEY_COMMA, 1 }, { HID_KEY_EQUAL,        0 }, { HID_KEY_PERIOD,    1 }, { HID_KEY_SLASH,         1 }, { HID_KEY_2,          1 }, { HID_KEY_A,             1 }, { HID_KEY_B,      1 }, { HID_KEY_C,     1 }, { HID_KEY_D,         1 }, { HID_KEY_E,          1 },
                    { HID_KEY_F,     1 }, { HID_KEY_G,            1 }, { HID_KEY_H,         1 }, { HID_KEY_I,             1 }, { HID_KEY_J,          1 }, { HID_KEY_K,             1 }, { HID_KEY_L,      1 }, { HID_KEY_M,     1 }, { HID_KEY_N,         1 }, { HID_KEY_O,          1 },
                    { HID_KEY_P,     1 }, { HID_KEY_Q,            1 }, { HID_KEY_R,         1 }, { HID_KEY_S,             1 }, { HID_KEY_T,          1 }, { HID_KEY_U,             1 }, { HID_KEY_V,      1 }, { HID_KEY_W,     1 }, { HID_KEY_X,         1 }, { HID_KEY_Y,          1 },
                    { HID_KEY_Z,     1 }, { HID_KEY_BRACKET_LEFT, 0 }, { HID_KEY_BACKSLASH, 0 }, { HID_KEY_BRACKET_RIGHT, 0 }, { HID_KEY_6,          1 }, { HID_KEY_MINUS,         1 }, { HID_KEY_GRAVE,  0 }, { HID_KEY_A,     0 }, { HID_KEY_B,         0 }, { HID_KEY_C,          0 },
                    { HID_KEY_D,     0 }, { HID_KEY_E,            0 }, { HID_KEY_F,         0 }, { HID_KEY_G,             0 }, { HID_KEY_H,          0 }, { HID_KEY_I,             0 }, { HID_KEY_J,      0 }, { HID_KEY_K,     0 }, { HID_KEY_L,         0 }, { HID_KEY_M,          0 },
                    { HID_KEY_N,     0 }, { HID_KEY_O,            0 }, { HID_KEY_P,         0 }, { HID_KEY_Q,             0 }, { HID_KEY_R,          0 }, { HID_KEY_S,             0 }, { HID_KEY_T,      0 }, { HID_KEY_U,     0 }, { HID_KEY_V,         0 }, { HID_KEY_W,          0 },
                    { HID_KEY_X,     0 }, { HID_KEY_Y,            0 }, { HID_KEY_Z,         0 }, { HID_KEY_BRACKET_LEFT,  1 }, { HID_KEY_BACKSLASH,  1 }, { HID_KEY_BRACKET_RIGHT, 1 }, { HID_KEY_GRAVE,  1 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,   0 }, { HID_KEY_NONE,  0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,       0 },
                    { HID_KEY_NONE,  0 }, { HID_KEY_NONE,         0 }, { HID_KEY_NONE,      0 }, { HID_KEY_NONE,          0 }, { HID_KEY_NONE,       0 }, { HID_KEY_NONE,          0 }
                };
                static constexpr uint32_t KEY_PRESS_DURATION_IN_MILLISECONDS = 10;
                static constexpr uint32_t KEY_PRESS_INTERVAL_IN_MILLISECONDS = 10;
            public:
                static HidReportDescriptor get_hid_report_descriptor();
                static void type(const char* text);
            private:
                EmulatedKeyboard() = delete;
                ~EmulatedKeyboard() = delete;
        };
    
    private:
        static constexpr char TITLE[] = "Bluetooth<->USB HID Proxy | v1.0.0";
        static constexpr size_t TEXT_BUFFER_LENGTH = 1024;
        static constexpr uint32_t SELECTING_BUTTON_INACTIVITY_DURATION_IN_MILLISECONDS = 1000;
        static constexpr Led::Behavior LED_BEHAVIOR__WHEN_CONFIGURING = { Led::Color::YELLOW, 500 };

    public:
        static void start();
    
    private:
        static void initialize_tusb_hid_proxy();
        static void initialize_btstack_hid_pairer();
        static uint16_t get_selection_from_user(const char* message, uint16_t selection_count);
        static void start_hid_dongle_configuration_task();
        static void start_hid_devices_scanning_task();
        static void start_hid_device_pairing_task(const BluetoothDevice& hid_device);
        static void on_btstack_hid_pairer_hid_devices_scanning_ended_event(const BluetoothDevice* const* found_hid_devices,
                                                                           uint8_t found_hid_device_count);
        static void on_btstack_hid_pairer_hid_device_pairing_ended_event(bool succeeded,
                                                                         const BluetoothAddress& hid_device_address,
                                                                         const HidReportDescriptor* hid_report_descriptor);

    private:
        HidDongleConfigurating() = delete;
        ~HidDongleConfigurating() = delete;
};
