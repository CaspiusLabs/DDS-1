# STM32H743VIT6 target definition: Cortex-M7 with double-precision FPU.
#
# Provides the INTERFACE library dds1_mcu, which carries the CPU flags,
# device defines and include paths shared by the HAL and the firmware.

add_library(dds1_mcu INTERFACE)

set(DDS1_CPU_FLAGS
  -mcpu=cortex-m7
  -mthumb
  -mfpu=fpv5-d16
  -mfloat-abi=hard
)

target_compile_options(dds1_mcu INTERFACE
  ${DDS1_CPU_FLAGS}
  -ffunction-sections
  -fdata-sections
  -fno-common
  -fstack-usage
)

target_compile_definitions(dds1_mcu INTERFACE
  STM32H743xx
  USE_HAL_DRIVER
  HSE_VALUE=25000000UL
  LSE_VALUE=32768UL
  USE_PWR_LDO_SUPPLY     # STM32H743VIT6 (LQFP100) has no SMPS: LDO supply
  DATA_IN_D2_SRAM        # SystemInit() enables the SRAM1-3 clocks
)

target_include_directories(dds1_mcu SYSTEM INTERFACE
  ${DDS1_DRIVERS_DIR}/CMSIS/Core/Include
  ${DDS1_DRIVERS_DIR}/CMSIS/Device/ST/STM32H7xx/Include
  ${DDS1_DRIVERS_DIR}/STM32H7xx_HAL_Driver/Inc
)

target_link_options(dds1_mcu INTERFACE
  ${DDS1_CPU_FLAGS}
  --specs=nano.specs
  -nostartfiles
  -Wl,--gc-sections
  -Wl,--print-memory-usage
)
