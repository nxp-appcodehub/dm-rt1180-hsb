/*
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2016-2020, 2022-2026 NXP
 * All rights reserved.
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "fsl_common.h"
#include "fsl_iomuxc.h"
#include "fsl_lpuart.h"
#include "fsl_clock.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_adapter_gpio.h"

#include "FreeRTOS.h"
#include "task.h"

#include "lwip/opt.h"

#if LWIP_IPV4 && LWIP_DHCP && LWIP_NETCONN

#include "lwip/dhcp.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/prot/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/sys.h"
#include "ethernetif.h"

#if ETH_USE_GPIO_ADAPTER
#include "fsl_adapter_gpio.h"
#endif /* ETH_USE_GPIO_ADAPTER */

#include "fsl_netc.h"
#include "fsl_phy.h"
#include "app.h"

#include "hololink.h"
#include "crc32.h"
#include "mu_comm_cm7.h"

/*******************************************************************************
 * Demo Mode Configuration
 ******************************************************************************/
/* Set to 1 for demo mode (sends incrementing counter instead of motor position) */
#ifndef HSB_DEMO_MODE
#define HSB_DEMO_MODE  0
#endif

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Must be after include of app.h */
#ifndef configMAC_ADDR
#include "fsl_silicon_id.h"
#endif

#ifndef EXAMPLE_NETIF_INIT_FN
/*! @brief Network interface initialization function. */
#define EXAMPLE_NETIF_INIT_FN ethernetif0_init
#endif /* EXAMPLE_NETIF_INIT_FN */

/*! @brief Stack size of the temporary lwIP initialization thread. */
#define INIT_THREAD_STACKSIZE 1024

/*! @brief Priority of the temporary lwIP initialization thread. */
#define INIT_THREAD_PRIO DEFAULT_THREAD_PRIO

