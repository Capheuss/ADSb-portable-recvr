/**
 * @file Lab5.c
 * @author your name (you@domain.com), Jonathan Valvano, Matthew Yu
 *    <TA NAME and LAB SECTION # HERE>
 * @brief
 *    An empty main file for running lab5.
 *    Feel free to edit this to match your specifications.
 *
 *    For this lab, the team must implement an audio player. The audio player
 *    must interface with (at minimum) two switches and the TLV5618 SPI DAC. The
 *    audio player must be able to play, pause, and rewind music, and should
 *    have extra functionality defined by the user in the requirements document.
 *    The LCD and other hardware may be used.
 * 
 *    Starter code includes the function definitions for the TLV5618 SPI
 *    DAC. The team must implement this driver and the driver must be written at
 *    a low level without calling TivaWare or ValvanoWare driver code. See
 *    inc/DAC.h for more details.
 * 
 *    The TA (Matthew) suggests the students consider the data structure design
 *    and abstractions required to play songs. What is a song? What is a note?
 *    What is a rest? How can one play chords? How can one queue songs?
 * 
 *    Other than the TLV5618 driver, this assignment is open ended, so teams
 *    must architect features of this audio player beyond the base requirements
 *    and design the relevant drivers. Feel free to use drivers made from
 *    previous labs (or build off of Lab 3 and 4). 
 * 
 *    Good luck!
 * 
 * @version 0.1
 * @date 2022-02-11 <REPLACE WITH DATE OF LAST REVISION>
 *
 * @copyright Copyright (c) 2022
 * @note Potential Pinouts:
 *    Backlight (pin 10) connected to +3.3 V
 *    MISO (pin 9) unconnected
 *    SCK (pin 8) connected to PA2 (SSI0Clk)
 *    MOSI (pin 7) connected to PA5 (SSI0Tx)
 *    TFT_CS (pin 6) connected to PA3 (SSI0Fss)
 *    CARD_CS (pin 5) unconnected
 *    Data/Command (pin 4) connected to PA6 (GPIO)
 *    RESET (pin 3) connected to PA7 (GPIO)
 *    VCC (pin 2) connected to +3.3 V
 *    Gnd (pin 1) connected to ground
 * 
 *    
 *
 *    Warning. Initial code for the RGB driver creates bright flashing lights. Remove this code
 *    and do not run if you have epilepsy.
 */

/* This example accompanies the book
   "Embedded Systems: Real Time Interfacing to Arm Cortex M Microcontrollers",
   ISBN: 978-1463590154, Jonathan Valvano, copyright (c) 2021

 Copyright 2022 by Jonathan W. Valvano, valvano@mail.utexas.edu
    You may use, edit, run or distribute this file
    as long as the above copyright notice remains
 THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 VALVANO SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 For more information about my classes, my research, and my books, see
 http://users.ece.utexas.edu/~valvano/
 */

/** File includes. */
#include <stdio.h>
#include <stdint.h>
#include <math.h>

/* Register definitions. */
#include "./inc/tm4c123gh6pm.h"
/* Clocking. */
#include "./inc/PLL.h"
/* Clock delay and interrupt control. */
#include "./inc/CortexM.h"
/* Initialization of all the pins. */
#include "./inc/Unified_Port_Init.h"
/* Talking to PC via UART. */
#include "./inc/UART.h"
/* ST7735 display. */
#include "./inc/ST7735.h"
/* Add whatever else you need here! */
#include "./lib/RGB/RGB.h"

/* NOTE: We suggest using the ./inc/ADCSWTrigger.h and the ./inc/TimerXA.h headers. */
#include "./inc/DAC.h"
#include "./inc/Dump.h"
#include "Switch.h"
#include "./inc/Timer1A.h"
#include "./inc/ADCSWTrigger.h"
#include "Music.h"
#include "./inc/Timer2A.h"
#include "./inc/Timer3A.h"
//#include "./inc/SysTick.h"
#include "./inc/SysTickInts.h"
#include "notetypes.h"
#include "Dump.h"

