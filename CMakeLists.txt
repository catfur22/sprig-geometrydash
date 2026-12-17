
cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico)

include(pico_sdk_import.cmake)

project(SprigDash C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(SprigDash
    sprigdash.c
)

target_link_libraries(SprigDash
    pico_stdlib
    hardware_spi
    hardware_pwm
    hardware_gpio
    hardware_timer
)

target_include_directories(SprigDash PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

pico_enable_stdio_usb(SprigDash 1)
pico_enable_stdio_uart(SprigDash 0)

pico_add_extra_outputs(SprigDash)
