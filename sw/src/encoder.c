#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>


//MSB transmitted first
#define ADSB_SYNC_CODE 0b111010101100110111011010010011100010 //0xEACDDA4E2

//HEADER
#define ADSB_HEADER 0b00000000
//#define PAYLOAD_TYPE_CODE 0b00000
//#define ADDRESS_QUALIFIER 0b000
//#define ICAO_ADDRESS 0b000000000000000000000000

//Parity
#define ADSB_PARITY 0x000000000000000000000000

//main struct
typedef struct FlightInformation{
	uint32_t num;
	char* destination;
	uint32_t gNSSpeed;
	uint32_t gEWSpeed;
	uint32_t vSpeed;
	uint32_t longitude;
	uint32_t latitude;
	uint32_t altitude;
	uint32_t icao; //must be 24 bits
} flight_t;

//send MSB to LSB
//send sync code, header, icao, state vector, parity
typedef struct ADSB{
	int sync, header, icao, lat, lon, alt_type, alt, nic, ags, r, hvel, zero, vvel, utc, r2, parity;
} adsbtest_t;


//Test struct
const flight_t testFlightData[] = {
	{0, "Austin", 1,2,3,4,5,6,0x000007},
};



/*
	Gives the ADSB_STATE_VECTOR values for the flight at index in testFlightData
*/
//ADSB_STATE_VECTOR = lat, lon, alt_type, alt, nic, ags, r, hvel, 0, vvel, utc, r2; 
void getStateVector(int index, adsbtest_t adsb){
	
	adsb.sync = ADSB_SYNC_CODE;
	adsb.header = ADSB_HEADER;
	adsb.parity = ADSB_PARITY;
	
	adsb.icao = testFlightData[index].icao;
	
	if (testFlightData[index].latitude >= 0){
		adsb.lat = ((testFlightData[index].latitude * 1000000000000 * 512)/10986328125);
	}
	else{
		adsb.lat = ((testFlightData[index].latitude * 1000000000000 * 512)/10986328125);
	}
	
	if (testFlightData[index].longitude >= 0){
		adsb.lon = ((testFlightData[index].longitude * 1000000000000 * 512)/10986328125);
	}
	else{
		adsb.lon = ((testFlightData[index].longitude * 1000000000000 * 512)/10986328125);
	}
	
	adsb.alt_type = 0b1;
	
	adsb.alt = (testFlightData[index].altitude + 1000)/25 + 1;
	
	adsb.nic = 0b0000;
	
	adsb.ags = 0b00;
	
	adsb.hvel = (testFlightData[index].gNSSpeed) * 0b10000000000 + testFlightData[index].gEWSpeed;
	
	//missing first 0 bit (should be 0[vvel])
	adsb.zero = 0b0;
	adsb.vvel = testFlightData[index].vSpeed;
	
	adsb.utc = 0b0;
	
	adsb.r = 0b0;
	
	adsb.r2 = 0b000;
}

