/*!
** Copyright 2019 NXP
** @file main.c
** @brief
**         Main module.
**         This module contains user's application code.
*/
/*!
**  @addtogroup main_module main module documentation
**  @{
*/
/* MODULE main */


// Tested --> TJA1043  --> working
// Tested --> TJA1153 --> stinger  --> not tested
// https://www.nxp.com/products/interfaces/can-transceivers/can-with-flexible-data-rate/high-speed-can-transceiver-with-standby-and-sleep-mode:TJA1043
// https://www.nxp.com/products/interfaces/can-transceivers/secure-can-transceivers/secure-hs-can-transceiver-with-sleep-mode:TJA1153

/* Including necessary configuration files. */
#include "Mcal.h"
#include "Clock_Ip.h"
#include "FlexCAN_Ip.h"
#include "IntCtrl_Ip.h"
#include "Siul2_Port_Ip.h"
#include "Siul2_Dio_Ip.h"
#include "main_can.h"

#define MSG_ID 0xC0FFEEu
#define MSG_ID_1 0xB0FFEEu
//#define RX_MB_IDX_0 0U
//#define RX_MB_IDX 1U
//#define TX_MB_IDX 2U
#define RX_MB_IDX_0 10U
#define RX_MB_IDX 11U
#define TX_MB_IDX 12U

#define BOARD_1_TX_MESSAGE  0x555
#define BOARD_2_TX_MESSAGE  0x666

//#define CAN_BOARD_1 1
//#define CAN_BOARD_2 1

volatile uint8_t can_rx_FIFO_complete_flag;
volatile uint8_t can_rx_FIFO_complete_flag_DMA;
volatile uint8_t can_rx_complete_flag;
volatile uint8_t can_tx_complete_flag;


volatile int exit_code = 0;
int alt_1=0;
Flexcan_Ip_MsgBuffType rxData, rxData_1; //, recvBuff2;

#pragma GCC section bss ".mcal_bss_no_cacheable"
__attribute__(( aligned(32) )) static Flexcan_Ip_MsgBuffType recvBuff2;
#pragma GCC section bss
/* User includes */
Flexcan_Ip_StatusType TJA_return_status;
uint8 dummyData[8] = {1,2,3,4,5,6,7};

Flexcan_Ip_DataInfoType tx_info = {
		.msg_id_type = FLEXCAN_MSG_ID_STD,
		.data_length = 8u,
		.fd_enable = FALSE,
		.fd_padding = FALSE,
		.enable_brs = FALSE,
		.is_polling = TRUE,
		.is_remote = FALSE
};

Flexcan_Ip_DataInfoType rx_info = {
		.msg_id_type = FLEXCAN_MSG_ID_STD,
		.data_length = 8u,
		.fd_enable = FALSE,
		.fd_padding = FALSE,
		.enable_brs = FALSE,
		.is_polling = TRUE,
		.is_remote = FALSE
};
/*!
  \brief The main function for the project.
  \details The startup initialization sequence is the following:
 * - startup asm routine
 * - main()
*/
extern void CAN0_ORED_IRQHandler(void);
extern void CAN0_ORED_0_31_MB_IRQHandler(void);
extern void CAN0_ORED_32_63_MB_IRQHandler(void);
void flexcan0_Callback(uint8 instance, Flexcan_Ip_EventType eventType, uint32 buffIdx,
                              const Flexcan_Ip_StateType *flexcanState);
void flexcan0__error_Callback(uint8 instance, Flexcan_Ip_EventType eventType,
                                              uint32 u32ErrStatus,
                                              const Flexcan_Ip_StateType * flexcanState);


void flexcan0__error_Callback(uint8 instance, Flexcan_Ip_EventType eventType,
                                              uint32 u32ErrStatus,
                                              const Flexcan_Ip_StateType * flexcanState)
{
	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");
}

// DMA error call back
void flexcan0_Callback_dma_error(void)
{
	__asm volatile ("nop");
}

void flexcan0_Callback(uint8 instance, Flexcan_Ip_EventType eventType, uint32 buffIdx,
		const Flexcan_Ip_StateType *flexcanState)
{
	(void)flexcanState;
	  	switch(eventType)
	  	{
	  	case FLEXCAN_EVENT_RX_COMPLETE:

	  		//puts("\n\r FLEXCAN_EVENT_RX_COMPLETE \n\r");

	  		if(buffIdx==RX_MB_IDX) // MB11 received, ext id
	  		{
		  		FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX, &rxData, false);
		  		__asm volatile ("nop");
		  		__asm volatile ("nop");
	  		}
	  		else if(buffIdx==RX_MB_IDX_0) // MB12 received, std id
	  		{
		  		FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX_0, &rxData_1, false);
		  		__asm volatile ("nop");
	  		}
	  		else
	  		{

	  		}

	  		can_rx_complete_flag = 1;


	  		break;
	  	case FLEXCAN_EVENT_RXFIFO_COMPLETE:

	  		 // save the received data in FIFO  --->  IMP IMP

	  		 /* Start receiving data in RX_RXFIFO. */
	  		 FlexCAN_Ip_RxFifo(INST_FLEXCAN_0,&recvBuff2);

	  		can_rx_FIFO_complete_flag = 1;

	  		break;

	  		break;
	  	case FLEXCAN_EVENT_TX_COMPLETE:
	  		//puts("\n\r FLEXCAN_EVENT_TX_COMPLETE \n\r");
	  		can_tx_complete_flag = 1;
	  		break;
	  	default:
	  		break;
	  	}
}

