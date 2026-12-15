#ifndef SI4362_H
#define SI4362_H

#include <stdint.h>
#include <stdbool.h>

// NOTE: radio_config_Si4362.h was generated in Silicon Labs WDS for 434 MHz,
// 120 ksps 2GFSK. Generate it again in WDS before trying to receive 978 MHz UAT.

// Bytes captured per packet: one Long UAT frame (34 data + 14 parity).
// A Basic frame is only 30 bytes; the decoder ignores the rest.
// For UAT, set the sync word in WDS to the low 32 bits of the 36-bit ADS-B
// sync, 0xACDDA4E2, MSB first, with the packet handler's CRC turned off
// (UAT uses Reed-Solomon, which uat.c checks).
#define SI4362_RX_PACKET_BYTES 48

// Radio states for CHANGE_STATE / START_RX next-state bytes.
#define SI4362_STATE_NOCHANGE 0x00
#define SI4362_STATE_SLEEP    0x01
#define SI4362_STATE_SPI_ACTIVE 0x02
#define SI4362_STATE_READY    0x03
#define SI4362_STATE_RX       0x08

//------------si4362_Init------------
// Sets up SSI1 and the radio's pins, resets the Si4362, loads the radio
// configuration and starts receiving.
// Output: true on success, false if the radio stopped answering
bool si4362_Init(void);

//------------si4362_Command------------
// Waits for CTS, sends a command, then reads respLen reply bytes if asked.
// Output: false on a CTS timeout
bool si4362_Command(const uint8_t *cmd, uint8_t cmdLen, uint8_t *resp, uint8_t respLen);

//------------si4362_WaitForCTS------------
// Polls the radio until it is ready for a command.
// Output: false on timeout
bool si4362_WaitForCTS(void);

// Sends the WDS command list from radio_config_Si4362.h.
bool si4362_Configuration_Init(void);

// Puts the Si4362 into standby (SLEEP state).
bool si4362_Standby(void);

// Moves the Si4362 out of standby into READY.
bool si4362_Wake(void);

// Returns the current radio state (SI4362_STATE_*), or 0xFF on timeout.
uint8_t si4362_CheckCurState(void);

// Reads and clears pending interrupts. status (8 bytes, may be NULL) gets
// INT_PEND, INT_STATUS, PH_PEND, PH_STATUS, MODEM_PEND, MODEM_STATUS, CHIP_PEND, CHIP_STATUS.
bool si4362_GetIntStatus(uint8_t *status);

// Clears interrupts, empties the RX FIFO and starts RX.
bool si4362_StartRx(void);
bool si4362_InitializeRx(void);

// True when a valid packet is waiting in the RX FIFO.
bool si4362_PacketReceived(void);

// Reads len bytes from the RX FIFO.
void si4362_ReadRxFifo(uint8_t *buf, uint8_t len);

#endif
