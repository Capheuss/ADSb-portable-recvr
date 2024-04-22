#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "adsb.h"

flight_t ADSB_Flight_Init(char *callsign, char *destination, uint32_t gNSSpeed, uint32_t gEWSpeed,
    uint32_t vSpeed, uint32_t longitude, uint32_t latitude, uint32_t altitude, char *icao){
	
			
			flight_t flight = {
			
				.callsign = callsign,
				.destination = destination,
				.gNSSpeed = gNSSpeed,
				.gEWSpeed = gEWSpeed,
				.vSpeed = vSpeed,
				.longitude = longitude,
				.latitude = latitude,
				.altitude = altitude,
				.icao = icao,
			};
			
	return flight;
}