//FIFIO
/* Write your local variable definition here */
uint16_t id_counter;
Flexcan_Ip_IdTableType filterTable[16];


void setupCan(void)
{

	uint8 sendData[8]={0,0,0,0,0,0,0,0};
	/* Filling of the frame's payload for transmission */

	Siul2_Dio_Ip_WritePin(PTC_H_HALF, 4, 0U);   // CAN0_STB  : PTC-20

	FlexCAN_Ip_Init(INST_FLEXCAN_0, &FlexCAN_State0, &FlexCAN_Config0);
	/* enter the freeze mode */
	FlexCAN_Ip_EnterFreezeMode(INST_FLEXCAN_0);


	/**********************************************************/

	 FlexCAN_Ip_SetRxMaskType(INST_FLEXCAN_0, FLEXCAN_RX_MASK_INDIVIDUAL);
	 // Set Mask for MB - 10 and 11
	 FlexCAN_Ip_SetRxIndividualMask_Privileged(INST_FLEXCAN_0,RX_MB_IDX,0xFFFFFFFF);  //---> change this MASK to 0xFFFFFFFF to receive dedicated ID
	 FlexCAN_Ip_SetRxIndividualMask_Privileged(INST_FLEXCAN_0,RX_MB_IDX_0,0xFFFFFFFF);

	 // Set FILTER for MB - 10 and 11
	 rx_info.is_polling = FALSE;
	 rx_info.msg_id_type = FLEXCAN_MSG_ID_EXT;
	 FlexCAN_Ip_ConfigRxMb(INST_FLEXCAN_0, RX_MB_IDX, &rx_info, 0xFACE);  //MB = 1 : ID : 0xFACE : Extended ID
	 rx_info.msg_id_type = FLEXCAN_MSG_ID_STD;
	 FlexCAN_Ip_ConfigRxMb(INST_FLEXCAN_0, RX_MB_IDX_0, &rx_info, 0x55); // MB = 0 : ID = 0x55 : STANDARD ID

	 /* Exit the freeze mode */
	 FlexCAN_Ip_ExitFreezeMode(INST_FLEXCAN_0);


	 FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX, &rxData, false);
	 FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX_0, &rxData_1, false);

	/***********************************************************/


	FlexCAN_Ip_SetStartMode(INST_FLEXCAN_0);

	Siul2_Dio_Ip_WritePin(PTC_H_HALF, 4, 1U);   //CAN0_STB

	rx_info.is_polling = FALSE;
}


void main_can_init(void)
{
	uint8_t byte_0 = 0;

	IntCtrl_Ip_EnableIrq(FlexCAN0_0_IRQn);
	IntCtrl_Ip_InstallHandler(FlexCAN0_0_IRQn, CAN0_ORED_IRQHandler, NULL_PTR);

	IntCtrl_Ip_EnableIrq(FlexCAN0_1_IRQn);
	IntCtrl_Ip_InstallHandler(FlexCAN0_1_IRQn, CAN0_ORED_0_31_MB_IRQHandler, NULL_PTR);

	IntCtrl_Ip_EnableIrq(FlexCAN0_2_IRQn);
	IntCtrl_Ip_InstallHandler(FlexCAN0_2_IRQn, CAN0_ORED_32_63_MB_IRQHandler, NULL_PTR);

#if defined(CAN_BOARD_1) || defined(CAN_BOARD_2)
	 setupCan_board();
#else
	//Flexcan_Ip_MsgBuffType rxData;
    setupCan();
#endif

    tx_info.msg_id_type = FLEXCAN_MSG_ID_EXT;
    tx_info.data_length=8;
    tx_info.is_polling = FALSE;
    can_tx_complete_flag = 0;
}

//send CAN message
void main_can_task(void)
{

		if (FLEXCAN_STATUS_BUSY != FlexCAN_Ip_GetTransferStatus(INST_FLEXCAN_0, TX_MB_IDX))
		{
			//dummyData[0] = counter;
			if(alt_1 == 0)
			{
				tx_info.msg_id_type = FLEXCAN_MSG_ID_EXT;
				FlexCAN_Ip_Send(INST_FLEXCAN_0, TX_MB_IDX, &tx_info, 0x156, (uint8 *)&dummyData);  // TX ID = byte_0
				alt_1 = 1;
			}
		   else
		   {
			   tx_info.msg_id_type = FLEXCAN_MSG_ID_STD;
			   FlexCAN_Ip_Send(INST_FLEXCAN_0, TX_MB_IDX, &tx_info, 0x1fE, (uint8 *)&dummyData);  // TX ID = byte_0
			   alt_1 = 0;
		   }
		}

		int ii;
		for(ii=0;ii<50000;ii++);

}

/* END main */
/*!
** @}
*/
