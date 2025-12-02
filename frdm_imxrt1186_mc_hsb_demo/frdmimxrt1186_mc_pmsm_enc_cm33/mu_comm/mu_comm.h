/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * MU Communication Layer - Shared Header
 *
 * Portable inter-core communication abstraction over the MU (Message Unit).
 * Shared types and channel assignments used by both CM33 and CM7 sides.
 *
 * Channel Assignment:
 *   CH0: Position    (CM33 -> CM7)  - acc32_t cumulative revolutions
 *   CH1: Command     (CM7 -> CM33)  - mu_comm_cmd_t
 *   CH2: Cmd Payload (CM7 -> CM33)  - value for SetSpeed/SetPosition
 *   CH3: Reserved
 */

#ifndef MU_COMM_H
#define MU_COMM_H

#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * Channel Assignments (shared between both cores)
 ******************************************************************************/

#define MU_COMM_CH_POSITION     0U  /* CM33 -> CM7: motor position */
#define MU_COMM_CH_COMMAND      1U  /* CM7 -> CM33: command ID */
#define MU_COMM_CH_CMD_PAYLOAD  2U  /* CM7 -> CM33: command value */
#define MU_COMM_CH_RESERVED     3U

/*******************************************************************************
 * Command IDs (shared between both cores)
 ******************************************************************************/

typedef enum {
    kMU_Cmd_None        = 0U,
    kMU_Cmd_Stop        = 1U,   /* Request motor stop */
    kMU_Cmd_Run         = 2U,   /* Request motor run */
    kMU_Cmd_SetSpeed    = 3U,   /* Set target speed (payload: float as uint32) */
    kMU_Cmd_SetPosition = 4U,   /* Set target position (payload: acc32_t) */
} mu_comm_cmd_t;

#endif /* MU_COMM_H */