/** MMAP Pin definitions. */
#define PF0   (*((volatile uint32_t *)0x40025004)) // Left Button
#define PF1   (*((volatile uint32_t *)0x40025008)) // RED LED
#define PF2   (*((volatile uint32_t *)0x40025010)) // BLUE LED
#define PF3   (*((volatile uint32_t *)0x40025020)) // GREEN LED
#define PF4   (*((volatile uint32_t *)0x40025040)) // Right Button
uint32_t buttonSampleFreq = 10;
//uint32_t clockFrequency = 80000000;

void Pause(void);
void DelayWait10ms(uint32_t n);
extern int song_counter;
extern bool music_play;
extern struct song f1;
extern bool turnOffMusic;
extern bool turnOnMusic;

//#define	WHOLE 4
//#define	HALF	2
//#define	QUARTER	1
//#define	EIGHTH	1/2
//#define	DOTWHOLE	6
//#define	DOTHALF	3	
//#define	DOTQUARTER	3/2	
//#define	DOTEIGHTH	3/4


int main(void) {
    DisableInterrupts();

    /* Interrupts currently being used:
       Timer0A, pri7 - RGB flashing
       UART0, pri7 - PC communication
    */
    
    /* PLL Init. */
    PLL_Init(Bus80MHz);

    /* Allow us to talk to the PC via PuTTy! Check device manager to see which
       COM serial port we are on. The baud rate is 115200 chars/s. */
    UART_Init();

    /* Start up display. */
    //ST7735_InitR(INITR_REDTAB);

    /* Initialize all ports. */
    Unified_Port_Init();

    /* Start RGB flashing. WARNING! BRIGHT FLASHING COLORS. DO NOT RUN IF YOU HAVE EPILEPSY. */
    RGBInit();
		
		Music_Init();
		
		dac_init();

    /* Allows any enabled timers to begin running. */
    //EnableInterrupts();

    /* Print starting message to the PC and the ST7735. */
//    ST7735_FillScreen(ST7735_BLACK);
//    ST7735_SetCursor(0, 0);
//    ST7735_OutString(
//        "ECE445L Lab 5.\n"
//        "Press SW1 to start.\n");
    UART_OutString(
        "ECE445L Lab 5.\r\n"
        "Press SW1 to start.\r\n");
    Pause();

    /* Stop RGB and turn off any on LEDs. */
    RGBStop();
    PF1 = 0;
    PF2 = 0;
    PF3 = 0;

    /* Reset screen. */
//    ST7735_FillScreen(ST7735_BLACK);
//    ST7735_SetCursor(0, 0);
//    ST7735_OutString("Starting...\n");
    UART_OutString("Starting...\r\n");

	//	music_play = true;
		song_counter = 0;
		
		//Timer 1A handles switch monitoring
		Timer1A_Init(&Switches,(clockFrequency/buttonSampleFreq) - 1, 1);
		
		//Timer 2A handles frequency durations
		Timer2A_Init(&Play,clockFrequency, 2);
		
		//Timer 3A handles frequency generation
		//Timer3A_Init(&generateFrequency,clockFrequency, 3);
	
		JitterInit();
		
		EnableInterrupts();
		
		
//	while(1){
//		WaitForInterrupt();
//	}

    while (1) {
					if(turnOffMusic){
						Timer2A_Stop();
						Timer3A_Stop();
						turnOffMusic = false;
					}
					if(turnOnMusic){
						Timer2A_Init(&Play,clockFrequency, 2);
						turnOnMusic = false;
					}
					
//        while(music_play){
//					if(song_counter == f1.length){
//						//music_play = false;
//						song_counter = 0;
//						UART_OutString("Song done\n");
//						//break;
//					}
					
//					//sets frequency duration, frequency generated in Timer3's routine (Play)
//					//TIMER2_TAILR_R = f1.songNoteTypes[song_counter] * (((clockFrequency*30)/f1.tempo)*2);	
//					
//					Timer2A_Arm(f1.songNoteTypes[song_counter] * (((clockFrequency*30)/f1.tempo)*2),2);
				//	WaitForInterrupt();
////					TIMER2_ICR_R = TIMER_ICR_TATOCINT;
////					NVIC_ST_CTRL_R = 0;
//					song_counter++;
//				}
        
    }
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

void Pause(void) {
    while (PF4 == 0x00) {
        DelayWait10ms(10);
    }
    while (PF4 == 0x10) {
        DelayWait10ms(10);
    }
}