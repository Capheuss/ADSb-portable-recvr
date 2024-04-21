#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

//main struct
struct FlightInformation{
	uint32_t num;
	char* destination;
	uint32_t gNSSpeed;
	uint32_t gEWSpeed;
	uint32_t vSpeed;
	uint32_t longitude;
	uint32_t latitude;
	uint32_t altitude;
};
int lat, lon, alt_type, alt, nic, ags, r, hvel, vvel, utc, r2;

//Test struct
const struct FlightInformation testFlightData[] = {
	{0, "Austin", 1,2,3,4,5,6},
	{1, "New York", },
	{2, "Dallas", },
	{3, "Houston", },
	{4, "Los Angeles", },
};

//MSB transmitted first
#define ADSB_SYNC_CODE 0b111010101100110111011010010011100010 //0xEACDDA4E2

//HEADER
#define ADSB_HEADER 0b00000000000000000000000000000000
//#define PAYLOAD_TYPE_CODE 0b00000
//#define ADDRESS_QUALIFIER 0b000
//#define ICAO_ADDRESS 0b000000000000000000000000

/*
	Gives the ADSB_STATE_VECTOR values for the flight at index in testFlightData
*/

//ADSB_STATE_VECTOR = lat, lon, alt_type, alt, nic, ags, r, hvel, 0, vvel, utc, r2; 

void getStateVector(int index){
	
	if (testFlightData[index].latitude >= 0){
		lat = ((testFlightData[index].latitude * 1000000000000 * 512)/10986328125);
	}
	else{
		lat = 0 - ((testFlightData[index].latitude * 1000000000000 * 512)/10986328125);
	}
	
	if (testFlightData[index].longitude >= 0){
		lon = ((testFlightData[index].longitude * 1000000000000 * 512)/10986328125);
	}
	else{
		lon = 0 - ((testFlightData[index].longitude * 1000000000000 * 512)/10986328125);
	}
	
	alt_type = 0b1;
	
	alt = (testFlightData[index].altitude + 1000)/25 + 1;
	
	nic = 0b0000;
	
	ags = 0b00;
	
	hvel = (testFlightData[index].gNSSpeed) * 0b10000000000 + testFlightData[index].gEWSpeed;
	
	//missing first 0 bit (should be 0[vvel])
	vvel = testFlightData[index].vSpeed;
	
	utc = 0b0;
	
	r = 0b0;
	
	r2 = 0b000;
}

//Parity
#define ADSB_PARITY 0x000000000000000000000000