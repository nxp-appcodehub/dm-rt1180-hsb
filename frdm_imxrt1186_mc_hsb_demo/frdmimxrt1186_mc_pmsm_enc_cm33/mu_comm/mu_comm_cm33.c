/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * MU Communication Layer - CM33 Side Implementation
 */

#include "mu_comm_cm33.h"
#include "fsl_mu.h"

/*******************************************************************************
 * Variables
 ******************************************************************************/

static volatile mu_comm_cmd_t s_command       = kMU_Cmd_None;
static volatile uint32_t      s_cmdPayload    = 0U;
static volatile bool          s_commandNewFlag = false;

/*******************************************************************************
 * Internal
 ******************************************************************************/

static inline void MU_Comm_CM33_ProcessCommand(void)
{
    /* Read payload first (was sent first by CM7), then command */
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM33_BASE);

    if (flags & ((uint32_t)kMU_Rx0FullFlag >> MU_COMM_CH_CMD_PAYLOAD))
    {
        s_cmdPayload = MU_ReceiveMsgNonBlocking(MU_COMM_CM33_BASE, MU_COMM_CH_CMD_PAYLOAD);
    }

    s_command        = (mu_comm_cmd_t)MU_ReceiveMsgNonBlocking(MU_COMM_CM33_BASE, MU_COMM_CH_COMMAND);
    s_commandNewFlag = true;
}

/*******************************************************************************
 * Initialization
 ******************************************************************************/

void MU_Comm_CM33_Init(void)
{
    s_command        = kMU_Cmd_None;
    s_cmdPayload     = 0U;
    s_commandNewFlag = false;

#if MU_COMM_CM33_USE_IRQ
    /* Enable RX full interrupt for command channel */
    MU_EnableInterrupts(MU_COMM_CM33_BASE,
                        (uint32_t)kMU_Rx0FullInterruptEnable << MU_COMM_CH_COMMAND);
    /* Caller must enable the MU IRQ in NVIC and route to MU_Comm_CM33_IRQHandler */
#endif
}

/*******************************************************************************
 * Position Send
 ******************************************************************************/

void MU_Comm_CM33_SendPosition(int32_t position)
{
    MU_SendMsgNonBlocking(MU_COMM_CM33_BASE, MU_COMM_CH_POSITION, (uint32_t)position);
}

/*******************************************************************************
 * Command Receive
 ******************************************************************************/

bool MU_Comm_CM33_HasNewCommand(void)
{
    return s_commandNewFlag;
}

mu_comm_cmd_t MU_Comm_CM33_GetCommand(void)
{
    return s_command;
}

uint32_t MU_Comm_CM33_GetCommandPayload(void)
{
    return s_cmdPayload;
}

void MU_Comm_CM33_ClearNewCommandFlag(void)
{
    s_commandNewFlag = false;
}

/*******************************************************************************
 * Polling / IRQ
 ******************************************************************************/

void MU_Comm_CM33_Poll(void)
{
#if !MU_COMM_CM33_USE_IRQ
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM33_BASE);

    /* Check command channel */
    if (flags & ((uint32_t)kMU_Rx0FullFlag >> MU_COMM_CH_COMMAND))
    {
        MU_Comm_CM33_ProcessCommand();
    }
#endif
}

void MU_Comm_CM33_IRQHandler(void)
{
#if MU_COMM_CM33_USE_IRQ
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM33_BASE);

    /* Command channel */
    if (flags & ((uint32_t)kMU_Rx0FullFlag >> MU_COMM_CH_COMMAND))
    {
        MU_Comm_CM33_ProcessCommand();
    }
#endif
}
