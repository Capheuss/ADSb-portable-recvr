#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "../inc/UART2.h"
#include "../inc/UART.h"
#include "../inc/ST7735.h"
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
	PF2 = (1 << 2);
	HC12_Delay10ms(5);
}

void HC12_ExitConfig(void){

	SET = (1 << 2);
	PF2 = (0 << 2);
	HC12_Delay10ms(10);
}

void HC12_EndCmd(void){

	HC12_OutChar(CR);
	HC12_OutChar(LF);
}

void HC12_CmdCheck(void){

	char temp[TRANSMIT_SIZE];
	int length = 0;
	char character;
  character = UART2_InChar();
	
  while(character != CR){
		if(length < TRANSMIT_SIZE){
      temp[length] = character;
      length++;
    }
    character = UART2_InChar();
  }
  temp[length] = 0;
	UART_OutString(temp);
	UART_OutString("\n\r");
	
	Output_Clear();
	ST7735_SetCursor(0,0);
	ST7735_OutString(temp);
	ST7735_OutString("\n\r");
}

void HC12_OutChar(char c){
	
	UART2_OutChar(c);
	HC12_Delay10ms(10);
}

void HC12_OutString(char *data){
	
	while(*data){
    HC12_OutChar(*data);
		HC12_OutChar(*data);
		HC12_OutChar(*data);
    data++;
  }
}

void HC12_OutUDec(uint32_t n){
	
	  if(n >= 10){
    HC12_OutUDec(n/10);
    n = n%10;
  }
  HC12_OutChar(n+'0'); /* n is between 0 and 9 */
}

void HC12_InString(char *bufPt, uint16_t max){
	
int length = 0;
char character;
  character = HC12_InChar();
  while(character != CR){
		if(length < max){
      *bufPt = character;
      bufPt++;
      length++;
    }
    character = HC12_InChar();
  }
  *bufPt = 0;
}

char HC12_InChar(void){

	char a = UART2_InChar();
	char b = UART2_InChar();
	char c = UART2_InChar();
	
	char d = 0;
	
	for(uint8_t i = 0; i < 8; i++){
	
		char temp = ((a % 2) + (b % 2) + (c % 2) > 1) ? 1 : 0;
		a = a >> 1; b = b >> 1; c = c >> 1;
		d = d | (temp << i);
	}
	
	return d;
}

void HC12_Sleep(void){

	HC12_EnterConfig();
	HC12_OutString("AT+SLEEP\r");
	HC12_CmdCheck();
	HC12_ExitConfig();
}
	
void HC12_Standby(void){

	HC12_EnterConfig();
	HC12_OutString("AT\r");
	HC12_CmdCheck();
	HC12_ExitConfig();
}

void HC12_Init(void){
	
	HC12_EnterConfig();
	
	UART2_OutString("AT+DEFAULT\r");
	HC12_CmdCheck();
	
	HC12_ExitConfig();
}
