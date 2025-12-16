#include "stm32f091xc.h"

#if !defined(WS2813_DEFINED)
	#define WS2813_DEFINED
	
	#define NUMBER_OF_LEDS 5
	#define NUMBER_OF_COLORS_PER_LED 3
	#define END_OF_FRAME 224								// Een 'reset' van de WS2813 LED's duurt280µs. Dan... 280µs / 1,25 µs = 224 Timer 1 periodes.
	
	void Ws2813SetLed(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED], uint32_t ledNumber, uint8_t red, uint8_t green, uint8_t blue);
	void Ws2813SendData(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED]);
#endif