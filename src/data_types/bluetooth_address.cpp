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



#include "bluetooth_address.hpp"
#include <pico/stdio.h>
#include <cstring>


BluetoothAddress::BluetoothAddress()
{
    memset(bytes, 0, sizeof(bytes));
}

BluetoothAddress::BluetoothAddress(const AddressBytes& bytes)
{
    memcpy(this->bytes, bytes, sizeof(bytes));
}

const BluetoothAddress::AddressBytes& BluetoothAddress::get_bytes() const
{
    return bytes;
}

void BluetoothAddress::to_string(AddressString* buffer) const
{
    static constexpr char HEX_CHARACTERS[] = "0123456789ABCDEF";
    uint32_t current_character_index = 0;
    for (int i = 0; i < count_of(bytes); i++)
    {
        uint8_t current_byte = bytes[i];
        (*buffer)[current_character_index++] = HEX_CHARACTERS[current_byte >> 4];
        (*buffer)[current_character_index++] = HEX_CHARACTERS[current_byte & 0xF];
        if (i < count_of(bytes) - 1)
            (*buffer)[current_character_index++] = ':';
    }
    (*buffer)[current_character_index] = '\0';
}

bool BluetoothAddress::equals(const BluetoothAddress& other) const
{
    return (memcmp(bytes, other.bytes, sizeof(bytes)) == 0);
}
