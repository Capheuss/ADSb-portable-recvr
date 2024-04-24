#ifndef ADSB_H
#define ADSB_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
		char icao[10];
    char callsign[10];
    char destination[10];
    uint32_t gNSSpeed;
    uint32_t gEWSpeed;
    uint32_t vSpeed;
    uint32_t longitude;
    uint32_t latitude;
    uint32_t altitude;
	
} flight_t;

flight_t ADSB_Flight_Init( char *icao, char *callsign, char *destination, uint32_t gNSSpeed, uint32_t gEWSpeed,
    uint32_t vSpeed, uint32_t longitude, uint32_t latitude, uint32_t altitude);

void Flight_tcpy(flight_t *dest, flight_t *src);

#endif /* ADSB_H */