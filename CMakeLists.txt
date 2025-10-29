cmake_minimum_required(VERSION 3.13)

# Include the Pico SDK
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# Project name and version
project(minimal_mesh_network C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Add subdirectories for libraries
add_subdirectory(src/cdp)
add_subdirectory(src/sx126x)

# Add subdirectories for node implementations
add_subdirectory(src/nodes/duckling)
add_subdirectory(src/nodes/mama)
add_subdirectory(src/nodes/papa)
