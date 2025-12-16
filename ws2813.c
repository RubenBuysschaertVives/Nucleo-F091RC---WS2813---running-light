#include "stm32f091xc.h"
#include "ws2813.h"
#include "dmatimer1.h"
#include "stdbool.h"

extern volatile bool busySending;

// Data voor één LED aanpassen.
void Ws2813SetLed(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED], uint32_t ledNumber, uint8_t red, uint8_t green, uint8_t blue)
{
	if(ledNumber < NUMBER_OF_LEDS)
	{
		ledData[ledNumber][0] = green;
		ledData[ledNumber][1] = red;
		ledData[ledNumber][2] = blue;	
	}
}

// Data versturen via Timer1 en DMA.
// Gebaseerd op: https://controllerstech.com/interface-ws2812-with-stm32/.
void Ws2813SendData(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED])
{
	// OPM: 50 (END_OF_FRAME) is nodig om een periode 'nul' door te sturen om het einde van de datastroom aan te geven.
	static uint16_t pwmData[8 * NUMBER_OF_COLORS_PER_LED * NUMBER_OF_LEDS + END_OF_FRAME];
	uint32_t index = 0, color = 0, i = 0;
	int32_t j = 0;
	
	busySending = true;
	
	// Overloop alle LED's.
	for(i = 0; i < NUMBER_OF_LEDS; i++)
	{
		color = 0;
		
		// De 24-bit voor de huidige LED in één variabele opslaan.
		color = (ledData[i][0] << 16) +  (ledData[i][1] << 8) + ledData[i][2];
		
		// De 24 bit overlopen en omzetten naar pwmData.
		for(j = (8 * NUMBER_OF_COLORS_PER_LED - 1); j >= 0; j--)
		{
			// Is er een 1, zet de juiste PWM-waarde voor die 1. Anders een nul...
			// Gebruik indien nodig een oscilloscoop om de gewenste tijden te meten.
			if((color & (1 << j)) != 0)
				pwmData[index] = 40;					// 40 zorgt voor de gewenste aantijd voor een digitale 1.
			else
				pwmData[index] = 15;					// 15 zorgt voor de gewenste aantijd voor een digitale 0.
			
			index++;
		}
	}
	
	// Reset doorsturen (via laag maken PWM).
	for(i = 0; i < END_OF_FRAME; i++)
		pwmData[index++] = 0;	
	
	// DMA gebruiken om de ingestelde PWM's naar buiten te schrijven.
	StartDmaTimer1((uint32_t)pwmData, index);
}
