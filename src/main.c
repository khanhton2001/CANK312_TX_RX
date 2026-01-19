/*==================================================================================================
*   Project              : RTD AUTOSAR 4.7
*   Platform             : CORTEXM
*   Peripheral           : S32K3XX
*   Dependencies         : none
*
*   Autosar Version      : 4.7.0
*   Autosar Revision     : ASR_REL_4_7_REV_0000
*   Autosar Conf.Variant :
*   SW Version           : 3.0.0
*   Build Version        : S32K3_RTD_3_0_0_D2303_ASR_REL_4_7_REV_0000_20230331
*
*   Copyright 2020 - 2023 NXP Semiconductors
*
*   NXP Confidential. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
==================================================================================================*/

/**
*   @file main.c
*
*   @addtogroup main_module main module documentation
*   @{
*/


/* Including necessary configuration files. */
#include "Mcal.h"

#ifdef __cplusplus
extern "C" {
#endif


/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Pit_Ip.h"
#include "Clock_Ip.h"
#include "IntCtrl_Ip.h"
#include "Siul2_Port_Ip.h"
#include "Siul2_Dio_Ip.h"
#include "main_can.h"
#include "S32K312.h"

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/
/* PIT instance used - 0 */
#define PIT_INST_0 0U
/* PIT Channel used - 0 */
#define CH_0 0U
/* PIT time-out period - equivalent to 1s */
#define PIT_PERIOD 40000000

#define clockConfig &Clock_Ip_aClockConfig[0]

#define FXOSC_CLOCK_FREQ   16000000U

#define CAN_DEMO_ENABLE 1

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/


/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/
/* Global flag updated in interrupt */
volatile uint8 toggleLed = 0U;
volatile uint32_t counter = 0;

volatile uint8 switch_debounce = 0U;
extern volatile uint8_t can_rx_complete_flag;


/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/


/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief        Pit notification called by the configured channel periodically
* @details      Used to blink a led
*/
void PitNotification(void)
{
	if( 1 == Siul2_Dio_Ip_ReadPin(SW5_PORT, SW5_PIN))
	{
		switch_debounce++;
	}
	else
	{
		switch_debounce = 0;
	}

    toggleLed = 1U;
    counter++;
    if(counter==500)
    {
    	counter = 0;
    }
}

void Exit_Example(uint8_t exit_status)
{
	while(1)
	{
			__asm volatile ("nop");
	}
}

/**
* @brief        Main function of the example
* @details      Initialize the used drivers and uses the Pit
*               and Dio drivers to toggle a LED periodically
*/
int main (void)
{
	Clock_Ip_StatusType clockStatus;

    /* Initial Clock */
    clockStatus = Clock_Ip_Init(&Clock_Ip_aClockConfig[0]);
    if (clockStatus != CLOCK_IP_SUCCESS)
    {
        Exit_Example(FALSE);
    }
    else
    {
        if (Clock_Ip_GetClockFrequency(FXOSC_CLK) != FXOSC_CLOCK_FREQ)
        {
            Exit_Example(FALSE);
        }
        else
        {
        	__asm volatile ("nop");
        }
    }

    /*Initial Pin */
    Siul2_Port_Ip_Init(NUM_OF_CONFIGURED_PINS0, g_pin_mux_InitConfigArr0);
    /*Initial ISR*/
    IntCtrl_Ip_Init(&IntCtrlConfig_0);
    IntCtrl_Ip_EnableIrq(PIT0_IRQn);
    IntCtrl_Ip_EnableIrq(FlexCAN0_0_IRQn);
    IntCtrl_Ip_EnableIrq(FlexCAN0_1_IRQn);
    IntCtrl_Ip_EnableIrq(FlexCAN0_2_IRQn);

    /*Initial PIT instance 0 - Channel 0*/
    Pit_Ip_Init(PIT_INST_0, &PIT_0_InitConfig_PB);
    /*Initial channel 0 */
    Pit_Ip_InitChannel(PIT_INST_0, PIT_0_CH_0);
    /*Enable channel interrupt PIT_0 - CH_0*/
    Pit_Ip_EnableChannelInterrupt(PIT_INST_0, CH_0);

/***************************************************************** CAN code *********************************************************/
#ifdef CAN_DEMO_ENABLE

    // CAN init
    main_can_init();

#endif

    /*Start channel CH_0*/
    Pit_Ip_StartChannel(PIT_INST_0, CH_0, PIT_PERIOD);

    /*Waiting for Interrupt occurred */
    while (1)
    {
        /* Toggle the LED when the Pit notification is called */
        if (toggleLed == 1U)
        {
//            /*Led toggle - blink a led*/
            Siul2_Dio_Ip_TogglePins(LED_PORT, (1<<LED_PIN));

			#ifdef CAN_DEMO_ENABLE
            	//Send message on CAN
            	main_can_task();
			#endif


            toggleLed = 0U;
        }

        // toggle LED on RX of message
        if(can_rx_complete_flag)
        {
        	//Siul2_Dio_Ip_TogglePins(LED_PORT, (1<<LED_PIN));
        	can_rx_complete_flag = 0;
        }


    }
    return 0;
}


#ifdef __cplusplus
}
#endif

/** @} */
