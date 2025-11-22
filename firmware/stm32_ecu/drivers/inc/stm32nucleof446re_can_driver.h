/*
 * stm32nucleof446re_can_driver.h
 */
#ifndef INC_stm32nucleof446re_CAN_DRIVER_H_
#define INC_stm32nucleof446re_CAN_DRIVER_H_

#include "stm32nucleof446re.h"

/*
 * Configuration structure for CAN
 */
typedef struct
{
	uint32_t Mode;       // Normal, Loopback, Silent, etc.
	uint32_t Prescaler;  // Clock prescaler
	uint32_t SJW;        // Resynchronization Jump Width
	uint32_t BS1;        // Time segment 1
	uint32_t BS2;        // Time segment 2
} CAN_Config_t;

/*
 * Handle structure for CAN
 */
typedef struct
{
	CAN_RegDef_t *pCANx;
	CAN_Config_t CAN_Config;
} CAN_Handle_t;

/*
 * CAN Mode Definitions
 */
#define CAN_MODE_NORMAL     0
#define CAN_MODE_LOOPBACK   1
#define CAN_MODE_SILENT     2
#define CAN_MODE_SILENT_LB  3

/*
 * Driver APIs
 */
void CAN_Init(CAN_Handle_t *pCANHandle);
void CAN_Tx(CAN_Handle_t *pCANHandle, uint32_t ID, uint8_t *pData, uint8_t Len);

#endif /* INC_stm32nucleof446re_CAN_DRIVER_H_ */
