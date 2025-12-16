#include "stm32f091xc.h"
#include "stdbool.h"

#if !defined(DMA_TIMER1_DEFINED)
	#define DMA_TIMER1_DEFINED
	
	void InitDmaTimer1(void);
	void StartDmaTimer1(uint32_t memoryAddress, uint16_t bytesToSend);
#endif