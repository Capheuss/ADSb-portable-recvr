#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "si4362.h"
#include "radio_config_Si4362.h"
#include "../inc/UART.h"
#include <stdio.h>
#include <stdint.h>

#define si4362_CTS	 PE1
#define si4362_POR	 PE0
#define si4362_RXS	 PE2
#define si4362_SDN 	 PE4
#define si4362_nIRQ  PE5
#define si4362_nSEL	 PB3

void CS_LOW(void){

	si4362_nSEL = 0x00;
}

void CS_HIGH(void){
		
	si4362_nSEL = 0x08;
}

void si4362_SendData(uint8_t data){

	while((SSI1_SR_R&SSI_SR_TNF)==0){}// wait until room in FIFO
	SSI1_DR_R = data;
}

uint8_t si4362_ReceiveData(void){
	uint8_t data, dump;
	
	while ((SSI1_SR_R&SSI_SR_RNE) == 0){}
	dump = SSI1_DR_R;

	si4362_SendData(0);
	
	while ((SSI1_SR_R&SSI_SR_RNE) == 0){}
	data = SSI1_DR_R;
		
	return data;
}

void si4362_SendCMD(uint8_t *data, uint8_t len){
	
	CS_LOW();
	for (uint8_t i = 0; i < len; i++){
		si4362_SendData(data[i]);
	}
	CS_HIGH();
}

void si4362_WaitForCTS(void){
	
	uint8_t pingCTS = 0x44;
	uint8_t waiting = 1;
	
	while(waiting){
		
	CS_LOW();
		
	si4362_SendData(pingCTS);
	if(si4362_ReceiveData() == 0xFF) waiting = 0;
		
	CS_HIGH();	
	}
}

void si4362_InitializeRx(void){
	
	uint8_t cmd[] = {RF_RX_INIT};
	
	si4362_SendCMD(cmd,sizeof(cmd)/sizeof(cmd[0]));
	si4362_WaitForCTS();
}

void si4362_StartRx(void){
	
	uint8_t cmd[] = {RF_RX_ACTIVATE};

	si4362_SendCMD(cmd,2);
	si4362_WaitForCTS();
}

void si4362_Standby(void){

	uint8_t cmd[] = {RF_CHANGE_STATE_STANDBY};

	si4362_SendCMD(cmd,2);
	si4362_WaitForCTS();
}

void si4362_Wake(void){

	uint8_t cmd[] = {RF_CHANGE_STATE_READY};
	
	si4362_SendCMD(cmd,2);
	si4362_WaitForCTS();
}

void si4362_CheckCurState(void){

	uint8_t cmd[] = {0x33};

	si4362_SendCMD(cmd,1);
	si4362_WaitForCTS();
}

void si4362_Reset(void){
	
	si4362_SDN |= 0x10;

	volatile uint32_t delay = RADIO_CONFIGURATION_DATA_RADIO_DELAY_CNT_AFTER_RESET_DEFAULT;
	while(delay--);

	si4362_SDN &= ~0x10;

	while((si4362_POR&0x01) == 0){}   //wait for receiver to finish internal config

}
		
void si4362_Configuration_Init(void){

	uint8_t configCommands[] = RADIO_CONFIGURATION_DATA_ARRAY;
	uint8_t commandSize;

	for (uint8_t i = 0; configCommands[i] != 0; i = i + commandSize + 1){
			
		commandSize = configCommands[i];
		si4362_SendCMD(&configCommands[i+1], commandSize);
	}
	
	si4362_WaitForCTS();
}	

void si4362_Init(void){
	//initialize SSI3
	Port_D_Init();
	Port_B_Init();
	Port_E_Init();
	
	SYSCTL_RCGCSSI_R |= 0x02;       // activate SSI1
	volatile uint8_t delay;
	delay = SYSCTL_RCGCSSI_R;
	
	CS_HIGH();
	
	SSI1_CR1_R = 0x00000000;        // disable SSI, master mode
	SSI1_CPSR_R = 0x0A;             // 80MHz/8 = 10 MHz SSIClk (should work up to 20 MHz)
  SSI1_CR0_R &= ~(0x0000FFF0);    // SCR = 0, SPH = 0, SPO = 0 Freescale
  SSI1_CR0_R |= SSI_CR0_DSS_8;    // DSS = 8-bit data
  SSI1_CR1_R |= SSI_CR1_SSE;       // enable SSI
	
	//Initialize SI4362		
	UART_OutString("Restarting receiver...\r\n");
	si4362_Reset();
	UART_OutString("POR signal received\r\n");
	UART_OutString("Configuring radio receiver...\r\n");
	si4362_Configuration_Init();
	UART_OutString("Done!\r\n");
	UART_OutString("Initilizing receive status...\r\n");
	si4362_InitializeRx();
	UART_OutString("Done!\r\n");
	UART_OutString("Ready to receive.\r\n");
}
