#ifndef ADSBDECODER_H
#define ADSBDECODER_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "adsb.h"

/**
 * @brief Checks if two strings are equal.
 * @param a Pointer to the first string.
 * @param b Pointer to the second string.
 * @return true if the strings are equal, false otherwise.
 */
bool str_equals(char* a, char* b);

/**
 * @brief Converts a string to an unsigned integer.
 * @param str Pointer to the string to be converted.
 * @return The converted unsigned integer value.
 */
uint32_t str_to_uint(char* str);

/**
 * @brief Parses input from UART and updates flight information accordingly.
 * @param flights Array of flight structures.
 */
flight_t adsb_HC12_parser(void);

flight_t adsb_si4362_parser(void);

#endif /* ADSBDECODER_H */
