#include "stm32f091xc.h"
#include "timer1.h"

// Timer 1 instellen om de bittrein voor de WS2813 te genereren. Gebruik daarvoor DMA.
void InitTimer1(void)
{
	// Clock voor GPIO's inschakelen.
	RCC->AHBENR = RCC->AHBENR | RCC_AHBENR_GPIOAEN;
	
//	// Flanksteilheid maximaliseren (optioneel).
//	GPIOA->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR9;

	// PA9 moet TIM1_CH2 worden via alternate function 2
	GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER9) | GPIO_MODER_MODER9_1;			// Alternate function.
	GPIOA->AFR[1] |= 0x00000020;																									// Alternate function 2.	
	
	// Clock voorzien voor de timer1.
	RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;			
	
	// Prescaler en Auto Reload Register instellen.
	// 48000000/(1 * 60) = 800 000 Hz = 1,25µs periode.
	// Dat is precies de gewenste periode voor WS2813 LED's.
	TIM1->PSC = 0;
	TIM1->ARR = PWM_RESOLUTION - 1;
	
	// PWM op 0% zetten voor OC2.
	TIM1->CCR2 = 0;
	
	// Auto reload register preload.
	TIM1->CR1 |= TIM_CR1_ARPE;			
	
	// OC1, OC2 en OC3 instellen op PWM.
	TIM1->CCMR1 |= TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE;
	
	// PA9 = TIM1_CH2 output enable.
	TIM1->CCER |= TIM_CCER_CC2E;
	
	// Update DMA request enable.
	TIM1->DIER |= TIM_DIER_UDE;
	
	TIM1->BDTR |= TIM_BDTR_MOE; 																					// Enable output (MOE = 1).
	TIM1->CR1 |= TIM_CR1_CEN; 																						// Enable counter (CEN = 1).
	//TIM1->EGR |= TIM_EGR_UG;
}
