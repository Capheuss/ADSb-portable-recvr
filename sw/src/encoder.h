#ifndef ADSB_H
#define ADSB_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define ADSB_SYNC_CODE 0b111010101100110111011010010011100010
#define ADSB_HEADER 0b00000000
#define ADSB_PARITY 0x000000000000000000000000

typedef struct FlightInformation {
    char *callsign;
    char *destination;
    uint32_t gNSSpeed;
    uint32_t gEWSpeed;
    uint32_t vSpeed;
    uint32_t longitude;
    uint32_t latitude;
    uint32_t altitude;
    uint32_t icao;
} flight_t;


//send MSB to LSB
//send sync code, header, icao, state vector, parity
typedef struct ADSB {
    long long sync;
    long long header;
    long long icao;
    int lat, lon, alt_type, alt, nic, ags, r, hvel, zero, vvel, utc, r2, parity;
} adsbtest_t;

extern const flight_t testFlightData[];

void getStateVector(flight_t flight, adsbtest_t adsb);

#endif /* ADSB_H */
