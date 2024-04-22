#ifndef HC12_H
#define HC12_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define SET 	PB2

#define TRANSMIT_SIZE 	53

/**
 * @brief Delays execution for approximately 10 milliseconds.
 * @param n Number of 10-millisecond delays.
 */
void HC12_Delay10ms(uint32_t n);

/**
 * @brief Enters configuration mode for the HC12 module.
 */
void HC12_EnterConfig(void);

/**
 * @brief Exits configuration mode for the HC12 module.
 */
void HC12_ExitConfig(void);

/**
 * @brief Send new line to the HC12 module.
 */
void HC12_EndCmd(void);

/**
 * @brief Sends data to the HC12 module.
 * @param data Pointer to the data to be sent.
 */
void HC12_Out(char *data);

/**
 * @brief Receives data from the HC12 module.
 * @param data Pointer to where received data will be stored.
 */
void HC12_In(char *data);

/**
 * @brief Puts the HC12 module to sleep.
 */
void HC12_Sleep(void);

/**
 * @brief Puts the HC12 module into standby mode.
 */
void HC12_Standby(void);

/**
 * @brief Initializes the HC12 module.
 */
void HC12_Init(void);

#endif /* HC12_H */
