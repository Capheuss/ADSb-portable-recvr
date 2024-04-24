#ifndef HC12_H
#define HC12_H

#define SET 	(*((volatile uint32_t *)0x40005010))

#define TRANSMIT_SIZE 	53

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

/**
 * @brief Delays execution for a given number of 10 milliseconds.
 * 
 * @param n The number of 10 millisecond delays.
 */
void HC12_Delay10ms(uint32_t n);

/**
 * @brief Enters configuration mode for the HC-12 module.
 */
void HC12_EnterConfig(void);

/**
 * @brief Exits configuration mode for the HC-12 module.
 */
void HC12_ExitConfig(void);

/**
 * @brief Sends an end-of-command sequence (CR LF) over UART.
 */
void HC12_EndCmd(void);

/**
 * @brief Checks for incoming UART data and stores it in a buffer.
 * @return false if error occurs
 */
bool HC12_CmdCheck(void);

/**
 * @brief Sends a single character over UART.
 * 
 * @param c The character to send.
 */
void HC12_OutChar(char c);

/**
 * @brief Sends a null-terminated string over UART.
 * 
 * @param data The string to send.
 */
void HC12_OutString(char *data);

/**
 * @brief Sends an unsigned decimal integer over UART.
 * 
 * @param n The unsigned decimal integer to send.
 */
void HC12_OutUDec(uint32_t n);

/**
 * @brief Receives a string of characters over UART.
 * 
 * @param bufPt Pointer to the buffer where received characters will be stored.
 * @param max Maximum number of characters to receive.
 */
void HC12_InString(char *bufPt, uint16_t max);

//Sorry - Burak
char ECC_321(char a, char b, char c);

/**
 * @brief Receives a single character over UART.
 * 
 * @return The received character.
 */
char HC12_InChar(void);

/**
 * @brief Enters sleep mode for the HC-12 module.
 */
void HC12_Sleep(void);

/**
 * @brief Puts the HC-12 module into standby mode.
 */
void HC12_Standby(void);

/**
 * @brief Initializes the HC-12 module with default settings.
 */
void HC12_Init(void);

#endif /* HC12_H */
