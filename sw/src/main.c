/**
 * @file        main.c
 * @author      Christopher Rodolph, Jimmy Mahon, Pierce Mannikarote, Chieh-An Chen, Jonathan Valvano, Matthew Yu
 *              <TA: Burak Biyikli>
 * @brief       Transmitter and Reciever for flight data over 978MHz/433MHz using the HC12 Module and si4362 reciever 
 * @version     0.1.0
 * @date        2024-04-22
 * @note        Pinouts:
 *                  Backlight (pin 10) connected to +3.3 V
 *                  MISO (pin 9) unconnected
 *                  SCK (pin 8) connected to PA2 (SSI0Clk)
 *                  MOSI (pin 7) connected to PA5 (SSI0Tx)
 *                  TFT_CS (pin 6) connected to PA3 (SSI0Fss)
 *                  CARD_CS (pin 5) unconnected
 *                  Data/Command (pin 4) connected to PA6 (GPIO)
 *                  RESET (pin 3) connected to PA7 (GPIO)
 *                  VCC (pin 2) connected to +3.3 V
 *                  Gnd (pin 1) connected to ground
 *
 *                  HC12 TX connected to PD6 (U2Rx)
 *                  HC12 RX connected to PD7 (U2Tx)
 *                  HC12 SET Connected to PB2 (GPIO)
 *                  HC12 VCC Connected to +3.3 V
 *                  HC12 SET Connected to ground
 *									
 *                  Si4362 CLK Connected to PD0 (SSI1CLK)
 *                  Si4362 nSEL Connected to PB3 (GPIO)
 *                  Si4362 SDO Connected to PD2 (SSI1Rx)
 *                  Si4362 SDI Connected to PD3 (SSI1Tx)
 *                  Si4362 GPIO0 Connected to PE0 (GPIO)
 *                  Si4362 GPIO1 Connected to PE1 (GPIO)
 *                  Si4362 GPIO2 Connected to PE2 (GPIO)
 *                  Si4362 GPIO3 Connected to PE3 (GPIO)
 *                  Si4362 Shutdown Connected to PE4 (GPIO)
 *                  Si4362 nIRQ Connected to PE5 (GPIO)
 *
 *                  Prev. Page Button Connected with 10k pull-up to PC7 (GPIO)
 *                  Next Page Button Connected with 10k pull-up to PC6 (GPIO)
 *                  Refresh Button Connected with 10k pull-up to PC5 (GPIO)
 *                  Change Freq. Button Connected with 10k pull-up to PC4 (GPIO)
 *									
 */

/** File includes. */
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

/* Register definitions. */
#include "../inc/tm4c123gh6pm.h"
/* Clocking. */
#include "../inc/PLL.h"
/* Clock delay and interrupt control. */
#include "../inc/CortexM.h"
/* Initialization of all the pins. */
#include "../inc/Unified_Port_Init.h"
/* Talking to PC via UART. */
#include "../inc/UART.h"
#include "../inc/UART2.h"
/* ST7735 display. */
#include "../inc/ST7735.h"

#include "../inc/Timer0A.h"
#include "../inc/ADCSWTrigger.h"


#include "si4362.h"
#include "HC12.h"
#include "adsb.h"
#include "encoder.h"
#include "Buttons.h"
#include "Display.h"
#include "ADSBTestData.h"
#include "adsbDecoder.h"

/* Add whatever else you need here! */
#include "../lib/RGB/RGB.h"


void RPause(void);
void TPause(void);
void DelayWait10ms(uint32_t n);
void RefreshData(void);
void NextPage (void);
void PrevPage(void);
void ChangeFreq(void);
void AutoRefresh(void);
void Uint32ToString(char *s, uint32_t n);
void changeTestFlights(void);

int8_t pageIndex = 0;
int refreshTime = 0;
bool enable433 = true;
flight_t storedFlights  [10];
flight_t transmitFlights[10];

#define ADSB_TRANSMITTER 	0
#define ADSB_RECIEVER 	1
#define ADSB_MODE  ADSB_TRANSMITTER

