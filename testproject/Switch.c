#include "./inc/Unified_Port_Init.h"
#include "Music.h"
#include "notetypes.h"
#include "./inc/CortexM.h"
#include "./inc/UART.h"

extern int song_counter;
extern bool music_play;
extern struct song f1;
volatile bool turnOffMusic = false;
volatile bool turnOnMusic = false;
void Delay10msWait(uint32_t n);
void Pause4Button(void);

void Switches(void){
	//Delay10msWait(10);
//	Pause4Button();
	PB0 ^= 0x01;
	
	if(!(PC4&0x10)){
		if(music_play){
			music_play = false;
			turnOffMusic = true;
	//		UART_OutString("Music off");	
//			Timer2A_Stop();
//			Timer3A_Stop();
		}
		else{
			music_play = true;
			turnOnMusic = true;
	//		UART_OutString("Music on");
			
		}
	}
	if(!(PF4&0x10)){
		song_counter = 0;
	}
	PB0 ^= 0x01;
	
}

void Delay10msWait(uint32_t n) {
    uint32_t volatile time;
    while (n){
        time = 727240 * 2 / 91;  // 10msec
        while (time){
            --time;
        }
        --n;
    }
}

void Pause4Button(void) {
    while (PF4 == 0x00) {
        Delay10msWait(10);
    }
    while (PF4 == 0x10) {
        Delay10msWait(10);
    }
}