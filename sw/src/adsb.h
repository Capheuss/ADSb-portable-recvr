#ifndef ADSB_H
#define ADSB_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// Units as stored on the receiver:
//   gNSSpeed, gEWSpeed  mph, north/east positive
//   vSpeed              feet per minute, up positive
//   longitude, latitude 1/100 degree, east/north positive
//   altitude            feet
// The 433 MHz test link sends whole degrees; adsb_HC12_parser scales them.
typedef struct {
		char icao[10];
    char callsign[10];
    char destination[10];
    int32_t gNSSpeed;
    int32_t gEWSpeed;
    int32_t vSpeed;
    int32_t longitude;
    int32_t latitude;
    int32_t altitude;
	
} flight_t;

// Which fields of a flight_t an update carries (for Flight_Merge).
#define FLIGHT_HAS_CALLSIGN  0x01
#define FLIGHT_HAS_DEST      0x02
#define FLIGHT_HAS_VELOCITY  0x04
#define FLIGHT_HAS_VSPEED    0x08
#define FLIGHT_HAS_POSITION  0x10
#define FLIGHT_HAS_ALTITUDE  0x20
#define FLIGHT_HAS_ALL       0xFF

flight_t ADSB_Flight_Init( char *icao, char *callsign, char *destination, int32_t gNSSpeed, int32_t gEWSpeed,
    int32_t vSpeed, int32_t longitude, int32_t latitude, int32_t altitude);

void Flight_tcpy(flight_t *dest, flight_t *src);

// Copies only the fields named in `fields` from src into dest. UAT frames
// carry different fields in different messages, so an update must not wipe
// out what an earlier message filled in.
void Flight_Merge(flight_t *dest, const flight_t *src, uint8_t fields);

#endif /* ADSB_H */
