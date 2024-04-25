#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "../inc/Timer5A.h"
#include "Buttons.h"
#include <stdio.h>
#include <stdint.h>

void (*Button1Task) (void);
void (*Button2Task) (void);
void (*Button3Task) (void);
void (*Button4Task) (void);

void Buttons(void){
	
	if(!(PC4&0x10)){
		Button1Task();
	}
	
	if(!(PC5&0x20)){
		Button2Task();
	}
	
	if(!(PC6&0x40)){
		Button3Task();
	}
	
	if(!(PC7&0x80)){
		Button4Task();
	}
	
}

void Buttons_Init(void(*task1)(void), void(*task2)(void), void(*task3)(void), void (*task4)(void)){

	Button1Task = task1;
	Button2Task = task2;
	Button3Task = task3;
	Button4Task = task4;
	
	Timer5A_Init(&Buttons, BUSCLOCKFREQ/BUTTONSAMPLEFREQ, 4);
} 