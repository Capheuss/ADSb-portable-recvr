#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "./inc/Timer2A.h"
#include "./inc/Timer3A.h"


static uint32_t clockFrequency = 80000000;

static const unsigned short Wave[32] = {  
  2048,2438,2813,3159,3462,3711,3896,4010,4048,4010,3896,
  3711,3462,3159,2813,2438,2048,1658,1283,937,634,385,
  200,86,48,86,200,385,634,937,1283,1658
};  



struct song{
	int tempo;
	int* freqs;
	int length;
	enum notes *songNotes;
	enum noteType *songNoteTypes;
	enum octaves *songOctaves;
	bool *rests;

};

//struct song f1;

void Music_Init();
	
void Play();

void generateFrequency();

int getFrequency(enum notes note, enum octaves octave);

