/**
 * @file    si4362.c
 * @brief   SPI driver for the Silicon Labs Si4362 receiver on SSI1.
 *
 * Wiring (see main.c): PD0 SSI1Clk, PD2 SSI1Rx (radio SDO), PD3 SSI1Tx (radio SDI),
 * PB3 nSEL (GPIO, driven by software), PE0-PE3 radio GPIO0-3 (inputs),
 * PE4 SDN (output), PE5 nIRQ (input).
 *
 * Si446x command protocol (AN625):
 *   - Before each command, the radio must report CTS = 0xFF.
 *   - CTS is read with READ_CMD_BUFF (0x44): pull nSEL low, send 0x44, clock one
 *     more byte. If it is 0xFF, keep nSEL low and clock out the reply bytes.
 *     Otherwise raise nSEL and try again.
 *   - Every SPI byte sent also clocks one byte in, so each transfer reads one back.
 *     This keeps the SSI receive FIFO from filling with stale bytes.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "../inc/UART.h"
#include "si4362.h"
#include "radio_config_Si4362.h"

#define si4362_POR   PE0   // GPIO0: POR output by default after reset
#define si4362_SDN   PE4
#define si4362_nIRQ  PE5
#define si4362_nSEL  PB3

#define SI4362_CMD_READ_CMD_BUFF  0x44
#define SI4362_CMD_READ_RX_FIFO   0x77
#define SI4362_CMD_START_RX       0x32
#define SI4362_CMD_REQ_DEV_STATE  0x33
#define SI4362_CMD_CHANGE_STATE   0x34
#define SI4362_CMD_FIFO_INFO      0x15
#define SI4362_CMD_GET_INT_STATUS 0x20

// Tries before giving up on CTS. One try is about 2-5 us at 8 MHz SPI, so this
// allows several hundred ms, which is far more than POWER_UP needs.
#define SI4362_CTS_TRIES          100000UL
#define SI4362_POR_TRIES          2000000UL

/*------------------------------ SPI layer ------------------------------*/

// Send one byte and return the byte clocked in at the same time.
static uint8_t SPI_Transfer(uint8_t out){
	while((SSI1_SR_R & SSI_SR_TNF) == 0){}
	SSI1_DR_R = out;
	while((SSI1_SR_R & SSI_SR_RNE) == 0){}
	return (uint8_t)SSI1_DR_R;
}

static void SPI_FlushRx(void){
	while(SSI1_SR_R & SSI_SR_RNE){
		(void)SSI1_DR_R;
	}
}

static void CS_LOW(void){
	SPI_FlushRx();
	si4362_nSEL = 0x00;
}

// Raise nSEL only after the last byte has finished shifting out.
static void CS_HIGH(void){
	while(SSI1_SR_R & SSI_SR_BSY){}
	si4362_nSEL = 0x08;
}

/*---------------------------- Command layer ----------------------------*/

// Poll CTS. If the radio is ready, read respLen reply bytes in the same
// transaction (resp may be NULL when respLen is 0).
// Returns false if CTS never went high.
static bool si4362_ReadCmdBuff(uint8_t *resp, uint8_t respLen){
	for(uint32_t tries = 0; tries < SI4362_CTS_TRIES; tries++){
		CS_LOW();
		SPI_Transfer(SI4362_CMD_READ_CMD_BUFF);
		if(SPI_Transfer(0xFF) == 0xFF){
			for(uint8_t i = 0; i < respLen; i++){
				resp[i] = SPI_Transfer(0xFF);
			}
			CS_HIGH();
			return true;
		}
		CS_HIGH();
	}
	return false;
}

bool si4362_WaitForCTS(void){
	return si4362_ReadCmdBuff(NULL, 0);
}

// Wait for CTS, send a command, then, if a reply is wanted, wait for CTS
// again and read it. Returns false on a CTS timeout.
bool si4362_Command(const uint8_t *cmd, uint8_t cmdLen, uint8_t *resp, uint8_t respLen){
	if(!si4362_WaitForCTS()) return false;

	CS_LOW();
	for(uint8_t i = 0; i < cmdLen; i++){
		SPI_Transfer(cmd[i]);
	}
	CS_HIGH();

	if(respLen > 0){
		return si4362_ReadCmdBuff(resp, respLen);
	}
	return true;
}

/*----------------------------- Radio state -----------------------------*/

static bool si4362_ChangeState(uint8_t state){
	uint8_t cmd[] = {SI4362_CMD_CHANGE_STATE, state};
	return si4362_Command(cmd, sizeof(cmd), NULL, 0);
}

bool si4362_Standby(void){
	return si4362_ChangeState(SI4362_STATE_SLEEP);
}

bool si4362_Wake(void){
	return si4362_ChangeState(SI4362_STATE_READY);
}

// Returns the current state (SI4362_STATE_*), or 0xFF on a CTS timeout.
uint8_t si4362_CheckCurState(void){
	uint8_t cmd[] = {SI4362_CMD_REQ_DEV_STATE};
	uint8_t resp[2];	// CURR_STATE, CURRENT_CHANNEL
	if(!si4362_Command(cmd, sizeof(cmd), resp, sizeof(resp))) return 0xFF;
	return resp[0] & 0x0F;
}

