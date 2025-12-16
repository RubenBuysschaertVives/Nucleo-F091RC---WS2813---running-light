// Deze code kan een stukje LED-strip met 5 LED's van het type WS2813 aansturen.
// Wanneer er 'UP' of 'DOWN' aangeleverd wordt via UART2, loopt een looplicht in de juiste zin.


// Includes.
#include "stm32f091xc.h"
#include "stdio.h"
#include "stdbool.h"
#include "leds.h"
#include "buttons.h"
#include "usart2.h"
#include "ad.h"
#include "timer1.h"
#include "dmatimer1.h"
#include "ws2813.h"
#include "string.h"

// Defines.
#define MAX_NUMBER_OF_CHARS 50
#define LOOP_DELAY 200

// Functie prototypes.
void SystemClock_Config(void);
void InitIo(void);
void WaitForMs(uint32_t timespan);
void ClearData(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED]);

// Variabelen aanmaken.
volatile bool busySending = false;
static bool direction = true;
static int16_t count = 0;
static volatile uint32_t ticks = 0;
static uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED];
static int16_t receivedData = 0;
static volatile uint8_t indexer = 0;
static char receivedText[MAX_NUMBER_OF_CHARS];
static volatile bool newDataReceived = true, userLedState = false;

// Entry point.
int main(void)
{
	// Initialisaties.
	SystemClock_Config();
	InitIo();
	InitButtons();
	InitLeds();
	InitUsart2(9600);
	InitAd();
	InitDmaTimer1();
	InitTimer1();
	
	// Laten weten dat we opgestart zijn, via de USART2 (USB).
	StringToUsart2("Reboot\r\n");
	
	// Afhankelijk van de startrichting, de count initialiseren.
	if(direction)
		count = 0;
	else
		count = NUMBER_OF_LEDS - 1;
	
	// Oneindige lus starten.
	while (1)
	{
		// Is er UART-data binnengekomen? Wissel van richting indien nodig.
		if(newDataReceived)
		{
			// Vlag resetten.
			newDataReceived = false;
			
			// Is het "UP"?
			if(strncmp(receivedText, "UP", 2) == 0)
				direction = true;
			
			// Is het "DOWN"?
			if(strncmp(receivedText, "DOWN", 4) == 0)
				direction = false;
			
			// Alle data wissen zodat 'opnieuw gestart' kan worden.
			ClearData(ledData);
		}
		
		
		// Data voor de LED's voorbereiden.
		if(direction)
		{
			// Lichtblauw looplicht maken.
			ClearData(ledData);
			Ws2813SetLed(ledData, count, 0, 0, 255);
			
			// Opschuiven naar boven.
			count++;
			
			// Terugkeren naar onder indien nodig.
			if(count >= NUMBER_OF_LEDS)
				count = 0;
		}
		else
		{
			// Lichtblauw looplicht maken.
			ClearData(ledData);
			Ws2813SetLed(ledData, count, 0, 0, 255);
			
			// Opschuiven naar beneden.
			count--;
			
			// Terugkeren naar boven indien nodig.
			if(count < 0)
				count = NUMBER_OF_LEDS - 1;
		}
		
		
		// Klaar met verzenden van de vorige data naar de LED's?
		if(!busySending)
			// Verzend een nieuwe datastroom.
			Ws2813SendData(ledData);
		
		
		// Snelheid van het looplicht bepalen.
		WaitForMs(LOOP_DELAY);
	}
	
	// Terugkeren zonder fouten... (unreachable).
	return 0;
}

// Array met LED-data wissen.
void ClearData(uint8_t ledData[NUMBER_OF_LEDS][NUMBER_OF_COLORS_PER_LED])
{
	// Data om alle LED's te doven.
	for(uint8_t i = 0; i < NUMBER_OF_LEDS; i++)
		Ws2813SetLed(ledData, i, 0, 0, 0);
}

// Functie om extra IO's te initialiseren.
void InitIo(void)
{

}

// Handler die iedere 1ms afloopt. Ingesteld met SystemCoreClockUpdate() en SysTick_Config().
void SysTick_Handler(void)
{
	ticks++;
}

