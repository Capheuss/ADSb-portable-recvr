#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "adsb.h"

// Copies a string into a flight_t text field. NULL gives an empty field, and
// anything longer than the field is cut off instead of overrunning it.
static void CopyField(char *dest, const char *src){
	if(src == NULL){
		dest[0] = '\0';
		return;
	}
	strncpy(dest, src, FLIGHT_TEXT_LEN - 1);
	dest[FLIGHT_TEXT_LEN - 1] = '\0';
}

flight_t Flight_Empty(void){
	flight_t flight = {0};
	return flight;
}

bool Flight_IsEmpty(const flight_t *flight){
	return flight->icao[0] == '\0';
}

flight_t ADSB_Flight_Init(char *icao, char *callsign, char *destination, int32_t gNSSpeed, int32_t gEWSpeed,
    int32_t vSpeed, int32_t longitude, int32_t latitude, int32_t altitude){
	
			
			flight_t flight = {
				
				.gNSSpeed = gNSSpeed,
				.gEWSpeed = gEWSpeed,
				.vSpeed = vSpeed,
				.longitude = longitude,
				.latitude = latitude,
				.altitude = altitude,
			};
			
			CopyField(flight.icao, icao);
			CopyField(flight.callsign, callsign);
			CopyField(flight.destination, destination);
			
	return flight;
}
		
void Flight_tcpy(flight_t *dest, flight_t *src){
	
	*dest = ADSB_Flight_Init(src->icao,src->callsign,src->destination,src->gNSSpeed,src->gEWSpeed, 
													src->vSpeed, src->longitude, src->latitude, src->altitude);

}

void Flight_Merge(flight_t *dest, const flight_t *src, uint8_t fields){

	CopyField(dest->icao, src->icao);
	if(fields & FLIGHT_HAS_CALLSIGN) CopyField(dest->callsign, src->callsign);
	if(fields & FLIGHT_HAS_DEST)     CopyField(dest->destination, src->destination);
	if(fields & FLIGHT_HAS_VELOCITY){
		dest->gNSSpeed = src->gNSSpeed;
		dest->gEWSpeed = src->gEWSpeed;
	}
	if(fields & FLIGHT_HAS_VSPEED)   dest->vSpeed = src->vSpeed;
	if(fields & FLIGHT_HAS_POSITION){
		dest->longitude = src->longitude;
		dest->latitude = src->latitude;
	}
	if(fields & FLIGHT_HAS_ALTITUDE) dest->altitude = src->altitude;
}
