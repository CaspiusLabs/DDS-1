# CMake toolchain file for the GNU Arm Embedded toolchain (arm-none-eabi-gcc).
#
# The toolchain must be on PATH, or pass -DARM_TOOLCHAIN_DIR=<dir>/bin.
# Tested with arm-none-eabi-gcc 13.2.1 (Arm GNU Toolchain 13.2.rel1).

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(ARM_TOOLCHAIN_DIR "" CACHE PATH "Directory containing arm-none-eabi-gcc (empty: use PATH)")
if(ARM_TOOLCHAIN_DIR)
  set(_prefix "${ARM_TOOLCHAIN_DIR}/arm-none-eabi-")
else()
  set(_prefix "arm-none-eabi-")
endif()

set(CMAKE_C_COMPILER   "${_prefix}gcc")
set(CMAKE_ASM_COMPILER "${_prefix}gcc")
set(CMAKE_CXX_COMPILER "${_prefix}g++")
set(CMAKE_OBJCOPY      "${_prefix}objcopy" CACHE FILEPATH "objcopy")
set(CMAKE_SIZE         "${_prefix}size" CACHE FILEPATH "size")

# The compiler cannot link a host program without a linker script.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
