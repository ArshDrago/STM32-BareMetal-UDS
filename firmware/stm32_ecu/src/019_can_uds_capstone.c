/*
 * 019_can_uds_capstone.c
 * Final Capstone: Bare-Metal UDS ECU with Self-Test Button
 */
#include <string.h>
#include <stdio.h>
#include "stm32nucleof446re.h"
#include "stm32nucleof446re_gpio_driver.h"
#include "stm32nucleof446re_usart_driver.h"
#include "stm32nucleof446re_can_driver.h"

// --- Configuration ---
#define UDS_REQ_ID      0x7E0
#define UDS_RES_ID      0x7E8
#define VIN_DID_MSB     0xF1
#define VIN_DID_LSB     0x90

// --- Globals ---
CAN_Handle_t hcan1;
USART_Handle_t husart2;
uint8_t device_vin[] = "GEMINI-2025"; // 11 Bytes (Example)

// --- Helpers ---
void delay(void) { for(volatile uint32_t i = 0; i < 500000/2; i++); }

void printmsg(char *msg) {
	USART_SendData(&husart2, (uint8_t*)msg, strlen(msg));
}

// --- Init Functions ---
void CAN1_GPIO_Init(void) {
	GPIO_Handle_t GpioCan;
	GpioCan.pGPIOx = GPIOA;
	GpioCan.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
	GpioCan.GPIO_PinConfig.GPIO_PinAltFunMode = 9;
	GpioCan.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
	GpioCan.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;

	// TX (PA12)
	GpioCan.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
	GpioCan.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12;
	GPIO_Init(&GpioCan);

	// RX (PA11) - Pull-Up Enabled for Stability
	GpioCan.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PU;
	GpioCan.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_11;
	GPIO_Init(&GpioCan);
}

void USART2_GPIO_Init(void) {
	GPIO_Handle_t GpioUart;
	GpioUart.pGPIOx = GPIOA;
	GpioUart.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
	GpioUart.GPIO_PinConfig.GPIO_PinAltFunMode = 7;
	GpioUart.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
	GpioUart.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PU;
	GpioUart.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
	GpioUart.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_2; // TX
	GPIO_Init(&GpioUart);
	GpioUart.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_3; // RX
	GPIO_Init(&GpioUart);
}

void Button_GPIO_Init(void) {
	GPIO_Handle_t GpioBtn;
	GpioBtn.pGPIOx = GPIOC;
	GpioBtn.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_IN;
	GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
	GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13; // Blue Button (PC13)
	GPIO_Init(&GpioBtn);
}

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

void CAN1_Init_Setup(void) {
	hcan1.pCANx = CAN1;
	hcan1.CAN_Config.Prescaler = 2;
	hcan1.CAN_Config.Mode = CAN_MODE_NORMAL; // Normal Mode
	hcan1.CAN_Config.SJW = 1;
	hcan1.CAN_Config.BS1 = 13;
	hcan1.CAN_Config.BS2 = 2;
	CAN_Init(&hcan1);
}

// --- UDS Logic ---
void UDS_Process_Message(uint32_t id, uint8_t *data, uint8_t len) {
	char dbg[100];
	uint8_t response[8] = {0};

	if(id != UDS_REQ_ID) return;

	uint8_t sid = data[1];

	if (sid == 0x22) { // Read Data By ID
		uint8_t did_msb = data[2];
		uint8_t did_lsb = data[3];

		if(did_msb == VIN_DID_MSB && did_lsb == VIN_DID_LSB) {
			printmsg("[UDS] Request: Read VIN\r\n");
			// Send VIN Response
			response[0] = 0x10;
			response[1] = 19;
			response[2] = 0x62;
			response[3] = did_msb;
			response[4] = did_lsb;
			response[5] = device_vin[0];
			response[6] = device_vin[1];
			response[7] = device_vin[2];
			CAN_Tx(&hcan1, UDS_RES_ID, response, 8);
			sprintf(dbg, "[UDS] Sent: VIN Part 1 (%c%c%c)\r\n", device_vin[0], device_vin[1], device_vin[2]);
			printmsg(dbg);
		}
	}
}

int main(void) {
	// 1. Init Drivers
	USART2_GPIO_Init();
	USART2_Init();
	USART_PeripheralControl(USART2, ENABLE);
	CAN1_GPIO_Init();
	Button_GPIO_Init();

	printmsg("\r\n--- UDS ECU SIMULATOR BOOT ---\r\n");

	CAN1_Init_Setup();
	printmsg("CAN Initialized (Loopback Mode).\r\n");
	printmsg("PRESS BLUE BUTTON to simulate a UDS Tool Request.\r\n");

	uint32_t rx_id;
	uint8_t rx_data[8];
	uint8_t rx_len;
	uint8_t btn_pressed = 0;

	while(1) {
		// A. Button Logic: When User presses button, simulate a TOOL sending a request
		if(!GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13)) { // Button Pressed (Low)
			if(btn_pressed == 0) {
				delay(); // Debounce
				printmsg("\r\n[TOOL] Injecting VIN Request (0x22 F1 90)...\r\n");

				// This is the simulation: We manually construct a "Tool" message
				// and put it on the bus.
				uint8_t req[] = {0x03, 0x22, 0xF1, 0x90, 0x00, 0x00, 0x00, 0x00};
				CAN_Tx(&hcan1, UDS_REQ_ID, req, 8);
				btn_pressed = 1;
			}
		} else {
			btn_pressed = 0;
		}

		// B. Receive Logic: The ECU listens to the bus.
		// Since we are in Loopback, it hears the message we just sent above.
		CAN_Rx(&hcan1, &rx_id, rx_data, &rx_len);
		if(rx_len > 0) {
			if(rx_id == UDS_REQ_ID) {
				UDS_Process_Message(rx_id, rx_data, rx_len);
			}
		}
	}
	return 0;
}
