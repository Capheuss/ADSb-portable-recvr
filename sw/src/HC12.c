#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "../inc/UART2.h"
#include "HC12.h"
#include <stdio.h>
#include <stdint.h>

void HC12_Delay10ms(uint32_t n) {
    uint32_t volatile time;
    while (n){
        time = 727240 * 2 / 91;  // 10msec
        while (time){
            --time;
        }
        --n;
    }
}

void HC12_EnterConfig(void){

	SET = (0 << 2);
}

void HC12_ExitConfig(void){

	SET = (1 << 2);
}

void HC12_EndCmd(void){

	UART2_Out_CRLF();
}

void HC12_Out(char *data){
	
	UART2_OutString(data);
	HC12_Delay10ms(50);
}

void HC12_In(char *data){
	
	UART2_InString(data, TRANSMIT_SIZE);
}

void HC12_Sleep(void){

	HC12_Out("AT+SLEEP");
}
	
void HC12_Standby(void){

	HC12_Out("AT");
}

void HC12_Init(void){
	
	UART2_Init();
	Port_B_Init();
	
	HC12_EnterConfig();
	HC12_Out("AT+DEFAULT");
	HC12_ExitConfig();
}
