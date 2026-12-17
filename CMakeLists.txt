
cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(SprigDash C CXX ASM)

set(CMAKE_C_STANDARD 11)

pico_sdk_init()

add_executable(SprigDash
    sprigdash.c
)

target_link_libraries(SprigDash
    pico_stdlib
    hardware_spi
    hardware_pwm
)

pico_enable_stdio_usb(SprigDash 1)
pico_enable_stdio_uart(SprigDash 0)

pico_add_extra_outputs(SprigDash)