/*! @brief Selection of GPIO perihperal and its pin for the reception of PHY interrupts. */
#if ETH_LINK_POLLING_INTERVAL_MS == 0
#if ETH_USE_GPIO_ADAPTER == 0
#error "Interrupt-based link-state detection is enabled but GPIO adapter is not used."
#endif /* ETH_USE_GPIO_ADAPTER */
#ifndef EXAMPLE_PHY_INT_PORT
#if (!defined(BOARD_NETWORK_USE_100M_ENET_PORT) || !BOARD_NETWORK_USE_100M_ENET_PORT) && \
    defined(BOARD_INITENET1GPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITENET1GPINS_PHY_INTR_PERIPHERAL
#elif defined(BOARD_INITENETPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITENETPINS_PHY_INTR_PERIPHERAL
#elif defined(BOARD_INITPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITPINS_PHY_INTR_PERIPHERAL
#else
#error "Interrupt-based link-state detection was enabled on an unsupported board."
#endif
#endif // #ifndef EXAMPLE_PHY_INT_PORT

#ifndef EXAMPLE_PHY_INT_PIN
#if (!defined(BOARD_NETWORK_USE_100M_ENET_PORT) || !BOARD_NETWORK_USE_100M_ENET_PORT) && \
    defined(BOARD_INITENET1GPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITENET1GPINS_PHY_INTR_CHANNEL
#elif defined(BOARD_INITENETPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITENETPINS_PHY_INTR_CHANNEL
#elif defined(BOARD_INITPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITPINS_PHY_INTR_CHANNEL
#else
#error "Interrupt-based link-state detection was enabled on an unsupported board."
#endif
#endif // #ifndef EXAMPLE_PHY_INT_PIN
#endif // #if ETH_LINK_POLLING_INTERVAL_MS == 0

      
/*******************************************************************************
 * Prototypes
 ******************************************************************************/
void StartMainTask(void* argument);
extern void hololink_task(void* arg);

/*******************************************************************************
 * Variables
 ******************************************************************************/
static phy_handle_t phyHandle;
static netif_ext_callback_t linkStatusCallbackInfo;
struct netif netif;

hololink_client_t hololink_client;
TaskHandle_t mainTaskHandle;
TaskHandle_t hololinkTaskHandle;

uint8_t buffer[100];

/*******************************************************************************
 * Code
 ******************************************************************************/
/*!
 * @brief Link status callback - prints link status events.
 */
static void linkStatusCallback(struct netif *netif_, netif_nsc_reason_t reason, const netif_ext_callback_args_t *args)
{
    if (reason != LWIP_NSC_LINK_CHANGED)
        return;

    (void)netif_;
    (void)args;
}

/*!
 * @brief Initializes lwIP stack.
 *
 * @param arg unused
 */

static void stack_init(void *arg)
{
     ethernetif_config_t enet_config = {
        .phyHandle   = &phyHandle,
        .phyAddr     = EXAMPLE_PHY_ADDRESS,
        .phyOps      = EXAMPLE_PHY_OPS,
        .phyResource = EXAMPLE_PHY_RESOURCE,
        .srcClockHz  = EXAMPLE_CLOCK_FREQ,
#ifdef configMAC_ADDR
        .macAddress = configMAC_ADDR,
#endif
#if ETH_USE_GPIO_ADAPTER && (ETH_LINK_POLLING_INTERVAL_MS == 0)
        .phyIntGpio    = EXAMPLE_PHY_INT_PORT,
        .phyIntGpioPin = EXAMPLE_PHY_INT_PIN
#endif
    };

    LWIP_UNUSED_ARG(arg);

    /* Set MAC address. */
#ifndef configMAC_ADDR
    (void)SILICONID_ConvertToMacAddr(&enet_config.macAddress);
#endif

#if ETH_USE_GPIO_ADAPTER
    HAL_GpioPreInit();
#endif /* ETH_USE_GPIO_ADAPTER */

    tcpip_init(NULL, NULL);

    LOCK_TCPIP_CORE();
    netif_add_ext_callback(&linkStatusCallbackInfo, linkStatusCallback);
    UNLOCK_TCPIP_CORE();

    netifapi_netif_add(&netif, NULL, NULL, NULL, &enet_config, EXAMPLE_NETIF_INIT_FN, tcpip_input);
    netifapi_netif_set_default(&netif);
    netifapi_netif_set_up(&netif);

    while (ethernetif_wait_linkup(&netif, 5000) != ERR_OK)
    {
    }

    netifapi_dhcp_start(&netif);

}


/**
  * @brief  Function implementing the mainTask thread.
  * @param  argument: Not used
  * @retval None
  */
void StartMainTask(void* argument)
{
  /* init code for LWIP */
  stack_init(NULL);

  /* Initialize MU communication to receive motor position from CM33 */
  MU_Comm_CM7_Init();

  xTaskCreate(hololink_task, "hololinkTask", 1024, &hololink_client, tskIDLE_PRIORITY + 1, &hololinkTaskHandle);

#if HSB_DEMO_MODE
  int counter = 0;
#endif

  for(;;)
  {
    MU_Comm_CM7_Poll();

#if HSB_DEMO_MODE
    /* Demo mode: send incrementing counter */
    buffer[0] = counter >> 0;
    buffer[1] = counter >> 8;
    buffer[2] = counter >> 16;
    buffer[3] = counter >> 24;
    counter++;
#else
    /* Motor control mode: send position received from CM33 via MU */
    if (MU_Comm_CM7_HasNewPosition())
    {
        int32_t pos = MU_Comm_CM7_GetPosition();
        MU_Comm_CM7_ClearNewPositionFlag();
        buffer[0] = (uint8_t)(pos >> 0);
        buffer[1] = (uint8_t)(pos >> 8);
        buffer[2] = (uint8_t)(pos >> 16);
        buffer[3] = (uint8_t)(pos >> 24);
    }
#endif

    hololink_send(&hololink_client, buffer, sizeof(buffer), 0, true);

    vTaskDelay(pdMS_TO_TICKS(1));
  }

}

/*!
 * @brief Main function
 */
int main(void)
{
    BOARD_InitHardware();

    /* Initialize mainTask from thread */  
    xTaskCreate(StartMainTask, "mainTask", 256, NULL, tskIDLE_PRIORITY + 1, &mainTaskHandle);
    
    /* Start the scheduler */    
    vTaskStartScheduler();
    
    /* Will not get here unless a task calls vTaskEndScheduler()*/
    while (1)
    {
    }
}
#endif
