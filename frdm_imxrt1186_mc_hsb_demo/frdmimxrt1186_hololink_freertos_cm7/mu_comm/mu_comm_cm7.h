/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * MU Communication Layer - CM7 Side
 *
 * Receives motor position from CM33 and sends commands back.
 * Drop into any CM7 IAR/GCC project with fsl_mu.h available.
 *
 * Usage:
 *   MU_Comm_CM7_Init();
 *   while (1) {
 *       MU_Comm_CM7_Poll();   // or use IRQ mode
 *       if (MU_Comm_CM7_HasNewPosition()) {
 *           int32_t pos = MU_Comm_CM7_GetPosition();
 *           MU_Comm_CM7_ClearNewPositionFlag();
 *       }
 *   }
 */

#ifndef MU_COMM_CM7_H
#define MU_COMM_CM7_H

#include "mu_comm.h"

/*******************************************************************************
 * Configuration
 ******************************************************************************/

/* MU base address for CM7 (side B of MU1) */
#ifndef MU_COMM_CM7_BASE
#define MU_COMM_CM7_BASE MU1_MUB
#endif

/* Set to 1 to use MU RX interrupt, 0 for polling mode */
#ifndef MU_COMM_CM7_USE_IRQ
#define MU_COMM_CM7_USE_IRQ  0
#endif

/*******************************************************************************
 * Initialization
 ******************************************************************************/

/**
 * @brief Initialize MU communication on CM7 side.
 *
 * Call once after MCMGR_GetStartupData() handshake completes.
 * If MU_COMM_CM7_USE_IRQ is set, enables RX interrupt on position channel.
 */
void MU_Comm_CM7_Init(void);

/*******************************************************************************
 * Position Receive (CM33 -> CM7)
 ******************************************************************************/

/** @brief Check if new position data received from CM33. */
bool MU_Comm_CM7_HasNewPosition(void);

/** @brief Get latest motor position (acc32_t cumulative revolutions). */
int32_t MU_Comm_CM7_GetPosition(void);

/** @brief Clear the new-position flag after reading. */
void MU_Comm_CM7_ClearNewPositionFlag(void);

/** @brief Get total count of position messages received. */
uint32_t MU_Comm_CM7_GetPositionCount(void);

/*******************************************************************************
 * Command Send (CM7 -> CM33)
 ******************************************************************************/

/**
 * @brief Send a command to CM33 (non-blocking).
 * @param cmd Command ID.
 * @return true if sent, false if TX channel busy.
 */
bool MU_Comm_CM7_SendCommand(mu_comm_cmd_t cmd);

/**
 * @brief Send a command with a 32-bit payload to CM33 (non-blocking).
 * @param cmd Command ID (kMU_Cmd_SetSpeed, kMU_Cmd_SetPosition, etc.).
 * @param payload Value associated with the command.
 * @return true if both cmd and payload sent, false if either channel busy.
 */
bool MU_Comm_CM7_SendCommandWithPayload(mu_comm_cmd_t cmd, uint32_t payload);

/*******************************************************************************
 * Polling / IRQ
 ******************************************************************************/

/**
 * @brief Poll MU for new data on all active receive channels.
 *
 * Only needed if MU_COMM_CM7_USE_IRQ is 0. In interrupt mode this is a no-op.
 */
void MU_Comm_CM7_Poll(void);

/**
 * @brief MU receive interrupt handler for CM7 side.
 *
 * If MU_COMM_CM7_USE_IRQ is set, call this from the MU1 IRQ vector.
 */
void MU_Comm_CM7_IRQHandler(void);

#endif /* MU_COMM_CM7_H */
