#include "stm32f091xc.h"
#include "dmatimer1.h"
#include "leds.h"

extern volatile bool busySending;

// TODO: je kan wellicht ook gebruik maken van het TIM1_CH2 kanaal i.p.v. TIM1_UP... Wat is de beste keuze?

// DMA instellen op Timer 1 CH2.
void InitDmaTimer1(void)
{
	RCC->AHBENR |= RCC_AHBENR_DMAEN;												// DMA van klok voorzien.
	DMA1_Channel5->CCR &= ~DMA_CCR_EN;											// Channel 5 disable (DMA-actie nog niet starten).
	DMA1_Channel5->CNDTR = 0;																// Het aantal bytes dat verstuurd moet worden.
//	DMA1_Channel2->CPAR = (uint32_t)peripheralAddress;			// Het startadres van de 'peripheral' kiezen.
//	DMA1_Channel2->CMAR = (uint32_t)memoryAddress;					// Het startadres van de 'memory' kiezen.
	DMA1_Channel5->CCR &= ~DMA_CCR_MEM2MEM;									// Memory to peripheral.
	DMA1_Channel5->CCR &= ~DMA_CCR_CIRC;										// Niet circulair (optioneel na reset).
	DMA1_Channel5->CCR |= DMA_CCR_PL_0;											// Medium priority.
	DMA1_Channel5->CCR |= DMA_CCR_PSIZE_0;									// Peripheral data size = 16 bit.
	DMA1_Channel5->CCR |= DMA_CCR_MSIZE_0;									// Memory data size = 16 bit.
	DMA1_Channel5->CCR |= DMA_CCR_MINC;											// Memory increment.
	DMA1_Channel5->CCR &= ~DMA_CCR_PINC;										// No peripheral increment.
	DMA1_Channel5->CCR |= DMA_CCR_DIR;											// Direction is van memory naar peripheral.	
	DMA1_Channel5->CCR |= DMA_CCR_TCIE;											// Transfert complete interrupt enable.

	// TIM1_UP aan DMA1 channel 5 koppelen (optioneel).
	DMA1->CSELR &= ~DMA_CSELR_C5S;
	
	// OPM: DMA UDE bit nog zetten in TIM1 DIER register!

	NVIC_SetPriority(DMA1_Ch4_7_DMA2_Ch3_5_IRQn, 0);
	NVIC_EnableIRQ(DMA1_Ch4_7_DMA2_Ch3_5_IRQn);
}

// DMA starten.
void StartDmaTimer1(uint32_t memoryAddress, uint16_t bytesToSend)
{
	// Indien alle voorgaande bytes verzonden zijn, start nieuwe burst.
	if(DMA1_Channel5->CNDTR == 0)
	{					
		DMA1_Channel5->CCR &= ~DMA_CCR_EN;											// Channel 5 disable (DMA-actie nog niet starten).
		DMA1_Channel5->CNDTR = bytesToSend;											// Het aantal bytes dat verstuurd moet worden.
		DMA1_Channel5->CPAR = (uint32_t)(&(TIM1->CCR2));					// Het startadres van de 'peripheral' kiezen.
		DMA1_Channel5->CMAR = (uint32_t)memoryAddress;					// Het startadres van de 'memory' kiezen.
		DMA1_Channel5->CCR |= DMA_CCR_EN;												// Channel 5 enable (DMA-actie starten).
		
		// Aangeven dat DMA-transfer bezig is.
		busySending = true;
	}
}

void DMA1_Ch4_7_DMA2_Ch3_5_IRQHandler(void)
{
	// Channel 5 disable (DMA-actie stoppen).
	DMA1_Channel5->CCR &= ~DMA_CCR_EN;			
	
	// DMA transfer complete interrupt flag resetten voor channel 5.
	DMA1->IFCR |= DMA_IFCR_CGIF5;
	
	// Melding geven aan de hoofdlus dat het verzenden afgelopen is (optioneel).
	busySending = false;
	
	// Visueel aangeven (optioneel).
	ToggleLed(1);
}
