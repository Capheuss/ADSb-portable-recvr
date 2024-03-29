
#include <stdint.h>

//------------SI4362_init------------
// Initializes the SI4362 Receiver Chip and SSI1
// Input: none
// Output: none
void si4362_Init(void);


#define RF_CHANGE_STATE_STANDBY 0x34, 0x01
#define RF_CHANGE_STATE_READY 0x34, 0x03
#define RF_CHANGE_STATE_RXACTIVE 0x34, 0x08
//------------SI4362_init------------
// Places SI4362 into standby mode
// Input: none
// Output: none
void si4362_Standby(void);

void si4362_StartRx(void);

void si4362_CheckCurState(void);

uint8_t si4362_ReceiveData(void);

//------------SI4362_wake------------
// Shifts SI4362 out of standby mode 
// Input: none
// Output: none
void si4362_Wake(void);

void si4362_Configuration_Init(void);

void si4362_WaitForCTS(void);

#define RF_RX_INIT 0x32, RADIO_CONFIGURATION_DATA_CHANNEL_NUMBER_DEFAULT, 0x08, RADIO_CONFIGURATION_DATA_RADIO_PACKET_LENGTH_DEFAULT
#define RF_RX_ACTIVATE 0x32, RADIO_CONFIGURATION_DATA_CHANNEL_NUMBER_DEFAULT, 0x00, RADIO_CONFIGURATION_DATA_RADIO_PACKET_LENGTH_DEFAULT
void si4362_InitializeRx(void);