// Reads and clears all pending interrupts. status gets the 8 reply bytes
// (INT_PEND, INT_STATUS, PH_PEND, PH_STATUS, MODEM_PEND, MODEM_STATUS,
// CHIP_PEND, CHIP_STATUS); it may be NULL.
bool si4362_GetIntStatus(uint8_t *status){
	uint8_t cmd[] = {SI4362_CMD_GET_INT_STATUS, 0x00, 0x00, 0x00};
	uint8_t resp[8];
	if(!si4362_Command(cmd, sizeof(cmd), resp, sizeof(resp))) return false;
	if(status != NULL){
		for(uint8_t i = 0; i < 8; i++) status[i] = resp[i];
	}
	return true;
}

static bool si4362_ResetRxFifo(void){
	uint8_t cmd[] = {SI4362_CMD_FIFO_INFO, 0x02};	// reset RX FIFO
	uint8_t resp[2];
	return si4362_Command(cmd, sizeof(cmd), resp, sizeof(resp));
}

/*------------------------------- Receive -------------------------------*/

// START_RX: CMD, CHANNEL, CONDITION, RX_LEN[15:8], RX_LEN[7:0],
// NEXT_STATE1 (timeout), NEXT_STATE2 (valid packet), NEXT_STATE3 (invalid packet).
bool si4362_StartRx(void){
	uint8_t cmd[] = {
		SI4362_CMD_START_RX,
		RADIO_CONFIGURATION_DATA_CHANNEL_NUMBER,
		0x00,                                        // start now
		0x00, SI4362_RX_PACKET_BYTES,                 // RX_LEN overrides the WDS field lengths
		0x00,                                        // timeout: no change
		SI4362_STATE_READY,                          // valid packet: READY
		SI4362_STATE_RX                              // invalid packet: stay in RX
	};
	if(!si4362_GetIntStatus(NULL)) return false;     // clear old flags
	if(!si4362_ResetRxFifo()) return false;
	return si4362_Command(cmd, sizeof(cmd), NULL, 0);
}

bool si4362_InitializeRx(void){
	return si4362_StartRx();
}

// True when a valid packet has arrived. Clears the radio's pending interrupts.
bool si4362_PacketReceived(void){
	uint8_t status[8];
	if(si4362_nIRQ & 0x20) return false;            // nIRQ is active low
	if(!si4362_GetIntStatus(status)) return false;
	return (status[2] & 0x10) != 0;                 // PH_PEND.PACKET_RX
}

// Reads len bytes from the RX FIFO. READ_RX_FIFO does not use CTS.
void si4362_ReadRxFifo(uint8_t *buf, uint8_t len){
	CS_LOW();
	SPI_Transfer(SI4362_CMD_READ_RX_FIFO);
	for(uint8_t i = 0; i < len; i++){
		buf[i] = SPI_Transfer(0xFF);
	}
	CS_HIGH();
}

/*---------------------------- Initialization ----------------------------*/

// Pulse SDN, then wait for power-on reset to finish (GPIO0 goes high).
static bool si4362_Reset(void){
	si4362_SDN = 0x10;	// shut down

	volatile uint32_t delay = RADIO_CONFIGURATION_DATA_RADIO_DELAY_CNT_AFTER_RESET;
	while(delay--){}	// well over the 10 us SDN pulse the datasheet asks for

	si4362_SDN = 0x00;	// power up

	for(uint32_t tries = 0; tries < SI4362_POR_TRIES; tries++){
		if(si4362_POR & 0x01) return true;
	}
	return false;
}

// Sends the WDS-generated command list. Each entry is a length byte followed
// by that many command bytes. The list ends with a 0 length.
bool si4362_Configuration_Init(void){
	static const uint8_t configCommands[] = RADIO_CONFIGURATION_DATA_ARRAY;
	uint16_t i = 0;	// the array is longer than 255 bytes

	while(i < sizeof(configCommands) && configCommands[i] != 0){
		uint8_t commandSize = configCommands[i];
		if(!si4362_Command(&configCommands[i + 1], commandSize, NULL, 0)) return false;
		i += commandSize + 1;
	}

	if(!si4362_WaitForCTS()) return false;
	return si4362_GetIntStatus(NULL);	// clear anything raised during setup
}

bool si4362_Init(void){
	Port_D_Init();
	Port_B_Init();
	Port_E_Init();

	SYSCTL_RCGCSSI_R |= 0x02;	// activate SSI1
	while((SYSCTL_PRSSI_R & 0x02) == 0){}

	CS_HIGH();

	SSI1_CR1_R = 0x00000000;	// disable SSI, master mode
	SSI1_CPSR_R = 0x0A;	// 80 MHz / 10 = 8 MHz SSIClk (Si446x max is 10 MHz)
	SSI1_CR0_R = SSI_CR0_DSS_8;	// SCR = 0, SPH = 0, SPO = 0 (SPI mode 0), Freescale, 8-bit
	SSI1_CR1_R |= SSI_CR1_SSE;	// enable SSI
	SPI_FlushRx();

	UART_OutString("Restarting receiver...\r\n");
	if(!si4362_Reset()){
		UART_OutString("Error: no POR from receiver\r\n");
		return false;
	}
	UART_OutString("Configuring radio receiver...\r\n");
	if(!si4362_Configuration_Init()){
		UART_OutString("Error: receiver stopped answering during setup\r\n");
		return false;
	}
	UART_OutString("Starting receive...\r\n");
	if(!si4362_StartRx()){
		UART_OutString("Error: START_RX failed\r\n");
		return false;
	}
	UART_OutString("Ready to receive.\r\n");
	return true;
}
