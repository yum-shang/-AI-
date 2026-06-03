# RK3562 (Cortex-A53, aarch64) 交叉编译工具链
# 用法: cmake -DCMAKE_TOOLCHAIN_FILE=toolchain/aarch64-linux-gnu.cmake ..

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# 交叉编译器前缀（根据你的 toolchain 路径修改）
# 常见路径:
#   - Buildroot: output/host/bin/aarch64-buildroot-linux-gnu-
#   - Linaro:    /opt/gcc-linaro-*/bin/aarch64-linux-gnu-
#   - Ubuntu:    /usr/bin/aarch64-linux-gnu-
set(CROSS_PREFIX "" CACHE STRING "Cross compiler prefix (e.g. aarch64-linux-gnu-)")

if(NOT CROSS_PREFIX)
    find_program(CROSS_GCC aarch64-linux-gnu-gcc)
    find_program(CROSS_GXX aarch64-linux-gnu-g++)
    if(CROSS_GCC AND CROSS_GXX)
        set(CROSS_PREFIX "aarch64-linux-gnu-")
    endif()
endif()

if(CROSS_PREFIX)
    set(CMAKE_C_COMPILER   ${CROSS_PREFIX}gcc)
    set(CMAKE_CXX_COMPILER ${CROSS_PREFIX}g++)
    set(CMAKE_AR           ${CROSS_PREFIX}ar)
    set(CMAKE_LINKER       ${CROSS_PREFIX}ld)
    set(CMAKE_STRIP        ${CROSS_PREFIX}strip)
endif()

# RK3562 目标 CPU 优化: Cortex-A53 + CRC + Crypto
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -mcpu=cortex-a53+crc+crypto")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mcpu=cortex-a53+crc+crypto")

# 静态链接以消除目标系统运行时依赖
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
