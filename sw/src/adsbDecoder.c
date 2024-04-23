#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "adsb.h"
#include "adsbDecoder.h"

/**
 * @file curFlight_parser.c
 * @author your name (your_email@doman.com), Jared McArthur
 * @brief Serial input parser for the PID controller
 * @version 0.1
 * @date 2022-11-17
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#include <stdbool.h>
#include <stdint.h>

#include "./inc/CortexM.h"
#include "./inc/UART2.h"
#include "./inc/Unified_Port_Init.h"
#include "HC12.h"

#define MAX_CMD_SIZE 50     // max size for a parser command

// uart buffer to store characters
static char uart_buffer[MAX_CMD_SIZE + 2] = {0};
static uint32_t uart_buffer_index = 0;
static char cmd_buffer[MAX_CMD_SIZE + 2] = {0};
static char param_buffer[MAX_CMD_SIZE + 2] = {0};
static char icao_buffer[MAX_CMD_SIZE + 2] = {0};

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
    while (1) {
				flight_t *curFlight = NULL;
        do {
            // get a character from the input
            character = HC12_InChar();
            // delete an input character
            if ((character == DEL || character == BS) && uart_buffer_index) {
                --uart_buffer_index;
                //UART2_OutChar(DEL);
            }
            // add a character to buffer
            else if (uart_buffer_index < MAX_CMD_SIZE) {
                uart_buffer[uart_buffer_index++] = character;
                //UART2_OutChar(character);
            }
        } while (character != CR);
        // null terminate the command
        uart_buffer[--uart_buffer_index] = '\0';
        uart_buffer_index = 0;

        // parse the command
        uint32_t i = 0;
        uint32_t cmd_index = 0;
        uint32_t param_index = 0;
				uint32_t icao_index = 0;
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
        
				// overlook whitespace between cmd and param
        while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
            ++i;
        }
				
				// fill cmd
        while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
            cmd_buffer[cmd_index++] = uart_buffer[i++];
        }
        // null terminate cmd
        cmd_buffer[cmd_index] = '\0';
        
				// overlook whitespace between cmd and param
        while ((uart_buffer[i] == 0x09 || uart_buffer[i] == 0x0A || uart_buffer[i] == 0x0C || uart_buffer[i] == 0x0D || uart_buffer[i] == 0x20) && uart_buffer[i] != '\0') {
            ++i;
        }
				
        // fill param
        while (uart_buffer[i] != 0x09 && uart_buffer[i] != 0x0A && uart_buffer[i] != 0x0C && uart_buffer[i] != 0x0D && uart_buffer[i] != 0x20 && uart_buffer[i] != '\0') {
            param_buffer[param_index++] = uart_buffer[i++];
        }
        // null terminate param
        param_buffer[param_index] = '\0';

        // turn param into an integer
        uint32_t param = str_to_uint(param_buffer);

        // execute cmd accordingly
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
					flightsSize = (flightsSize + 1) % 10;
				}

        // set callsign
        if (str_equals(cmd_buffer, "callsign")) {
            curFlight->callsign = param_buffer;
        }
        // set destination
        else if (str_equals(cmd_buffer, "dest")) {
            curFlight->destination = param_buffer;
        }
        // set north-south speed
        else if (str_equals(cmd_buffer, "nss")) {
            curFlight->gNSSpeed = param;
        }
        // set east-west speed
        else if (str_equals(cmd_buffer, "ews")) {
            curFlight->gEWSpeed = param;
        }
        // set vertical speed
        else if (str_equals(cmd_buffer, "vspeed")) {
            curFlight->vSpeed = param;
        }
        // set longitude
        else if (str_equals(cmd_buffer, "long")) {
            curFlight->longitude = param;
        }
				//set latitude
				  else if (str_equals(cmd_buffer, "lat")) {
            curFlight->latitude = param;
        }
					else if (str_equals(cmd_buffer, "alt")) {
            curFlight->altitude = param;
        }
					
        // invalid parameter
        else {
            UART2_OutString("Invalid command...\n\r");
        }
    }
}
