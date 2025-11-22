/*
 * stm32nucleof446re_rcc_driver.h
 */

#ifndef INC_stm32nucleof446re_RCC_DRIVER_H_
#define INC_stm32nucleof446re_RCC_DRIVER_H_

#include "stm32nucleof446re.h"

//This returns the APB1 clock value
uint32_t RCC_GetPCLK1Value(void);

//This returns the APB2 clock value
uint32_t RCC_GetPCLK2Value(void);


uint32_t  RCC_GetPLLOutputClock(void);
#endif /* INC_stm32nucleof446re_RCC_DRIVER_H_ */
