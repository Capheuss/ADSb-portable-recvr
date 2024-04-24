#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "adsb.h"

flight_t ADSB_Flight_Init(char *icao, char *callsign, char *destination, uint32_t gNSSpeed, uint32_t gEWSpeed,
    uint32_t vSpeed, uint32_t longitude, uint32_t latitude, uint32_t altitude){
	
			
			flight_t flight = {
				
				.gNSSpeed = gNSSpeed,
				.gEWSpeed = gEWSpeed,
				.vSpeed = vSpeed,
				.longitude = longitude,
				.latitude = latitude,
				.altitude = altitude,
			};
			
			strcpy(flight.icao, icao);
			strcpy(flight.callsign, callsign);
			strcpy(flight.destination,destination);
			
	return flight;
}
		
void Flight_tcpy(flight_t *dest, flight_t *src){
	
	*dest = ADSB_Flight_Init(src->icao,src->callsign,src->destination,src->gNSSpeed,src->gEWSpeed, 
													src->vSpeed, src->longitude, src->latitude, src->altitude);

}