int main(void) {
    /* Disable interrupts for initialization. */
    DisableInterrupts();

    /* Initialize clocking. */
    PLL_Init(Bus80MHz);

    /* Initialize all ports. */
    Unified_Port_Init();

    /* Start RGB flashing. WARNING! BRIGHT FLASHING COLORS. DO NOT RUN IF YOU HAVE EPILEPSY. */
    RGBInit();
	
		ST7735_InitR(INITR_REDTAB);
	
		UART_Init();
	
		UART2_Init();

    /* Allows any enabled timers to begin running. */
    EnableInterrupts();

    /* Print starting message to the PC and the ST7735. */
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetCursor(0, 0);
		
		#if ADSB_MODE == ADSB_RECIEVER
		
			ST7735_OutString(
        "ECE445L Final lab.\n"
        "Press Prev. Page\n"
				"to start.\n");
				
			RPause();

			/* Stop RGB and turn off any on LEDs. */
			RGBStop();
					
			PF1 = 1<<1;
			PF2 = 1<<2;
			PF3 = 1<<3;

			/* Reset screen. */
			ST7735_FillScreen(ST7735_BLACK);
			ST7735_SetCursor(0, 0);
			ST7735_OutString("Starting...\n\r");
			
			for (uint8_t i = 0; i < 10; i++){
				storedFlights[i] = ADSB_Flight_Init(NULL, NULL, NULL, 0, 0, 0, 0, 0, 0);
			}
			
			DisplayInit(storedFlights);
			
			//si4362_Init();
			HC12_Init();
			
			Buttons_Init(&ChangeFreq, &RefreshData, &NextPage, &PrevPage);
			Timer0A_Init(&AutoRefresh, BUSCLOCKFREQ, 4);
			
			AutoRefresh();
			
			adsb_HC12_parser(storedFlights);
		
		#elif ADSB_MODE == ADSB_TRANSMITTER
		
			UART_OutString(
        "ECE445L Final lab.\n\r"
        "Press SW2 to start.\n\r");
				
			TPause();

			/* Stop RGB and turn off any on LEDs. */
			RGBStop();
			
			PF1 = 0<<1;
			PF2 = 0<<2;
			PF3 = 0<<3;
			
			UART_OutString("Starting...\n\r");
			
			DisableInterrupts();
			ADC0_InitSWTriggerSeq3(10);
			Timer0A_Init(&changeTestFlights, BUSCLOCKFREQ, 4);
			EnableInterrupts();
			
			HC12_Init();
			
			changeTestFlights();
			
			while(1){
				
				for(uint8_t i = 0; i < 10; i++){
				
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" callsign ");
					UART_OutString(" callsign ");
					HC12_OutString(transmitFlights[i].callsign);
					UART_OutString(transmitFlights[i].callsign);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" dest ");
					UART_OutString(" dest ");
					HC12_OutString(transmitFlights[i].destination);
					UART_OutString(transmitFlights[i].destination);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" nss ");
					UART_OutString(" nss ");
					HC12_OutUDec(transmitFlights[i].gNSSpeed);
					UART_OutUDec(transmitFlights[i].gNSSpeed);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" ews ");
					UART_OutString(" ews ");
					HC12_OutUDec(transmitFlights[i].gEWSpeed);
					UART_OutUDec(transmitFlights[i].gEWSpeed);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" vspeed ");
					UART_OutString(" vspeed ");
					HC12_OutUDec(transmitFlights[i].vSpeed);
					UART_OutUDec(transmitFlights[i].vSpeed);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" lat ");
					UART_OutString(" lat ");
					HC12_OutUDec(transmitFlights[i].latitude);
					UART_OutUDec(transmitFlights[i].latitude);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" long ");
					UART_OutString(" long ");
					HC12_OutUDec(transmitFlights[i].longitude);
					UART_OutUDec(transmitFlights[i].longitude);
					HC12_EndCmd();
					UART_OutString("\n\r");
					
					HC12_OutString(transmitFlights[i].icao);
					UART_OutString(transmitFlights[i].icao);
					HC12_OutString(" alt ");
					UART_OutString(" alt ");
					HC12_OutUDec(transmitFlights[i].altitude);
					UART_OutUDec(transmitFlights[i].altitude);
					HC12_EndCmd();
					UART_OutString("\n\r");				
				}
			}
		
		#endif
		
		return 1;
}

/** Function Implementations. */
void DelayWait10ms(uint32_t n) {
	
    uint32_t volatile time;
    while (n){
        time = 727240 * 2 / 91;  // 10msec
        while (time){
            --time;
        }
        --n;
    }
}

void RPause(void) {
	
    while (PC7 == 0x00) {
        DelayWait10ms(10);
    }
    while (PC7 == 0x80) {
        DelayWait10ms(10);
    }
}

void TPause(void) {
	
    while (PF0 == 0x00) {
        DelayWait10ms(10);
    }
    while (PF0 == 0x01) {
        DelayWait10ms(10);
    }
}

uint32_t seconds = 0;
uint32_t sample1, sample2, sample3, tfIndex;
void changeTestFlights(void){

	if (!seconds){
	
		sample1 = ADC0_InSeq3();
		sample2 = ADC0_InSeq3();
		sample3 = ADC0_InSeq3();
		
		tfIndex = ((sample1 * sample2 * sample3) >> 3) % 20;
		
		for(uint8_t i = 0; i < 10; i++){
		
			transmitFlights[i] = testFlightData[tfIndex];
			tfIndex = (tfIndex + 1) % 20;
		}
	}
	
	seconds = (seconds + 1) % 240;
}


void RefreshData(void){

	FlightPage(pageIndex);
}
	
void NextPage (void){

	pageIndex = (pageIndex + 1) % 10;
	RefreshData();
}
	
void PrevPage(void){

	pageIndex--;
	pageIndex = (pageIndex < 0 )? 9 : pageIndex;
	RefreshData();
}
	
void ChangeFreq(void){
	
	enable433 = !enable433;
	if (enable433){
	
		Output_Clear();
		ST7735_SetCursor(0,0);
		ST7735_OutString("Frequnecy set to:\n" 
										 "433 MHz\n\r");
	} else {
	
		Output_Clear();
		ST7735_SetCursor(0,0);
		ST7735_OutString("Frequnecy set to:\n"
										 "978 MHz\n\r");
	}
	
	DelayWait10ms(500);
	RefreshData();
}
	
void AutoRefresh(void){
	
	if (!refreshTime) RefreshData();
	refreshTime = (refreshTime + 1) % 120;
}
