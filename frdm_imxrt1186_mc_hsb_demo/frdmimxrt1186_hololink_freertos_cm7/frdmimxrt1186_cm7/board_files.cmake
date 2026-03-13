
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_configuration(
    CC "-DSDK_DEBUGCONSOLE=1"
    CX "-DSDK_DEBUGCONSOLE=1"
)


mcux_add_source(
    SOURCES frdmimxrt1186/board.c
            frdmimxrt1186/board.h
)

mcux_add_include(
    INCLUDES frdmimxrt1186
)

mcux_add_source(
    SOURCES clock/clock_config.c
            clock/clock_config.h
)

mcux_add_include(
    INCLUDES clock
)

mcux_add_source(
    SOURCES pin_mux/pin_mux.c
            pin_mux/pin_mux.h
)

mcux_add_include(
    INCLUDES pin_mux
)

mcux_add_source(
    SOURCES cm7/app.h
            cm7/hardware_init.c
)

mcux_add_include(
    INCLUDES cm7
)
