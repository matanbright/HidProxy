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
#include "bluetooth_address.hpp"


class HidConnectionRequest
{
    private:
        const BluetoothAddress& device_address;
        bool accepted;
        bool hid_report_mode_is_allowed;

    public:
        HidConnectionRequest(const BluetoothAddress& device_address);
        HidConnectionRequest(const HidConnectionRequest& other) = delete;
        HidConnectionRequest(HidConnectionRequest&& other) = delete;
        const BluetoothAddress& get_device_address() const;
        bool is_accepted(bool* hid_report_mode_is_allowed = nullptr) const;
        void accept(bool hid_report_mode_is_allowed);
};
