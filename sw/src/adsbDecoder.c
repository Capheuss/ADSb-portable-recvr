#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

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
#include "si4362.h"
#include "uat.h"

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
    if (a == NULL || b == NULL) {
        return a == b;
    }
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

flight_t adsb_HC12_parser(void) {
	
			PF3 = 0 << 3;

			// spin and wait for UART inputs
			char character;
			flight_t curFlight = {0,0,0,0,0,0,0,0};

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
			
			// The test link sends whole degrees; flight_t stores 1/100 degree.
			curFlight = ADSB_Flight_Init(icao_buffer, callsign_buffer, dest_buffer, atoi(gnss_buffer), atoi(gews_buffer),
																	 atoi(vspeed_buffer), atoi(long_buffer) * 100, atoi(lat_buffer) * 100, atoi(alt_buffer));

			PF3 = 1 << 3;
			
			return curFlight;
	}

// Rounds a value in 1/10000 degree to 1/100 degree.
static int32_t TenThousandthsToHundredths(int32_t v){
	return (v >= 0) ? (v + 50) / 100 : -((-v + 50) / 100);
}

// Knots to mph, rounded (1 kt = 1.15078 mph).
static int32_t KnotsToMph(int32_t kt){
	return (kt >= 0) ? (kt * 1151 + 500) / 1000 : -((-kt * 1151 + 500) / 1000);
}

// Writes a 24-bit address as 6 upper-case hex digits.
static void AddressToHex(uint32_t address, char *out){
	static const char hex[] = "0123456789ABCDEF";
	for(int8_t i = 5; i >= 0; i--){
		out[i] = hex[address & 0x0F];
		address >>= 4;
	}
	out[6] = '\0';
}

// Copies a decoded UAT message into a flight_t and reports which fields it set.
static void UatToFlight(const uat_adsb_t *msg, flight_t *flight, uint8_t *fields){
	*fields = 0;
	*flight = (flight_t){0};

	AddressToHex(msg->address, flight->icao);
	strcpy(flight->destination, "N/A");	// UAT ADS-B does not carry a destination

	if(msg->hasCallsign){
		if(msg->callsignIsSquawk){
			strcpy(flight->callsign, "SQ");
			strncat(flight->callsign, msg->callsign, sizeof(flight->callsign) - 3);
		} else {
			strncpy(flight->callsign, msg->callsign, sizeof(flight->callsign) - 1);
		}
		*fields |= FLIGHT_HAS_CALLSIGN;
	}
	if(msg->nsVelocityValid && msg->ewVelocityValid){
		flight->gNSSpeed = KnotsToMph(msg->nsVelocity);
		flight->gEWSpeed = KnotsToMph(msg->ewVelocity);
		*fields |= FLIGHT_HAS_VELOCITY;
	}
	if(msg->verticalRateValid){
		flight->vSpeed = msg->verticalRate;
		*fields |= FLIGHT_HAS_VSPEED;
	}
	if(msg->positionValid){
		flight->latitude  = TenThousandthsToHundredths(msg->latitude);
		flight->longitude = TenThousandthsToHundredths(msg->longitude);
		*fields |= FLIGHT_HAS_POSITION;
	}
	if(msg->altitudeValid){
		flight->altitude = msg->altitude;
		*fields |= FLIGHT_HAS_ALTITUDE;
	}
}

bool adsb_si4362_parser(flight_t *flight, uint8_t *fields){
	uint8_t frame[UAT_LONG_FRAME_BYTES];
	uat_adsb_t msg;

	if(!si4362_PacketReceived()) return false;

	PF3 = 0 << 3;
	si4362_ReadRxFifo(frame, sizeof(frame));
	si4362_StartRx();	// radio drops to READY after a packet; listen again

	if(uat_CorrectFrame(frame, NULL) == UAT_FRAME_INVALID){
		PF3 = 1 << 3;
		return false;
	}

	uat_Decode(frame, &msg);
	UatToFlight(&msg, flight, fields);

	PF3 = 1 << 3;
	return true;
}
