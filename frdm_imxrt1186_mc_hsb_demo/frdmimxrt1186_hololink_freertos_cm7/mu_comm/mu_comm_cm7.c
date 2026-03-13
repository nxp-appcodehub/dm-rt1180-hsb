/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * MU Communication Layer - CM7 Side Implementation
 */

#include "mu_comm_cm7.h"
#include "fsl_mu.h"

/*******************************************************************************
 * Variables
 ******************************************************************************/

static volatile int32_t  s_position       = 0;
static volatile bool     s_positionNewFlag = false;
static volatile uint32_t s_positionCount  = 0U;

/*******************************************************************************
 * Internal
 ******************************************************************************/

/* Process a received position value */
static inline void MU_Comm_CM7_ProcessPosition(uint32_t raw)
{
    s_position       = (int32_t)raw;
    s_positionNewFlag = true;
    s_positionCount++;
}

/*******************************************************************************
 * Initialization
 ******************************************************************************/

void MU_Comm_CM7_Init(void)
{
    s_position        = 0;
    s_positionNewFlag = false;
    s_positionCount   = 0U;

#if MU_COMM_CM7_USE_IRQ
    /* Enable RX full interrupt for position channel */
    MU_EnableInterrupts(MU_COMM_CM7_BASE,
                        (uint32_t)kMU_Rx0FullInterruptEnable << MU_COMM_CH_POSITION);
    /* Caller must enable the MU IRQ in NVIC and route to MU_Comm_CM7_IRQHandler */
#endif
}

/*******************************************************************************
 * Position Receive
 ******************************************************************************/

bool MU_Comm_CM7_HasNewPosition(void)
{
    return s_positionNewFlag;
}

int32_t MU_Comm_CM7_GetPosition(void)
{
    return s_position;
}

void MU_Comm_CM7_ClearNewPositionFlag(void)
{
    s_positionNewFlag = false;
}

uint32_t MU_Comm_CM7_GetPositionCount(void)
{
    return s_positionCount;
}

/*******************************************************************************
 * Command Send
 ******************************************************************************/

bool MU_Comm_CM7_SendCommand(mu_comm_cmd_t cmd)
{
    /* Check if TX channel is available */
    if (0U == (MU_GetStatusFlags(MU_COMM_CM7_BASE) &
               ((uint32_t)kMU_Tx0EmptyFlag >> MU_COMM_CH_COMMAND)))
    {
        return false;
    }

    MU_SendMsgNonBlocking(MU_COMM_CM7_BASE, MU_COMM_CH_COMMAND, (uint32_t)cmd);
    return true;
}

bool MU_Comm_CM7_SendCommandWithPayload(mu_comm_cmd_t cmd, uint32_t payload)
{
    /* Check both channels available before sending either */
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM7_BASE);

    if (0U == (flags & ((uint32_t)kMU_Tx0EmptyFlag >> MU_COMM_CH_COMMAND)))
    {
        return false;
    }
    if (0U == (flags & ((uint32_t)kMU_Tx0EmptyFlag >> MU_COMM_CH_CMD_PAYLOAD)))
    {
        return false;
    }

    /* Send payload first, then command — CM33 triggers on command receipt */
    MU_SendMsgNonBlocking(MU_COMM_CM7_BASE, MU_COMM_CH_CMD_PAYLOAD, payload);
    MU_SendMsgNonBlocking(MU_COMM_CM7_BASE, MU_COMM_CH_COMMAND, (uint32_t)cmd);
    return true;
}

/*******************************************************************************
 * Polling / IRQ
 ******************************************************************************/

void MU_Comm_CM7_Poll(void)
{
#if !MU_COMM_CM7_USE_IRQ
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM7_BASE);

    /* Check position channel */
    if (flags & ((uint32_t)kMU_Rx0FullFlag >> MU_COMM_CH_POSITION))
    {
        uint32_t raw = MU_ReceiveMsgNonBlocking(MU_COMM_CM7_BASE, MU_COMM_CH_POSITION);
        MU_Comm_CM7_ProcessPosition(raw);
    }
#endif
}

void MU_Comm_CM7_IRQHandler(void)
{
#if MU_COMM_CM7_USE_IRQ
    uint32_t flags = MU_GetStatusFlags(MU_COMM_CM7_BASE);

    /* Position channel */
    if (flags & ((uint32_t)kMU_Rx0FullFlag >> MU_COMM_CH_POSITION))
    {
        uint32_t raw = MU_ReceiveMsgNonBlocking(MU_COMM_CM7_BASE, MU_COMM_CH_POSITION);
        MU_Comm_CM7_ProcessPosition(raw);
    }
#endif
}
