#include "stm32f091xc.h"
#include "stdbool.h"

#if !defined(TIMER1_DEFINED)
	#define TIMER1_DEFINED
	
	// 48000000/(1 * 60) = 800 000 Hz = 1,25µs periode.
	// Dat is precies de gewenste periode voor WS2813 LED's.
	#define PWM_RESOLUTION 60
	
	void InitTimer1(void);
#endif