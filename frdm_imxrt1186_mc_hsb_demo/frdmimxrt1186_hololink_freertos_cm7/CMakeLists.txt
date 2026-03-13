
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

cmake_path(APPEND conf_file_path ${CMAKE_CURRENT_LIST_DIR} ${board}_${core_id} prj.conf)
set(CONF_FILE ${conf_file_path} ${CONF_FILE})
include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(hololink_freertos LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/lwip_examples/lwip_ping/freertos)


include("${board}_${core_id}/board_files.cmake")
include(${SdkRootDirPath}/CMakeLists.txt)


mcux_add_source(
    SOURCES hololink_freertos.c
            hololink.c
            crc32.c
)

# MU communication layer (CM7 side - receives motor position from CM33)
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/mu_comm
    SOURCES mu_comm_cm7.c
            mu_comm_cm7.h
            mu_comm.h
)
mcux_add_include(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/mu_comm
    INCLUDES .
)
mcux_add_macro(
    CC "-DUSE_RTOS=1\
       -DPRINTF_ADVANCED_ENABLE=1"
)

mcux_add_macro(
    TOOLCHAINS armgcc
    CC "-D_POSIX_SOURCE"
)

mcux_add_linker_symbol(
    SYMBOLS "__stack_size__=2048\
             __heap_size__=25600"
)

mcux_add_macro(
    CC "-DSDK_NETC_USED=1"
)

mcux_add_macro(
    CC "-DFSL_ETH_ENABLE_CACHE_CONTROL"
)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)

mcux_add_include(INCLUDES .)
