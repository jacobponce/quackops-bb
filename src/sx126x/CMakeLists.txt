# SX126x LoRa Driver Library

add_library(sx126x_driver STATIC
    sx126x.c
)

target_include_directories(sx126x_driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

target_link_libraries(sx126x_driver
    pico_stdlib
    hardware_spi
    hardware_gpio
)
