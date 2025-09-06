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



#include "bluetooth_inquiry_result.hpp"


BluetoothInquiryResult::BluetoothInquiryResult(const BluetoothAddress& device_address,
                                               uint8_t page_scan_repetition_mode,
                                               uint16_t clock_offset) :
    device_address(device_address),
    page_scan_repetition_mode(page_scan_repetition_mode),
    clock_offset(clock_offset) {}

const BluetoothAddress& BluetoothInquiryResult::get_device_address() const
{
    return device_address;
}

uint8_t BluetoothInquiryResult::get_page_scan_repetition_mode() const
{
    return page_scan_repetition_mode;
}

uint16_t BluetoothInquiryResult::get_clock_offset() const
{
    return clock_offset;
}
