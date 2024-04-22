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


void Pause(void);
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
flight_t storedFlights [10];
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

    /* Allows any enabled timers to begin running. */
    EnableInterrupts();

    /* Print starting message to the PC and the ST7735. */
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetCursor(0, 0);
    ST7735_OutString(
        "ECE445L Final lab.\n"
        "Press Prev. Page to start.\n");
    Pause();

    /* Stop RGB and turn off any on LEDs. */
    RGBStop();
    PF1 = 0;
    PF2 = 0;
    PF3 = 0;

    /* Reset screen. */
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetCursor(0, 0);
    ST7735_OutString("Starting...\n");
		
		#if ADSB_MODE == ADSB_RECIEVER

			DisableInterrupts();
			//si4362_Init();
			HC12_Init();
			Buttons_Init(&ChangeFreq, &RefreshData, &NextPage, &PrevPage);
			Timer0A_Init(&AutoRefresh, BUSCLOCKFREQ, 4);
			
			for (uint8_t i = 0; i < 10; i++){
				storedFlights[i].icao = NULL;
			}
			
			DisplayInit(storedFlights);
			EnableInterrupts();
			
			adsb_HC12_parser(storedFlights);
		
		#elif ADSB_MODE == ADSB_TRANSMITTER
		
			DisableInterrupts();
			UART_Init();
			HC12_Init();
			ADC0_InitSWTriggerSeq3(10);
			Timer0A_Init(&changeTestFlights, BUSCLOCKFREQ, 4);
			EnableInterrupts();
			
			char *param;
			changeTestFlights();
			
			while(1){
				
				for(uint8_t i = 0; i < 10; i++){
					param = "\0";
				
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" callsign ");
					HC12_Out(transmitFlights[i].callsign);
					HC12_EndCmd();
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" dest ");
					HC12_Out(transmitFlights[i].destination);
					HC12_EndCmd();
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" nss ");
					Uint32ToString(param, transmitFlights[i].gNSSpeed);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" ews ");
					Uint32ToString(param, transmitFlights[i].gEWSpeed);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" vspeed ");
					Uint32ToString(param, transmitFlights[i].vSpeed);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" lat ");
					Uint32ToString(param, transmitFlights[i].latitude);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" long ");
					Uint32ToString(param, transmitFlights[i].longitude);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";
					
					HC12_Out(transmitFlights[i].icao);
					HC12_Out(" alt ");
					Uint32ToString(param, transmitFlights[i].altitude);
					HC12_Out(param);
					HC12_EndCmd();
					param = "\0";				
				}
			}
		
		#endif
		
		return 1;
}

void Uint32ToString(char *s, uint32_t n){

	if(n >= 10){
    Uint32ToString(s, n/10);
    n = n%10;
  }
	
	/* n is between 0 and 9 */
	char newN = '0' + n;
	char newS[2] = {newN, '\0'};
  strcat(s,newS);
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

void Pause(void) {
	
    while (PC7 == 0x00) {
        DelayWait10ms(10);
    }
    while (PC7 == 0x10) {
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

	pageIndex = (pageIndex) % 10;
	RefreshData();
}
	
void PrevPage(void){

	pageIndex--;
	pageIndex = (pageIndex < 0 )? pageIndex : 9;
	RefreshData();
}
	
void ChangeFreq(void){
	
	enable433 = !enable433;
	if (enable433){
	
		Output_Clear();
		ST7735_SetCursor(0,0);
		ST7735_OutString("Frequnecy set to 433 MHz\n\r");
	} else {
	
		Output_Clear();
		ST7735_SetCursor(0,0);
		ST7735_OutString("Frequnecy set to 978 MHz\n\r");
	}
	
	DelayWait10ms(100);
	RefreshData();
}
	
void AutoRefresh(void){
	
	refreshTime = (refreshTime + 1) % 120;
	if (!refreshTime) RefreshData();
}
