# PillOS - CMake build (optional; `make` and `python tools/build.py` also work)
#
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#
cmake_minimum_required(VERSION 3.15)

# Cross toolchain: override with -DCMAKE_C_COMPILER=... if it is not on PATH.
if(NOT DEFINED CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER arm-none-eabi-gcc)
endif()
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(PillOS C)

set(TARGET PillOS)
set(FIRMWARE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/firmware)

file(GLOB SOURCES ${FIRMWARE_DIR}/*.c)

add_executable(${TARGET} ${SOURCES})

target_include_directories(${TARGET} PRIVATE ${FIRMWARE_DIR})
target_compile_definitions(${TARGET} PRIVATE __SAMD21G18A__)

target_compile_options(${TARGET} PRIVATE
    -mcpu=cortex-m0plus -mthumb -mabi=aapcs
    -std=c11 -O2 -g3 -Wall -Wextra
    -ffunction-sections -fdata-sections
)

target_link_options(${TARGET} PRIVATE
    -mcpu=cortex-m0plus -mthumb -mabi=aapcs
    -T${FIRMWARE_DIR}/samd21.ld
    -specs=nano.specs
    -Wl,--gc-sections
    -Wl,--no-warn-rwx-segments
    -Wl,--print-memory-usage
    -Wl,-Map=${TARGET}.map
)

target_link_libraries(${TARGET} c m)

# Produce .bin/.hex alongside the .elf and print the size summary.
add_custom_command(TARGET ${TARGET} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${TARGET}> ${TARGET}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET}> ${TARGET}.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${TARGET}>
    COMMENT "Generating ${TARGET}.bin/.hex"
)
