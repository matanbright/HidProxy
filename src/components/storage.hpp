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
#include <hardware/flash.h>
#include "../data_types/bluetooth_address.hpp"
#include "../data_types/hid_report_descriptor.hpp"


/**
 * Important Note: Before using this class, you must do the following:
 *                 1) Prepare the second processor-core (even if it's not going to be used) by calling the
 *                    'flash_safe_execute_core_init' function (which is located in '<pico/flash.h>') on it
 *                    using the 'multicore_launch_core1' function (which is located in '<pico/multicore.h>').
 *                 2) Initialize the CYW43 SoC by calling the 'cyw43_arch_init' function
 *                    (which is located in '<pico/cyw43_arch.h>').
 */
class Storage
{
    private:
        struct MemoryBlock
        {
            const uint64_t address;
            const uint64_t size;
            void write(const uint8_t* data, size_t data_size) const;
            void read(uint8_t* data_buffer, size_t data_buffer_size) const;
            void clear() const;
        };
        struct DataHeader
        {
            typedef uint8_t Preamble[10];
            /**
             * The preamble-pattern is an arbitrary sequence of bytes that is written at the beginning of a data-block.
             * Its presence at the beginning of a data-block indicates that the block has already been initialized.
             */
            static constexpr Preamble PREAMBLE_PATTERN = { 0xED, 0xA3, 0xE8, 0xCD, 0xB0, 0x76, 0x17, 0xDA, 0x4C, 0x89 };
            Preamble preamble;
            uint64_t data_size;
            uint16_t data_checksum;
        } __attribute__((packed));

    private:
        static constexpr uint32_t MEMORY_ACCESS_INTERVAL_IN_MILLISECONDS = 100;
        static constexpr MemoryBlock MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS =             { FLASH_SECTOR_SIZE * 384, FLASH_SECTOR_SIZE };
        static constexpr MemoryBlock MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA = { FLASH_SECTOR_SIZE * 385, FLASH_SECTOR_SIZE };
    
    public:
        static void save_paired_device_address(const BluetoothAddress& device_address);
        static void save_cached_hid_report_descriptor_data(const HidReportDescriptor& hid_report_descriptor);
        static BluetoothAddress retrieve_paired_device_address();
        static uint16_t retrieve_cached_hid_report_descriptor_data(uint8_t* hid_report_descriptor_data_buffer,
                                                                   size_t hid_report_descriptor_data_buffer_size);
        static void clear_paired_device_address();
        static void clear_cached_hid_report_descriptor_data();
        /**
         * Note: The Bluetooth pairing keys are saved by the BTstack library.
         */
        static void clear_bluetooth_pairing_keys();
        static void clear_all();
    private:
        static size_t wrap_data(const uint8_t* data,
                                size_t data_size,
                                uint8_t* output_data_buffer,
                                size_t output_data_buffer_size);
        static size_t unwrap_data(const uint8_t* wrapped_data,
                                  uint8_t* output_data_buffer,
                                  size_t output_data_buffer_size);

    private:
        Storage() = delete;
        ~Storage() = delete;
    
    static_assert(MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.address % FLASH_SECTOR_SIZE == 0);
    static_assert(MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.size % FLASH_SECTOR_SIZE == 0);
    static_assert(MEMORY_BLOCK__PAIRED_DEVICE_ADDRESS.size >= sizeof(DataHeader) + sizeof(BluetoothAddress::AddressBytes));
    static_assert(MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.address % FLASH_SECTOR_SIZE == 0);
    static_assert(MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.size % FLASH_SECTOR_SIZE == 0);
    static_assert(MEMORY_BLOCK__CACHED_HID_REPORT_DESCRIPTOR_DATA.size >= sizeof(DataHeader) + HidReportDescriptor::MAX_DATA_SIZE);
};
