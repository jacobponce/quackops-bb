# Papa Duck Node

add_executable(papa
    papa_main.c
)

target_include_directories(papa PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../include
)

target_link_libraries(papa
    pico_stdlib
    hardware_spi
    hardware_gpio
    cdp_protocol
    sx126x_driver
)

# Enable USB output, disable UART output
pico_enable_stdio_usb(papa 1)
pico_enable_stdio_uart(papa 0)

# Create map/bin/hex/uf2 files
pico_add_extra_outputs(papa)
