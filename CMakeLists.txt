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
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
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
    multicore.c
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

# ---- Git version header generation ----
# This section uses git to generate a header file with version info at build time

# Where the generated header will go
set(GIT_HEADER ${CMAKE_CURRENT_BINARY_DIR}/generated/git_version.h)
set(GIT_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/cmake/gen_git_header.cmake)

# Files that commonly change when commit/dirty changes
# (not perfect for every git layout, but good in practice)
set(GIT_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD"
  "${CMAKE_CURRENT_SOURCE_DIR}/.git/index"
)

add_custom_target(generate_git_header ALL
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${GIT_HEADER}"
  COMMAND "${CMAKE_COMMAND}"
          -DOUTPUT=${GIT_HEADER}
          -DWORKDIR=${CMAKE_CURRENT_SOURCE_DIR}
          -P "${GIT_SCRIPT}"
  DEPENDS ${GIT_DEPENDS}
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  BYPRODUCTS "${GIT_HEADER}"
  VERBATIM
)

add_dependencies(glic80rp generate_git_header)

# Make the executable depend on the generated header
target_sources(glic80rp PRIVATE "${GIT_HEADER}")

# Make sure compiler can include it
target_include_directories(glic80rp PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
