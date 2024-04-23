#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "adsb.h"
#include "adsbDecoder.h"

/**
 * @file curFlight_parser.c
 * @author Christopher Rodolph, Jared McArthur
 * @brief Serial input parser for the ADSB Data transmitted over 433MHz by the HC12 module
 * @version 0.1
 * @date 2022-11-17
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#include "./inc/CortexM.h"
#include "./inc/UART2.h"
#include "./inc/Unified_Port_Init.h"
#include "HC12.h"

#define MAX_CMD_SIZE 200     // max size for a parser command

// uart buffer to store characters
static char uart_buffer[MAX_CMD_SIZE + 2] = {0};
static uint32_t uart_buffer_index = 0;
static char icao_buffer[MAX_CMD_SIZE + 2] = {0};
static char callsign_buffer[MAX_CMD_SIZE + 2] = {0};
static char dest_buffer[MAX_CMD_SIZE + 2] = {0};
static char gnss_buffer[MAX_CMD_SIZE + 2] = {0};
static char gews_buffer[MAX_CMD_SIZE + 2] = {0};
static char vspeed_buffer[MAX_CMD_SIZE + 2] = {0};
static char long_buffer[MAX_CMD_SIZE + 2] = {0};
static char lat_buffer[MAX_CMD_SIZE + 2] = {0};
static char alt_buffer[MAX_CMD_SIZE + 2] = {0};

bool str_equals(char* a, char* b) {
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) {
            return false;
        }
        ++a;
        ++b;
    }
    if (*a != *b) {
        return false;
    }
    return true;
}

uint32_t str_to_uint(char* str) {
    uint32_t n = 0;
    uint32_t count = 0;
    while(*str != 0) {
        ++count;
        ++str;
    }
    --str;
    for(uint32_t i = 0, j = 1; i < count; ++i, --str) {
        if (*str >= '0' && *str <= '9') {
            n += (*str - '0') * j;
            j *= 10;
        }
    }
    return n;
}

uint8_t flightsSize = 0;

void adsb_HC12_parser(flight_t flights[]) {

			// spin and wait for UART inputs
			char character;
			flight_t *curFlight = NULL;

			do {
				// get a character from the input
				character = HC12_InChar();
				if (uart_buffer_index < MAX_CMD_SIZE) {
							uart_buffer[uart_buffer_index++] = character;
					}
			} while (character != CR);
			// null terminate the command
			uart_buffer[--uart_buffer_index] = '\0';
			uart_buffer_index = 0;

			// parse the command
			uint32_t i = 0;
			uint32_t icao_index = 0;
			uint32_t callsign_index = 0;
			uint32_t dest_index = 0;
			uint32_t gnss_index = 0;
			uint32_t gews_index = 0;
			uint32_t vspeed_index = 0;
			uint32_t long_index = 0;
			uint32_t lat_index = 0;
			uint32_t alt_index = 0;
			
			// overlook leading whitespace
			// 0x09, 0x0A, 0x0C, 0x0D, 0x20
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill icao
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					icao_buffer[icao_index++] = uart_buffer[i++];
			}
			icao_buffer[icao_index] = '\0';
			
			// overlook whitespace between icao and callsign
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill callsign
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					callsign_buffer[callsign_index++] = uart_buffer[i++];
			}
			// null terminate callsign
			callsign_buffer[callsign_index] = '\0';
			
			// overlook whitespace between callsign and destination
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill destination
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					dest_buffer[dest_index++] = uart_buffer[i++];
			}
			// null terminate destination
			dest_buffer[dest_index] = '\0';
			
			// overlook whitespace between destination and gNSS
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill gNSS
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					gnss_buffer[gnss_index++] = uart_buffer[i++];
			}
			// null terminate callsign
			gnss_buffer[gnss_index] = '\0';
			
			
			// overlook whitespace between gNSS and gEWS
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill gEWS
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					gews_buffer[gews_index++] = uart_buffer[i++];
			}
			// null terminate callsign
			gews_buffer[gews_index] = '\0';
			
			
			// overlook whitespace between gEWS and vertical speed
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill vSpeed
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					vspeed_buffer[vspeed_index++] = uart_buffer[i++];
			}
			// null terminate vspeed
			vspeed_buffer[vspeed_index] = '\0';
			
			
			// overlook whitespace between vertical speed and longitude
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill longitude
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					long_buffer[long_index++] = uart_buffer[i++];
			}
			// null terminate longitude
			long_buffer[long_index] = '\0';
			
			
			// overlook whitespace between longitude and latitude
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill lat
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					lat_buffer[lat_index++] = uart_buffer[i++];
			}
			// null terminate latitude
			lat_buffer[lat_index] = '\0';
			
			
			// overlook whitespace between latitude and altitude
			while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
					++i;
			}
			
			// fill altitude
			while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
					alt_buffer[alt_index++] = uart_buffer[i++];
			}
			// null terminate altitude
			alt_buffer[alt_index] = '\0';

			// update flight params accordingly
			//find icao
			for (uint8_t i = 0; i < 10; i++){
			
				if(str_equals(flights[i].icao, icao_buffer)){
					PF2 ^= 1 << 2;
					curFlight = &flights[i];
					break;
				}
			}
			
			if (curFlight == NULL){
				
				PF1 ^= 1 << 1;
			
				curFlight = &flights[flightsSize];
				strcpy(curFlight->icao, icao_buffer);
				flightsSize = (flightsSize + 1) % 10;
			}
			
			strcpy(curFlight->callsign, callsign_buffer);
			strcpy(curFlight->destination, dest_buffer);
			curFlight->gNSSpeed = str_to_uint(gnss_buffer);
			curFlight->gEWSpeed = str_to_uint(gews_buffer);
			curFlight->vSpeed = str_to_uint(vspeed_buffer);
			curFlight->longitude = str_to_uint(long_buffer);
			curFlight->latitude = str_to_uint(lat_buffer);
			curFlight->altitude = str_to_uint(alt_buffer);
	}
