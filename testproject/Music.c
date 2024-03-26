#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "f1.h"
#include "./inc/DAC.h"
#include "./inc//tm4c123gh6pm.h"
#include "./inc/UART.h"
#include "./inc/Unified_Port_Init.h"
#include "Dump.h"

uint8_t I = 0;
struct song f1;
int song_counter;
bool music_play;


void Music_Init(void){
	f1.tempo = 120;
	f1.songNotes = f1notes;
	f1.songNoteTypes = f1types;
	f1.songOctaves = f1octaves;
	f1.rests = f1rests;
	f1.length = 1;
	for(int i = 0; i < 1000; i++){
	f1.freqs[i] = getFrequency(f1.songNotes[i],f1.songOctaves[i]);
	}	
	song_counter = 0;
	music_play = true;
}

//Timer 2
void Play(void){
	PB1 ^= 0x2;
		if(f1.freqs[song_counter] >= 0 || f1.rests[song_counter] == 1){
			//UART_OutUDec(f1.freqs[song_counter]);
			//TIMER3_TAILR_R = (((1000000/f1.freqs[song_counter])/0.025)*2);
			//int audio_cycles = 80000000/f1.freqs[song_counter];
			//Timer3A_Init(&generateFrequency,clockFrequency, 3);
			
			//255 changed the pitch and made it ultra loud
			//Timer3A_Init(&generateFrequency, 80000000/(f1.freqs[song_counter]), 3);
			Timer3A_Init(&generateFrequency, 80000000/getFrequency(f1.songNotes[song_counter],f1.songOctaves[song_counter]), 3);
		}
		else{
			Timer3A_Stop();
			dac_output(0);
		}
		dac_output(0);
		Timer2A_Init(&Play,f1.songNoteTypes[song_counter] * (((clockFrequency*30)/f1.tempo)/2), 2);
		song_counter++;
		song_counter = song_counter %f1.length;
	 PB1 ^= 0x2;
	}

//Timer 3
void generateFrequency(void){
		PB2 ^= 0x4;
		TIMER3_ICR_R = TIMER_ICR_TATOCINT;
		I = (I+1)&0x1F;
		dac_output(Wave[I]);
		PB2 ^= 0x4;
}
	
	

int getFrequency(enum notes note, enum octaves octave){
	switch (note){
		case NA:
				return -1;
		case C:
				switch(octave){
					case LO:
						return 262;
						break;
					case MID:
						return 523;
						break;
					case HI:
						return 1046;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case B:
				switch(octave){
					case LO:
						return 247;
						break;
					case MID:
						return 494;
						break;
					case HI:
						return 988;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case Bfl:
				switch(octave){
					case LO:
						return 233;
						break;
					case MID:
						return 466;
						break;
					case HI:
						return 933;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case A:
				switch(octave){
					case LO:
						return 220;
						break;
					case MID:
						return 440;
						break;
					case HI:
						return 880;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case Afl:
				switch(octave){
					case LO:
						return 208;
						break;
					case MID:
						return 415;
						break;
					case HI:
						return 831;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case G:
				switch(octave){
					case LO:
						return 196;
						break;
					case MID:
						return 392;
						break;
					case HI:
						return 784;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case Gfl:
				switch(octave){
					case LO:
						return 185;
						break;
					case MID:
						return 370;
						break;
					case HI:
						return 740;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case F:
				switch(octave){
					case LO:
						return 175;
						break;
					case MID:
						return 349;
						break;
					case HI:
						return 699;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case E:
				switch(octave){
					case LO:
						return 165;
						break;
					case MID:
						return 330;
						break;
					case HI:
						return 659;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case Efl:
				switch(octave){
					case LO:
						return 156;
						break;
					case MID:
						return 311;
						break;
					case HI:
						return 622;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case D:
				switch(octave){
					case LO:
						return 147;
						break;
					case MID:
						return 294;
						break;
					case HI:
						return 587;
						break;
					case NOOCT:
						return -2;
				}
			break;
		case Dfl:
				switch(octave){
					case LO:
						return 139;
						break;
					case MID:
						return 277;
						break;
					case HI:
						return 554;
						break;
					case NOOCT:
						return -2;
				}
			break;
			}
}