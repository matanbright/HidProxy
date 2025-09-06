cmake_minimum_required(VERSION 3.13...3.27)
set(PICO_BOARD "pico_w")
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(HidProxy)

add_executable(${CMAKE_PROJECT_NAME})
target_sources(${CMAKE_PROJECT_NAME} PUBLIC
    src/main.cpp
    src/components/button.cpp
    src/components/gpio_pin.cpp
    src/components/led.cpp
    src/components/storage.cpp
    src/components/btstack/btstack_hid_host.cpp
    src/components/btstack/btstack_hid_pairer.cpp
    src/components/btstack/btstack.cpp
    src/components/tusb/tusb_hid_proxy.cpp
    src/data_types/bluetooth_address.cpp
    src/data_types/bluetooth_device.cpp
    src/data_types/bluetooth_inquiry_result.cpp
    src/data_types/hid_connection_request.cpp
    src/data_types/hid_report_descriptor.cpp
    src/data_types/hid_report.cpp
    src/logic/hid_dongle/hid_dongle_configurating.cpp
    src/logic/hid_dongle/hid_dongle_resetting.cpp
    src/logic/hid_dongle/hid_dongle_running.cpp
    src/utilities/checksum_utilities.cpp
)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
    src/components/btstack
    src/components/tusb
)
target_link_libraries(${CMAKE_PROJECT_NAME} PUBLIC
    pico_stdlib
    pico_multicore
    hardware_flash
    tinyusb_device
    tinyusb_board
    pico_btstack_classic
    pico_btstack_cyw43
    pico_cyw43_arch_none
)

pico_sdk_init()
pico_add_extra_outputs(${CMAKE_PROJECT_NAME})
