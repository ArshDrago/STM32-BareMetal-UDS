/*
 * 018_can_uds.c
 * UDS Diagnostic Stack Main Loop
 * FIXED: GPIO Macros to match Course Driver (GPIO_PIN_NO_x)
 */
#include <string.h>
#include <stdio.h>
#include "stm32nucleof446re.h"
#include "stm32nucleof446re_gpio_driver.h"
#include "stm32nucleof446re_usart_driver.h"

#include "stm32nucleof446re_can_driver.h"

// --- Hardware Setup ---
// LED: PA5 (Nucleo Onboard LED)
// CAN: PA11 (RX), PA12 (TX)
// UART: PA2 (TX), PA3 (RX) (connected to ST-Link Virtual COM Port)

// Global Handles
CAN_Handle_t hcan1;
USART_Handle_t husart2;

// UDS Constants
#define UDS_REQ_ID  0x7E0
#define UDS_RES_ID  0x7E8

// Helper: Simple Delay
void delay(void) {
	for(uint32_t i = 0; i < 500000/2; i++);
}

// Helper: Send String to PC
void printmsg(char *msg) {
	USART_SendData(&husart2, (uint8_t*)msg, strlen(msg));
}

// 1. Configure GPIO for CAN (PA11/PA12)
void CAN1_GPIO_Init(void) {
	GPIO_Handle_t GpioCan;
	GpioCan.pGPIOx = GPIOA;
	GpioCan.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
	GpioCan.GPIO_PinConfig.GPIO_PinAltFunMode = 9; // AF9 for CAN1 on F446RE
	GpioCan.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
	GpioCan.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
	GpioCan.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;

	// TX (PA12)
	GpioCan.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12; // FIXED
	GPIO_Init(&GpioCan);

	// RX (PA11)
	GpioCan.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_11; // FIXED
	GPIO_Init(&GpioCan);
}

// 2. Configure GPIO for UART (PA2/PA3)
void USART2_GPIO_Init(void) {
	GPIO_Handle_t GpioUart;
	GpioUart.pGPIOx = GPIOA;
	GpioUart.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
	GpioUart.GPIO_PinConfig.GPIO_PinAltFunMode = 7; // AF7 for USART2
	GpioUart.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
	GpioUart.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PU;
	GpioUart.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;

	// TX (PA2)
	GpioUart.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_2; // FIXED
	GPIO_Init(&GpioUart);

	// RX (PA3)
	GpioUart.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_3; // FIXED
	GPIO_Init(&GpioUart);
}

// 3. Initialize UART Peripheral
void USART2_Init(void) {
	husart2.pUSARTx = USART2;
	husart2.USART_Config.USART_Baud = USART_STD_BAUD_115200;
	husart2.USART_Config.USART_HWFlowControl = USART_HW_FLOW_CTRL_NONE;
	husart2.USART_Config.USART_Mode = USART_MODE_TXRX;
	husart2.USART_Config.USART_NoOfStopBits = USART_STOPBITS_1;
	husart2.USART_Config.USART_WordLength = USART_WORDLEN_8BITS;
	husart2.USART_Config.USART_ParityControl = USART_PARITY_DISABLE;
	USART_Init(&husart2);
}

// 4. Initialize CAN Peripheral
void CAN1_Init(void) {
	hcan1.pCANx = CAN1;

	// Bit Timing Calculation for 16MHz HSI (Internal Clock)
	// Aim: 500kbps.
	// Tq = (Prescaler) / 16MHz.
	// Frame = 1 + BS1 + BS2.
	// Try: Prescaler=2 -> 8MHz clock (125ns Tq).
	// Total Tq per bit = 16 (125ns * 16 = 2000ns = 500kHz).
	// Segments: 1 (Sync) + 13 (BS1) + 2 (BS2) = 16 Tq.

	hcan1.CAN_Config.Prescaler = 2;
	hcan1.CAN_Config.Mode = CAN_MODE_LOOPBACK; // <--- IMPORTANT: SELF TEST MODE
	hcan1.CAN_Config.SJW = 1;
	hcan1.CAN_Config.BS1 = 13;
	hcan1.CAN_Config.BS2 = 2;

	CAN_Init(&hcan1);
}

int main(void) {
    char msg[50];

    // 1. Initialize UART FIRST (Critical Change)
    // We init UART before CAN so we can see debug logs immediately.
    USART2_GPIO_Init();
    USART2_Init();
    USART_PeripheralControl(USART2, ENABLE);

    // 2. Send First "Proof of Life" Message
    // If you see this, your UART hardware and HSI Clock are perfect.
    printmsg("DEBUG: UART Initialized. Starting Main Sequence...\r\n");

    // 3. Initialize GPIO for CAN
    CAN1_GPIO_Init();
    printmsg("DEBUG: CAN GPIO Init Done.\r\n");

    // 4. Initialize CAN Peripheral
    printmsg("DEBUG: Initializing CAN Peripheral... (If it hangs here, check Clocks)\r\n");

    // Note: This function waits for the INAK bit. If it hangs, we will see the message above
    // but NOT the message below.
    CAN1_Init();

    printmsg("DEBUG: CAN Init Successful. Entering Loop.\r\n");

    // C. Transmit a UDS Frame (Session Control Request: 02 10 03)
    uint8_t uds_data[8] = {0x02, 0x10, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00};

    // Rx Variables
    uint32_t rx_id;
    uint8_t rx_data[8];
    uint8_t rx_len;

    while(1) {
    	// 1. Send Frame
    	CAN_Tx(&hcan1, UDS_REQ_ID, uds_data, 8);
    	// printmsg("Tx UDS Request...\r\n"); // Comment out to reduce spam

        // 2. Check for Receive (Loopback will hear its own message immediately)
        CAN_Rx(&hcan1, &rx_id, rx_data, &rx_len);

        if(rx_len > 0)
        {
            char rxbuff[100];
            sprintf(rxbuff, "Rx ID: 0x%X | Data: %02X %02X %02X\r\n", (unsigned int)rx_id, rx_data[0], rx_data[1], rx_data[2]);
            printmsg(rxbuff);
        }

        	delay(); // Wait 0.5s
    	}

    return 0;
}
