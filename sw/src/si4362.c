#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "si4362.h"
#include "radio_config_Si4362.h"
#include <stdio.h>
#include <stdint.h>

#define CTS PE0
#define RXS PE1
#define POR PE2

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
	si4362_powerup();
}

void si4362_powerup(void){
		while((SSI1_SR_R&0x00000002)==0){}// wait until room in FIFO
		while((POR&0x00000004)==0){}	//waits for POR to set high (power-on reset complete)
		SSI1_DR_R = RF_POWER_UP; //sends powerup command to chip
		while(CTS&0x00000001){} //wait for Clear to Send	
}

void si4362_start(void){

}
