/*
 * stm32nucleof446re_can_driver.c
 */
#include "stm32nucleof446re_can_driver.h"

void CAN_Init(CAN_Handle_t *pCANHandle)
{
	// 1. Enable Peripheral Clock
	if(pCANHandle->pCANx == CAN1)
	{
		CAN1_PCLK_EN();
	}
	else if(pCANHandle->pCANx == CAN2)
	{
		CAN2_PCLK_EN();
	}

	// 2. Enter Initialization Mode (Request Init)
	pCANHandle->pCANx->MCR |= (1 << 0); // Set INRQ
	while(!(pCANHandle->pCANx->MSR & (1 << 0))); // Wait for INAK

	// 3. Exit Sleep Mode
	pCANHandle->pCANx->MCR &= ~(1 << 1); // Clear SLEEP
	while(pCANHandle->pCANx->MSR & (1 << 1)); // Wait for SLEEP to clear

	// 4. Configure Timing (BTR Register)
	pCANHandle->pCANx->BTR = 0;
	pCANHandle->pCANx->BTR |= (pCANHandle->CAN_Config.Mode << 30); // Loopback/Normal
	pCANHandle->pCANx->BTR |= (pCANHandle->CAN_Config.SJW << 24);
	pCANHandle->pCANx->BTR |= (pCANHandle->CAN_Config.BS1 << 16);
	pCANHandle->pCANx->BTR |= (pCANHandle->CAN_Config.BS2 << 20);
	pCANHandle->pCANx->BTR |= (pCANHandle->CAN_Config.Prescaler - 1);

	// 5. Configure Filters (Accept All)
	pCANHandle->pCANx->FMR |= (1 << 0); // FINIT
	pCANHandle->pCANx->FA1R &= ~(1 << 0); // Deactivate Filter 0
	pCANHandle->pCANx->FS1R |= (1 << 0);  // 32-bit scale
	pCANHandle->pCANx->FM1R &= ~(1 << 0); // ID Mask Mode
	pCANHandle->pCANx->FRxR[0] = 0x00000000; // ID = 0
	pCANHandle->pCANx->FRxR[1] = 0x00000000; // Mask = 0
	pCANHandle->pCANx->FFA1R &= ~(1 << 0); // FIFO 0
	pCANHandle->pCANx->FA1R |= (1 << 0);   // Activate Filter 0
	pCANHandle->pCANx->FMR &= ~(1 << 0);   // Exit Filter Init

	// 6. Leave Initialization Mode
	pCANHandle->pCANx->MCR &= ~(1 << 0); // Clear INRQ
	while(pCANHandle->pCANx->MSR & (1 << 0)); // Wait for INAK to clear
}

void CAN_Tx(CAN_Handle_t *pCANHandle, uint32_t ID, uint8_t *pData, uint8_t Len)
{
	// 1. Wait for a Transmit Mailbox to be empty
	while( ! (pCANHandle->pCANx->TSR & ( (1<<26) | (1<<27) | (1<<28) )) );

	// 2. Identify which mailbox is empty
	uint8_t mbx_idx = 0;
	if(pCANHandle->pCANx->TSR & (1<<26)) mbx_idx = 0;
	else if(pCANHandle->pCANx->TSR & (1<<27)) mbx_idx = 1;
	else if(pCANHandle->pCANx->TSR & (1<<28)) mbx_idx = 2;

	// 3. Mailbox Registers (Pointer Math)
	volatile uint32_t *pTIxR  = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x180 + (0x10 * mbx_idx) );
	volatile uint32_t *pTDTxR = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x184 + (0x10 * mbx_idx) );
	volatile uint32_t *pTDLxR = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x188 + (0x10 * mbx_idx) );
	volatile uint32_t *pTDHxR = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x18C + (0x10 * mbx_idx) );

	// 4. Load ID (Standard Identifier)
	*pTIxR &= ~(0x7FF << 21);
	*pTIxR |= (ID << 21);
	*pTIxR &= ~(1 << 2); // Standard ID

	// 5. Load DLC
	*pTDTxR &= ~(0xF);
	*pTDTxR |= (Len & 0xF);

	// 6. Load Data
	uint32_t data_l = 0;
	uint32_t data_h = 0;
	for(int i=0; i<Len; i++)
	{
		if(i < 4) data_l |= (pData[i] << (8*i));
		else      data_h |= (pData[i] << (8*(i-4)));
	}
	*pTDLxR = data_l;
	*pTDHxR = data_h;

	// 7. Request Transmission
	*pTIxR |= (1 << 0);
}

void CAN_Rx(CAN_Handle_t *pCANHandle, uint32_t *pID, uint8_t *pData, uint8_t *pLen)
{
	// 1. Check if FIFO 0 is not empty (FMP0 bits in RF0R register)
	if(pCANHandle->pCANx->RF0R & (3 << 0))
	{
		// 2. Read ID (Standard or Extended)
		// We assume Standard ID for this project (IDE bit check omitted for simplicity)
		*pID = (pCANHandle->pCANx->FRxR[0] >> 21) & 0x7FF; // Use Mailbox 0 of FIFO (RI0R mapped to FRxR[0] offset roughly)

        // Wait! The Register Map struct for FIFO is tricky.
        // The Receive FIFO registers are: RI0R, RDT0R, RDL0R, RDH0R.
        // These are located at offset 0x1B0.
        // Let's use raw pointer math to be safe and accurate like we did for Tx.

        volatile uint32_t *pRI0R  = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x1B0 );
        volatile uint32_t *pRDT0R = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x1B4 );
        volatile uint32_t *pRDL0R = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x1B8 );
        volatile uint32_t *pRDH0R = (volatile uint32_t *)( (uint32_t)pCANHandle->pCANx + 0x1BC );

        // Read ID (STID is bits 31:21)
        *pID = (*pRI0R >> 21) & 0x7FF;

        // Read DLC (Bits 3:0)
        *pLen = (*pRDT0R & 0xF);

        // Read Data
        uint32_t data_l = *pRDL0R;
        uint32_t data_h = *pRDH0R;

        for(int i=0; i<*pLen; i++)
        {
            if(i < 4) pData[i] = (data_l >> (8*i)) & 0xFF;
            else      pData[i] = (data_h >> (8*(i-4))) & 0xFF;
        }

        // 3. Release the FIFO (RFOM0 bit in RF0R)
        pCANHandle->pCANx->RF0R |= (1 << 5);
	}
    else
    {
        *pLen = 0; // No message received
    }
}
