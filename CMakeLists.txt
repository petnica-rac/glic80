# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()

# set sdkVersion to version specified by env var or default to 2.1.1 if not set
if(DEFINED ENV{PICO_SDK_VERSION})
    set(sdkVersion $ENV{PICO_SDK_VERSION})
else()
    set(sdkVersion 2.1.1)
endif()
set(toolchainVersion 14_2_Rel1)
# same as sdk version unless specified by env var
if(DEFINED ENV{PICO_TOOL_VERSION})
    set(picotoolVersion $ENV{PICO_TOOL_VERSION})
else()
    set(picotoolVersion ${sdkVersion})
endif()
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD waveshare_rp2040_zero CACHE STRING "Board type")
set(FAMILY rp2040)

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(glic80rp C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(glic80rp
    main.c
    font.c
    z80.c
    display.c
    bank.c
    menu_fsm.c
    ui.c
    input.c
)

if(DEFINED ENV{DEBUG})
        target_compile_definitions(glic80rp PRIVATE DEV_DEBUG=1)
endif()

pico_set_program_name(glic80rp "glic80rp")
pico_set_program_version(glic80rp "1.0")

# Generate PIO header
pico_generate_pio_header(glic80rp ${CMAKE_CURRENT_LIST_DIR}/ckdiv.pio)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(glic80rp 0)
pico_enable_stdio_usb(glic80rp 1)

# Add the standard library to the build
target_link_libraries(glic80rp
    pico_stdlib
)

# Link multicore support for multicore_launch_core1
target_link_libraries(glic80rp
    pico_multicore
)

# Add the standard include files to the build
target_include_directories(glic80rp
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(glic80rp
    hardware_spi
    hardware_pio
)

pico_add_extra_outputs(glic80rp)
