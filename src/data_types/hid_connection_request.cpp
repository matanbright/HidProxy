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



#include "hid_connection_request.hpp"


HidConnectionRequest::HidConnectionRequest(const BluetoothAddress& device_address) :
    device_address(device_address),
    accepted(false) {}

const BluetoothAddress& HidConnectionRequest::get_device_address() const
{
    return device_address;
}

bool HidConnectionRequest::is_accepted(bool* hid_report_mode_is_allowed) const
{
    if (accepted)
    {
        if (hid_report_mode_is_allowed != nullptr)
            *hid_report_mode_is_allowed = this->hid_report_mode_is_allowed;
    }
    return accepted;
}

void HidConnectionRequest::accept(bool hid_report_mode_is_allowed)
{
    if (!accepted)
        this->hid_report_mode_is_allowed = hid_report_mode_is_allowed;
    accepted = true;
}