// Wachtfunctie via de SysTick.
void WaitForMs(uint32_t timespan)
{
	uint32_t startTime = ticks;
	
	while(ticks < startTime + timespan);
}

// Interrupt handler voor UART2 (USB VCOM-poort).
void USART2_IRQHandler(void)
{		
	// Is er een byte ontvangen?
	if((USART2->ISR & USART_ISR_RXNE) == USART_ISR_RXNE)
	{
		// Byte ontvangen, lees hem om alle vlaggen te wissen.
		uint8_t temp = USART2->RDR;		
		
		// Data opslaan en indexer een stap verder zetten.
		receivedText[indexer] = temp;
		if(indexer < MAX_NUMBER_OF_CHARS - 1)
			indexer++;
	}	

	// Timeout op de ontvangst... Gebruik die om te synchroniseren op de seriële communicatie.
	// Dit concept zorgt ervoor dat na bepaalde tijd, opnieuw gesynchroniseerd wordt.
	if((USART2->ISR & USART_ISR_RTOF) == USART_ISR_RTOF)
	{
		// Vlag wissen.
		USART2->ICR |= USART_ICR_RTOCF;		
		
		// Nieuwe lijn tekst melden.
		newDataReceived = true;

		// String correct afsluiten met nulkarakter.
		receivedText[indexer] = 0;

		// Melden via de user-LED (optioneel).
		userLedState = !userLedState;
		SetUserLed(userLedState);
		
		// Data-ontvangst hersynchroniseren.
		indexer = 0;
	}
}	

// Klokken instellen. Deze functie niet wijzigen, tenzij je goed weet wat je doet.
void SystemClock_Config(void)
{
	RCC->CR |= RCC_CR_HSITRIM_4;														// HSITRIM op 16 zetten, dit is standaard (ook na reset).
	RCC->CR  |= RCC_CR_HSION;																// Internal high speed oscillator enable (8MHz)
	while((RCC->CR & RCC_CR_HSIRDY) == 0);									// Wacht tot HSI zeker ingeschakeld is
	
	RCC->CFGR &= ~RCC_CFGR_SW;															// System clock op HSI zetten (SWS is status geupdatet door hardware)	
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);	// Wachten to effectief HSI in actie is getreden
	
	RCC->CR &= ~RCC_CR_PLLON;																// Eerst PLL uitschakelen
	while((RCC->CR & RCC_CR_PLLRDY) != 0);									// Wacht tot PLL zeker uitgeschakeld is
	
	RCC->CFGR |= RCC_CFGR_PLLSRC_HSI_PREDIV;								// 01: HSI/PREDIV selected as PLL input clock
	RCC->CFGR2 |= RCC_CFGR2_PREDIV_DIV2;										// prediv = /2		=> 4MHz
	RCC->CFGR |= RCC_CFGR_PLLMUL12;													// PLL multiplied by 12 => 48MHz
	
	FLASH->ACR |= FLASH_ACR_LATENCY;												//  meer dan 24 MHz, dus latency op 1 (p 67)
	
	RCC->CR |= RCC_CR_PLLON;																// PLL inschakelen
	while((RCC->CR & RCC_CR_PLLRDY) == 0);									// Wacht tot PLL zeker ingeschakeld is

	RCC->CFGR |= RCC_CFGR_SW_PLL; 													// PLLCLK selecteren als SYSCLK (48MHz)
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);	// Wait until the PLL is switched on
		
	RCC->CFGR |= RCC_CFGR_HPRE_DIV1;												// SYSCLK niet meer delen, dus HCLK = 48MHz
	RCC->CFGR |= RCC_CFGR_PPRE_DIV1;												// HCLK niet meer delen, dus PCLK = 48MHz	
	
	SystemCoreClockUpdate();																// Nieuwe waarde van de core frequentie opslaan in SystemCoreClock variabele
	SysTick_Config(48000);																	// Interrupt genereren. Zie core_cm0.h, om na ieder 1ms een interrupt 
																													// te hebben op SysTick_Handler()
}
