#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "si4362.h"
#include "radio_config_Si4362.h"
#include <stdio.h>
#include <stdint.h>

#define si4362_CTS	 PE0
#define si4362_POR	 PE1
#define si4362_RXS	 PE2
#define si4362_SDN 	 PE4
#define si4362_nIRQ  PE5

void si4362_SendData(uint8_t data){

			while((SSI1_SR_R&0x00000002)==0){}// wait until room in FIFO
			SSI1_DR_R = data;
}

uint8_t si4362_ReceiveData(void){
	
	while ((SSI1_SR_R & SSI_SR_RNE) == 0){}		
	return (uint8_t)(SSI1_DR_R & 0xFF);	
}

void si4362_SendCMD(uint8_t *data, uint8_t len){
	
	for (uint8_t i = 0; i < len; i++){
		si4362_SendData(data[i]);		
	}
}

void si4362_WaitForCTS(void){
	
	uint8_t pingCTS[] = {0x44};
	
	while (si4362_ReceiveData() != 0xFF){
		si4362_SendCMD(pingCTS, 1);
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

void si4236_Standby(void){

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

	uint8_t cmd[] = {0x50};
	si4362_SendCMD(cmd,1);
	si4362_WaitForCTS();

}

void si4362_Reset(void){
	
		si4362_SDN |= 0x10;

		volatile uint32_t delay = RADIO_CONFIGURATION_DATA_RADIO_DELAY_CNT_AFTER_RESET_DEFAULT;
		while(delay--);
	
		si4362_SDN &= ~0x10;
	
		while((si4362_POR&0x02) == 0){}   //wait for receiver to finish internal config

}

void si4362_Configuration_Init(void){
		
		uint8_t configCommands[][8] = RADIO_CONFIGURATION_DATA_ARRAY;
		uint8_t configArraySize = sizeof(configCommands)/sizeof(configCommands[0]);
			
		for (uint8_t i = 0; configCommands[i] != 0; i++){
			uint8_t commandSize = sizeof(configCommands[i])/sizeof(configCommands[i][0]);
			for (uint8_t j = 0; j < commandSize; j++){;
				uint8_t cmd[] = {configCommands[i][j]};
				si4362_SendCMD(cmd, commandSize);
				si4362_WaitForCTS();
			}
		}			
}

void si4362_init(void){
	//initialize SSI1
	SYSCTL_RCGCSSI_R |= 0x02;       // activate SSI1
  SYSCTL_RCGCGPIO_R |= 0x08;      // activate port D
	while((SYSCTL_PRGPIO_R&0x08) == 0){} // ready?
  SSI1_CR1_R = 0x00000000;        // disable SSI, master mode
  GPIO_PORTD_AFSEL_R |= 0x0B;     // enable alt funct on PD3,1,0
  GPIO_PORTD_DEN_R |= 0x0B;       // enable digital I/O on PD3,1,0
  GPIO_PORTD_PCTL_R = (GPIO_PORTD_PCTL_R
                     & 0xFFFF0F00)
                     + 0x00002022;
  GPIO_PORTD_AMSEL_R &= ~0x0B;    // disable analog functionality on PD3,1,0
  SSI1_CPSR_R = 0x08;             // 80MHz/8 = 10 MHz SSIClk (should work up to 20 MHz)
  SSI1_CR0_R &= ~(0x0000FFF0);    // SCR = 0, SPH = 0, SPO = 1 Freescale
  SSI1_CR0_R += 0x40;             // SPO = 1
  SSI1_CR0_R |= SSI_CR0_DSS_8;    // DSS = 8-bit data
  SSI1_CR1_R |= 0x00000002;       // enable SSI
	
	//Initialize SI4362
		
		si4362_Reset();
		si4362_Configuration_Init();
		si4362_InitializeRx();
}
