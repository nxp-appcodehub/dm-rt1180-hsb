/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * MU Communication Layer - CM33 Side
 *
 * Sends motor position to CM7 and receives commands back.
 * Integrates into the motor control ISR and main loop.
 *
 * Usage:
 *   MU_Comm_CM33_Init();
 *
 *   // In TMR1_IRQHandler (1ms slow loop):
 *   MU_Comm_CM33_SendPosition(g_sM1Drive.sPosition.a32Position);
 *
 *   // In main loop:
 *   MU_Comm_CM33_Poll();
 *   if (MU_Comm_CM33_HasNewCommand()) {
 *       mu_comm_cmd_t cmd = MU_Comm_CM33_GetCommand();
 *       uint32_t val = MU_Comm_CM33_GetCommandPayload();
 *       MU_Comm_CM33_ClearNewCommandFlag();
 *       // Handle command...
 *   }
 */

#ifndef MU_COMM_CM33_H
#define MU_COMM_CM33_H

#include "mu_comm.h"

/*******************************************************************************
 * Configuration
 ******************************************************************************/

/* MU base address for CM33 (side A of MU1) */
#ifndef MU_COMM_CM33_BASE
#define MU_COMM_CM33_BASE MU1_MUA
#endif

/* Set to 1 to use MU RX interrupt for command receive, 0 for polling */
#ifndef MU_COMM_CM33_USE_IRQ
#define MU_COMM_CM33_USE_IRQ  0
#endif

/*******************************************************************************
 * Initialization
 ******************************************************************************/

/**
 * @brief Initialize MU communication on CM33 side.
 *
 * Call once after MCMGR_Init() and before starting the motor control loop.
 */
void MU_Comm_CM33_Init(void);

/*******************************************************************************
 * Position Send (CM33 -> CM7)
 ******************************************************************************/

/**
 * @brief Send motor position to CM7 (non-blocking).
 * @param position Current position as acc32_t (cumulative revolutions).
 *
 * Call from the slow ISR (TMR1_IRQHandler, 1kHz).
 * Silently drops if CM7 hasn't read the previous value yet.
 */
void MU_Comm_CM33_SendPosition(int32_t position);

/*******************************************************************************
 * Command Receive (CM7 -> CM33)
 ******************************************************************************/

/** @brief Check if a new command has been received from CM7. */
bool MU_Comm_CM33_HasNewCommand(void);

/** @brief Get the last received command ID. */
mu_comm_cmd_t MU_Comm_CM33_GetCommand(void);

/** @brief Get the payload value associated with the last command. */
uint32_t MU_Comm_CM33_GetCommandPayload(void);

/** @brief Clear the new-command flag after handling. */
void MU_Comm_CM33_ClearNewCommandFlag(void);

/*******************************************************************************
 * Polling / IRQ
 ******************************************************************************/

/**
 * @brief Poll MU for incoming commands from CM7.
 *
 * Only needed if MU_COMM_CM33_USE_IRQ is 0. Call from main loop.
 */
void MU_Comm_CM33_Poll(void);

/**
 * @brief MU receive interrupt handler for CM33 side.
 *
 * If MU_COMM_CM33_USE_IRQ is set, call this from the MU1 IRQ vector.
 */
void MU_Comm_CM33_IRQHandler(void);

#endif /* MU_COMM_CM33_H */
