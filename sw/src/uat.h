/**
 * @file    uat.h
 * @brief   Decoder for 978 MHz UAT ADS-B downlink frames (RTCA DO-282B).
 *
 * On air, an ADS-B frame is a 36-bit sync word followed by either:
 *   - a Basic frame:  18 data bytes + 12 Reed-Solomon parity bytes = 30 bytes
 *   - a Long frame:   34 data bytes + 14 Reed-Solomon parity bytes = 48 bytes
 * Bits are sent MSB first. The payload type code in the first 5 bits says which
 * one it is (0 = Basic, anything else = Long).
 *
 * The Reed-Solomon codes are over GF(256) with polynomial 0x187, first
 * consecutive root 120 and primitive element 1, the same as dump978.
 */
#ifndef UAT_H
#define UAT_H

#include <stdint.h>
#include <stdbool.h>

#define UAT_ADSB_SYNC_WORD      0xEACDDA4E2ULL  // 36 bits
#define UAT_ADSB_SYNC_WORD_LOW  0xACDDA4E2UL    // low 32 bits, for 32-bit sync detectors

#define UAT_BASIC_DATA_BYTES    18
#define UAT_BASIC_FRAME_BYTES   30
#define UAT_LONG_DATA_BYTES     34
#define UAT_LONG_FRAME_BYTES    48

#define UAT_FRAME_INVALID       0
#define UAT_FRAME_BASIC         1
#define UAT_FRAME_LONG          2

// Address qualifier (low 3 bits of byte 0).
#define UAT_ADDR_ICAO_ADSB      0
#define UAT_ADDR_ICAO_TISB      2
#define UAT_ADDR_TISB_TRACK     3

// Air/ground state.
#define UAT_AG_SUBSONIC         0
#define UAT_AG_SUPERSONIC       1
#define UAT_AG_GROUND           2

typedef struct {
	uint8_t  payloadType;       // 0-31
	uint8_t  addressQualifier;  // UAT_ADDR_*
	uint32_t address;           // 24-bit ICAO (or other) address

	bool     positionValid;
	int32_t  latitude;          // 1/10000 degree, north positive
	int32_t  longitude;         // 1/10000 degree, east positive
	uint8_t  nic;               // navigation integrity category

	bool     altitudeValid;
	bool     altitudeGeometric; // false = barometric
	int32_t  altitude;          // feet

	uint8_t  airGround;         // UAT_AG_*
	bool     nsVelocityValid;
	int16_t  nsVelocity;        // knots, north positive (airborne only)
	bool     ewVelocityValid;
	int16_t  ewVelocity;        // knots, east positive (airborne only)
	bool     groundSpeedValid;
	int16_t  groundSpeed;       // knots (on the ground only)
	bool     verticalRateValid;
	int16_t  verticalRate;      // feet per minute, up positive

	bool     hasCallsign;       // only payload types 1 and 3 carry one
	bool     callsignIsSquawk;  // true if the field holds a squawk code
	char     callsign[9];       // trailing spaces removed
	uint8_t  emitterCategory;
} uat_adsb_t;

//------------uat_Init------------
// Builds the GF(256) tables. Call once before uat_CorrectFrame.
void uat_Init(void);

//------------uat_CorrectFrame------------
// Checks a received frame and fixes up to 7 (Long) or 6 (Basic) byte errors
// in place. frame must hold UAT_LONG_FRAME_BYTES bytes; for a Basic frame
// only the first 30 are used.
// Output: UAT_FRAME_LONG, UAT_FRAME_BASIC, or UAT_FRAME_INVALID.
// errors (may be NULL) gets the number of bytes corrected.
uint8_t uat_CorrectFrame(uint8_t *frame, uint8_t *errors);

//------------uat_Decode------------
// Decodes the data bytes of a corrected frame.
void uat_Decode(const uint8_t *frame, uat_adsb_t *out);

#endif
