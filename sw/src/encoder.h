
#pragma once

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "adsb.h"

#define ADSB_SYNC_CODE 0xEACDDA4E2
#define ADSB_HEADER 0x00
#define ADSB_PARITY 0x000000000000000000000000


//send MSB to LSB
//send sync code, header, icao, state vector, parity
typedef struct {
    long long sync;
    long long header;
    char *icao;
    int lat, lon, alt_type, alt, nic, ags, r, hvel, zero, vvel, utc, r2, parity;
} adsbtest_t;

void getStateVector(flight_t flight, adsbtest_t adsb);

