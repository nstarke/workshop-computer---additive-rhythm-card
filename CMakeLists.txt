cmake_minimum_required(VERSION 3.13)

# Pull in the Raspberry Pi Pico SDK.
# Set PICO_SDK_PATH in your environment, or point pico_sdk_import.cmake at it.
include(pico_sdk_import.cmake)

project(AdditiveRhythm C CXX ASM)
set(CMAKE_CXX_STANDARD 17)

set(PICO_BOARD pico CACHE STRING "Board type")

pico_sdk_init()

add_executable(${PROJECT_NAME}
    main.cpp
)

# Copies the entire program into SRAM before running.
# This eliminates flash-cache timing jitter, which matters for the
# precise 48 kHz interrupt cadence that ComputerCard relies on.
pico_set_binary_type(${PROJECT_NAME} copy_to_ram)

# Without this the crystal oscillator may not start reliably after
# a soft reset — the module would work on first flash but fail on reboot.
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PICO_XOSC_STARTUP_DELAY_MULTIPLIER=64
)

# ComputerCard.h lives alongside this CMakeLists.txt
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Catch accidental use of double-precision math (very slow on RP2040)
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wdouble-promotion
    -Wfloat-conversion
    -Wall
    -Wextra
)

target_link_options(${PROJECT_NAME} PRIVATE
    -Wl,--print-memory-usage
)

target_link_libraries(${PROJECT_NAME}
    pico_unique_id
    pico_stdlib
    hardware_dma
    hardware_i2c
    hardware_pwm
    hardware_adc
    hardware_spi
)

# USB stdio must be OFF — it interferes with the normalisation probe (GPIO 4)
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 0)

# Generate .uf2, .bin, .hex etc.
pico_add_extra_outputs(${PROJECT_NAME})
