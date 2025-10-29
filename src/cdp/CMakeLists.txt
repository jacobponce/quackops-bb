# CDP Protocol Library

add_library(cdp_protocol STATIC
    cdp_packet.c
)

target_include_directories(cdp_protocol PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

target_link_libraries(cdp_protocol
    pico_stdlib
)
