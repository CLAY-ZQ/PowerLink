cmake_minimum_required(VERSION 3.16)

# 目标平台（沿用原 Makefile 的 CCENV 概念）：
#   gcc      本机编译器（默认）
#   fcu1104  Forlinx i.MX6UL  (ARM Cortex-A7)
#   fcu2601  Forlinx RK356x   (aarch64)
#   MT6816   OpenWrt MIPS
set(CCENV "gcc" CACHE STRING "Target platform: gcc | fcu1104 | fcu2601 | MT6816")
set_property(CACHE CCENV PROPERTY STRINGS gcc fcu1104 fcu2601 MT6816)

# 交叉编译工具链（必须在 project() 之前设置）
if(CCENV STREQUAL "fcu1104")
    set(CMAKE_C_COMPILER "arm-poky-linux-gnueabi-gcc")
    set(CMAKE_SYSROOT "/opt/fsl-imx-x11/4.1.15-2.0.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi")
    set(POWERLINK_CCENV_DEFS _FORLINX_PLF)
    set(POWERLINK_CCENV_FLAGS "-march=armv7ve -mfpu=neon -mfloat-abi=hard -mcpu=cortex-a7")
elseif(CCENV STREQUAL "fcu2601")
    set(CMAKE_C_COMPILER "aarch64-linux-gcc")
    set(POWERLINK_CCENV_DEFS _FORLINX_PLF _SOCKET_CAN_LIB_)
elseif(CCENV STREQUAL "MT6816")
    set(CMAKE_C_COMPILER "mipsel-openwrt-linux-gcc")
    set(POWERLINK_CCENV_DEFS _MT6816)
endif()

project(PowerLink C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED OFF)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # 源码为 GBK 编码，-w 屏蔽编码相关警告；其余选项与原 Makefile 保持一致
    add_compile_options(-w -g -O0 -fno-strict-aliasing ${POWERLINK_CCENV_FLAGS})
    add_compile_definitions(LINUX ${POWERLINK_CCENV_DEFS})
endif()

add_subdirectory(TcsComm)