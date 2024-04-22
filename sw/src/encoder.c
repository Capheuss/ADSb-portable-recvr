#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "adsb.h"
#include "encoder.h"

/*
	Gives the ADSB_STATE_VECTOR values for the flight at index in testFlightData
*/
//ADSB_STATE_VECTOR = lat, lon, alt_type, alt, nic, ags, r, hvel, 0, vvel, utc, r2; 
void getStateVector(flight_t flight, adsbtest_t adsb){
	
	adsb.sync = ADSB_SYNC_CODE;
	adsb.header = ADSB_HEADER;
	adsb.parity = ADSB_PARITY;
	
	adsb.icao = flight.icao;
	
	if (flight.latitude >= 0){
		adsb.lat = ((flight.latitude * 1000000000000 * 512)/10986328125);
	}
	else{
		adsb.lat = ((flight.latitude * 1000000000000 * 512)/10986328125);
	}
	
	if (flight.longitude >= 0){
		adsb.lon = ((flight.longitude * 1000000000000 * 512)/10986328125);
	}
	else{
		adsb.lon = ((flight.longitude * 1000000000000 * 512)/10986328125);
	}
	
	adsb.alt_type = 0b1;
	
	adsb.alt = (flight.altitude + 1000)/25 + 1;
	
	adsb.nic = 0b0000;
	
	adsb.ags = 0b00;
	
	adsb.hvel = (flight.gNSSpeed) * 0b10000000000 + flight.gEWSpeed;
	
	//missing first 0 bit (should be 0[vvel])
	adsb.zero = 0b0;
	adsb.vvel = flight.vSpeed;
	
	adsb.utc = 0b0;
	
	adsb.r = 0b0;
	
	adsb.r2 = 0b000;
}

