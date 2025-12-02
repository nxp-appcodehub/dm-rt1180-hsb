
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

# Ensure board and core_id are set
if(NOT DEFINED board)
    set(board "frdmimxrt1186" CACHE STRING "Board name")
endif()
if(NOT DEFINED core_id)
    set(core_id "cm33" CACHE STRING "Core ID")
endif()

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(mc_pmsm_enc LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/demo_apps/mc_pmsm/pmsm_enc)

include(${SdkRootDirPath}/CMakeLists.txt)

# Source files
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/source
    SOURCES main.c
            app.h
            mc_periph_init.c
            mc_periph_init.h
)
mcux_add_include(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/source
    INCLUDES .
)

# Board files
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/board
    SOURCES board.c
            board.h
            clock_config.c
            clock_config.h
            pin_mux.c
            pin_mux.h
            peripherals.c
            peripherals.h
)
mcux_add_include(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/board
    INCLUDES .
)

# FreeMASTER configuration
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/freemaster
    SOURCES freemaster_cfg.h
            m1_pmsm_appconfig.h
            m2_pmsm_appconfig.h
            m3_pmsm_appconfig.h
)
mcux_add_include(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/freemaster
    INCLUDES .
)

# MU communication layer (CM33 side)
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/mu_comm
    SOURCES mu_comm_cm33.c
            mu_comm_cm33.h
            mu_comm.h
)
mcux_add_include(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/mu_comm
    INCLUDES .
)

# Multicore trigger board port (provides BOARD_GetCore1ImageAddrSize, BOARD_PrepareCore1)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES ${board_root}/${board}/demo_apps/multicore_trigger/cm33/hardware_init.c
)

mcux_add_iar_configuration(
    CC "--diag_suppress Pa082,Pa050,Ta021,Ta022,Ta023"
)

mcux_add_armgcc_configuration(
    CC "-Wno-missing-braces"
)

mcux_add_macro(
    CC "-DMC_EXAMPLE"
)

include(
    ${SdkRootDirPath}/${board_root}/${board}/demo_apps/multicore_trigger/cm33/reconfig.cmake OPTIONAL
)
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
