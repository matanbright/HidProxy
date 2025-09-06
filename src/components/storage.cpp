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



#include "storage.hpp"
#include <cstring>
#include <pico/time.h>
#include <pico/flash.h>
#include "btstack/btstack.hpp"
#include "../utilities/checksum_utilities.hpp"


void Storage::MemoryBlock::write(const uint8_t* data, size_t data_size) const
{
    clear();
    uint8_t* padded_data = new uint8_t[size];
    for (size_t i = 0; i < size; i++)
        padded_data[i] = (i < data_size ? data[i] : 0xFF);
    void* parameters[] = { (void*)this, (void*)padded_data };
    flash_safe_execute(
        [](void* parameter)
        {
            void** parameters = (void**)parameter;
            MemoryBlock* self = (MemoryBlock*)parameters[0];
            uint8_t* padded_data = (uint8_t*)parameters[1];
            flash_range_program(
                self->address,
                padded_data,
                self->size
            );
        },
        (void*)parameters,
        UINT32_MAX
    );
    delete [] padded_data;
    sleep_ms(MEMORY_ACCESS_INTERVAL_IN_MILLISECONDS);
}

void Storage::MemoryBlock::read(uint8_t* data_buffer, size_t data_buffer_size) const
{
    void* data = (void*)(XIP_BASE + address);
    memcpy(
        data_buffer,
        data,
        (data_buffer_size > size ? size : data_buffer_size)
    );
    sleep_ms(MEMORY_ACCESS_INTERVAL_IN_MILLISECONDS);
}

void Storage::MemoryBlock::clear() const
{
    flash_safe_execute(
        [](void* parameter)
        {
            MemoryBlock* self = (MemoryBlock*)parameter;
            flash_range_erase(
                self->address,
                self->size
            );
        },
        (void*)this,
        UINT32_MAX
    );
    sleep_ms(MEMORY_ACCESS_INTERVAL_IN_MILLISECONDS);
}

void Storage::save_paired_device_address(const BluetoothAddress& device_address)
{
    const BluetoothAddress::AddressBytes& device_address_bytes = device_address.get_bytes();
    const size_t wrapped_data_size = sizeof(DataHeader) + sizeof(device_address_bytes);
    uint8_t* wrapped_data = new uint8_t[wrapped_data_size];
    wrap_data(
        device_address_bytes,
        sizeof(device_address_bytes),
        wrapped_data,
        wrapped_data_size
    );
    MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.write(
        wrapped_data,
        wrapped_data_size
    );
    delete [] wrapped_data;
}

void Storage::save_cached_hid_report_descriptor_data(const HidReportDescriptor& hid_report_descriptor)
{
    const uint8_t* hid_report_descriptor_data = hid_report_descriptor.get_data();
    uint16_t hid_report_descriptor_data_size = hid_report_descriptor.get_data_size();
    const size_t wrapped_data_size = sizeof(DataHeader) + hid_report_descriptor_data_size;
    uint8_t* wrapped_data = new uint8_t[wrapped_data_size];
    wrap_data(
        hid_report_descriptor_data,
        hid_report_descriptor_data_size,
        wrapped_data,
        wrapped_data_size
    );
    MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.write(
        wrapped_data,
        wrapped_data_size
    );
    delete [] wrapped_data;
}

BluetoothAddress Storage::retrieve_paired_device_address()
{
    const size_t wrapped_data_size = sizeof(DataHeader) + sizeof(BluetoothAddress::AddressBytes);
    uint8_t* wrapped_data = new uint8_t[wrapped_data_size];
    MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.read(
        wrapped_data,
        wrapped_data_size
    );
    BluetoothAddress::AddressBytes device_address_bytes = {};
    unwrap_data(
        wrapped_data,
        device_address_bytes,
        sizeof(device_address_bytes)
    );
    delete [] wrapped_data;
    return BluetoothAddress(device_address_bytes);
}

uint16_t Storage::retrieve_cached_hid_report_descriptor_data(uint8_t* hid_report_descriptor_data_buffer,
                                                             size_t hid_report_descriptor_data_buffer_size)
{
    const size_t wrapped_data_size = sizeof(DataHeader) + HidReportDescriptor::MAX_DATA_SIZE;
    uint8_t* wrapped_data = new uint8_t[wrapped_data_size];
    MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.read(
        wrapped_data,
        wrapped_data_size
    );
    uint16_t hid_report_descriptor_data_size = unwrap_data(
        wrapped_data,
        hid_report_descriptor_data_buffer,
        hid_report_descriptor_data_buffer_size
    );
    delete [] wrapped_data;
    return hid_report_descriptor_data_size;
}

void Storage::clear_paired_device_address()
{
    MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.clear();
}

void Storage::clear_cached_hid_report_descriptor_data()
{
    MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.clear();
}

void Storage::clear_bluetooth_pairing_keys()
{
    Btstack::clear_pairing_keys();
}

void Storage::clear_all()
{
    clear_paired_device_address();
    clear_cached_hid_report_descriptor_data();
    clear_bluetooth_pairing_keys();
}

size_t Storage::wrap_data(const uint8_t* data,
                          size_t data_size,
                          uint8_t* output_data_buffer,
                          size_t output_data_buffer_size)
{
    if (sizeof(DataHeader) + data_size > output_data_buffer_size)
        return 0;
    DataHeader data_header;
    memcpy(
        data_header.preamble,
        DataHeader::PREAMBLE_PATTERN,
        sizeof(DataHeader::PREAMBLE_PATTERN)
    );
    data_header.data_size = data_size;
    data_header.data_checksum = ChecksumUtilities::get_crc16_checksum(data, data_size);
    memcpy(
        output_data_buffer,
        &data_header,
        sizeof(data_header)
    );
    memcpy(
        output_data_buffer + sizeof(data_header),
        data,
        data_size
    );
    return sizeof(data_header) + data_size;
}

size_t Storage::unwrap_data(const uint8_t* wrapped_data,
                            uint8_t* output_data_buffer,
                            size_t output_data_buffer_size)
{
    const DataHeader* data_header = (const DataHeader*)wrapped_data;
    bool preamble_exists = (
        memcmp(
            data_header->preamble,
            DataHeader::PREAMBLE_PATTERN,
            sizeof(data_header->preamble)
        ) == 0
    );
    if (!preamble_exists)
        return 0;
    const uint8_t* data = wrapped_data + sizeof(*data_header);
    size_t data_size = data_header->data_size;
    if (data_size > output_data_buffer_size)
        return 0;
    uint16_t actual_data_checksum = ChecksumUtilities::get_crc16_checksum(data, data_size);
    if (actual_data_checksum != data_header->data_checksum)
        return 0;
    memcpy(
        output_data_buffer,
        data,
        data_size
    );
    return data_size;
}
