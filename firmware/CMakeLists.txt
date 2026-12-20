# DDS-1 firmware for the WeAct STM32H7xx Core Board (STM32H743VIT6).
#
#   cmake --preset debug && cmake --build --preset debug
#
# See firmware/README.md.

cmake_minimum_required(VERSION 3.22)

if(NOT CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi.cmake")
endif()

project(dds1_firmware VERSION 0.1.0 LANGUAGES C ASM)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(DDS1_WARNINGS_AS_ERRORS "Treat warnings in DDS-1 sources as errors" ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)   # gnu11: CMSIS uses GNU extensions
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Optimisation per build type. Debug keeps -Og so that the firmware still
# runs at a useful speed under a debugger.
set(CMAKE_C_FLAGS_DEBUG          "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE        "-O2 -g")
set(CMAKE_C_FLAGS_MINSIZEREL     "-Os -g")
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 -g3")
set(CMAKE_ASM_FLAGS_DEBUG        "-g3")
set(CMAKE_ASM_FLAGS_RELEASE      "-g")

set(DDS1_DRIVERS_DIR "${CMAKE_CURRENT_LIST_DIR}/Drivers")
set(DDS1_LINKER_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/linker/STM32H743VITx_FLASH.ld")

foreach(_req
    CMSIS/Core/Include/core_cm7.h
    CMSIS/Device/ST/STM32H7xx/Include/stm32h743xx.h
    STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal.h)
  if(NOT EXISTS "${DDS1_DRIVERS_DIR}/${_req}")
    message(FATAL_ERROR
      "Missing ${DDS1_DRIVERS_DIR}/${_req}.\n"
      "Fetch the STM32 driver submodules from the repository root:\n"
      "  git submodule update --init firmware/Drivers")
  endif()
endforeach()

include(cmake/stm32h743.cmake)

# --------------------------------------------------------------------------
# STM32H7 HAL (third-party, BSD-3-Clause). Only the modules enabled in
# Core/Inc/stm32h7xx_hal_conf.h are compiled. Warnings are not escalated.
# --------------------------------------------------------------------------
set(_hal "${DDS1_DRIVERS_DIR}/STM32H7xx_HAL_Driver/Src")
add_library(stm32h7_hal STATIC
  ${_hal}/stm32h7xx_hal.c
  ${_hal}/stm32h7xx_hal_cortex.c
  ${_hal}/stm32h7xx_hal_exti.c
  ${_hal}/stm32h7xx_hal_flash.c
  ${_hal}/stm32h7xx_hal_flash_ex.c
  ${_hal}/stm32h7xx_hal_gpio.c
  ${_hal}/stm32h7xx_hal_pwr.c
  ${_hal}/stm32h7xx_hal_pwr_ex.c
  ${_hal}/stm32h7xx_hal_rcc.c
  ${_hal}/stm32h7xx_hal_rcc_ex.c
  # CMSIS device system file, used unmodified and configured through the
  # USE_PWR_LDO_SUPPLY and DATA_IN_D2_SRAM definitions (cmake/stm32h743.cmake).
  ${DDS1_DRIVERS_DIR}/CMSIS/Device/ST/STM32H7xx/Source/Templates/system_stm32h7xx.c
)
target_include_directories(stm32h7_hal SYSTEM PUBLIC Core/Inc)
target_link_libraries(stm32h7_hal PUBLIC dds1_mcu)
target_compile_options(stm32h7_hal PRIVATE -w)

# --------------------------------------------------------------------------
# DDS-1 firmware
# --------------------------------------------------------------------------
add_executable(dds1_firmware
  startup/startup_stm32h743xx.s

  Core/Src/main.c
  Core/Src/stm32h7xx_it.c
  Core/Src/stm32h7xx_hal_msp.c
  Core/Src/syscalls.c

  Platform/Src/platform.c
  Platform/Src/platform_cache.c
  Platform/Src/platform_clock.c
  Platform/Src/platform_fault.c
  Platform/Src/platform_fault_record.c
  Platform/Src/platform_memmap.c
  Platform/Src/platform_memory.c
  Platform/Src/platform_selftest.c

  BSP/DDS1/Src/bsp_board.c
  BSP/DDS1/Src/bsp_time.c

  App/Src/app.c
)
set_target_properties(dds1_firmware PROPERTIES SUFFIX ".elf")

target_include_directories(dds1_firmware PRIVATE
  Core/Inc
  Platform/Inc
  BSP/DDS1/Inc
  App/Inc
)

target_compile_definitions(dds1_firmware PRIVATE
  DDS1_FIRMWARE_VERSION="${PROJECT_VERSION}"
)

target_compile_options(dds1_firmware PRIVATE
  $<$<COMPILE_LANGUAGE:C>:
    -Wall
    -Wextra
    -Wshadow
    -Wundef
    -Wdouble-promotion
    -Wformat=2
    -Wstrict-prototypes
    -Wmissing-prototypes
    -Wcast-align
    -Wnull-dereference
    -Wconversion
    -Wno-sign-conversion
  >
  $<$<AND:$<COMPILE_LANGUAGE:C>,$<BOOL:${DDS1_WARNINGS_AS_ERRORS}>>:-Werror>
)

target_link_libraries(dds1_firmware PRIVATE stm32h7_hal dds1_mcu)

target_link_options(dds1_firmware PRIVATE
  -T${DDS1_LINKER_SCRIPT}
  -Wl,-Map=$<TARGET_FILE_DIR:dds1_firmware>/dds1_firmware.map,--cref
)
set_property(TARGET dds1_firmware APPEND PROPERTY LINK_DEPENDS ${DDS1_LINKER_SCRIPT})

add_custom_command(TARGET dds1_firmware POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:dds1_firmware> $<TARGET_FILE_DIR:dds1_firmware>/dds1_firmware.hex
  COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:dds1_firmware> $<TARGET_FILE_DIR:dds1_firmware>/dds1_firmware.bin
  COMMAND ${CMAKE_SIZE} -A -x $<TARGET_FILE:dds1_firmware>
  COMMENT "Generating dds1_firmware.hex and dds1_firmware.bin"
  VERBATIM
)

# --------------------------------------------------------------------------
# Validation (host side): ctest --preset debug
# --------------------------------------------------------------------------
enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME check_elf
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/check_elf.py
            --elf $<TARGET_FILE:dds1_firmware> --tool-prefix arm-none-eabi-)
  add_test(NAME check_pins
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/check_pins.py)
  add_test(NAME check_config
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/check_config.py)
  add_test(NAME host_unit_tests
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/run_host_tests.py)
endif()
