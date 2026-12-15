/**
 * @file    uat.c
 * @brief   978 MHz UAT ADS-B frame error correction and decoding (RTCA DO-282B).
 *
 * The bit layout of the header, state vector and mode status fields was
 * checked against dump978 (github.com/mutability/dump978), which decodes the
 * same frames from a software radio.
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "uat.h"

/*------------------------- GF(256) arithmetic -------------------------*/

#define GF_POLY   0x187   // x^8 + x^7 + x^2 + x + 1
#define RS_FCR    120     // first consecutive root is alpha^120
#define RS_MAX_ROOTS 14

static uint8_t gfExp[512];
static uint8_t gfLog[256];
static bool gfReady = false;

void uat_Init(void){
	uint16_t x = 1;
	for(uint16_t i = 0; i < 255; i++){
		gfExp[i] = (uint8_t)x;
		gfLog[x] = (uint8_t)i;
		x <<= 1;
		if(x & 0x100) x ^= GF_POLY;
	}
	for(uint16_t i = 255; i < 512; i++){
		gfExp[i] = gfExp[i - 255];
	}
	gfLog[0] = 0;	// unused: log(0) is undefined
	gfReady = true;
}

static uint8_t gfMul(uint8_t a, uint8_t b){
	if(a == 0 || b == 0) return 0;
	return gfExp[gfLog[a] + gfLog[b]];
}

// b must not be 0.
static uint8_t gfDiv(uint8_t a, uint8_t b){
	if(a == 0) return 0;
	return gfExp[gfLog[a] + 255 - gfLog[b]];
}

// alpha^e for any integer e.
static uint8_t gfPow(int32_t e){
	e %= 255;
	if(e < 0) e += 255;
	return gfExp[e];
}

/*--------------------------- Reed-Solomon ---------------------------*/

// Corrects a shortened RS codeword in place: len bytes, the last nroots of
// which are parity. Byte 0 is the highest-degree coefficient.
// Returns the number of bytes corrected, or -1 if the errors cannot be fixed.
// The codeword is left unchanged on failure.
static int8_t rs_Correct(uint8_t *cw, uint8_t len, uint8_t nroots){
	uint8_t synd[RS_MAX_ROOTS];
	bool clean = true;

	// Syndromes S_j = r(alpha^(FCR + j)).
	for(uint8_t j = 0; j < nroots; j++){
		uint8_t root = gfPow(RS_FCR + j);
		uint8_t s = 0;
		for(uint8_t i = 0; i < len; i++){
			s = gfMul(s, root) ^ cw[i];
		}
		synd[j] = s;
		if(s) clean = false;
	}
	if(clean) return 0;

	// Berlekamp-Massey: find the error locator polynomial lambda(x).
	uint8_t lambda[RS_MAX_ROOTS + 1] = {1};
	uint8_t prev[RS_MAX_ROOTS + 1] = {1};
	uint8_t tmp[RS_MAX_ROOTS + 1];
	uint8_t L = 0, m = 1, b = 1;

	for(uint8_t n = 0; n < nroots; n++){
		uint8_t d = synd[n];
		for(uint8_t i = 1; i <= L; i++){
			d ^= gfMul(lambda[i], synd[n - i]);
		}
		if(d == 0){
			m++;
			continue;
		}
		uint8_t coef = gfDiv(d, b);
		if(2 * L <= n){
			memcpy(tmp, lambda, sizeof(lambda));
			for(uint8_t i = 0; i + m <= nroots; i++){
				lambda[i + m] ^= gfMul(coef, prev[i]);
			}
			L = n + 1 - L;
			memcpy(prev, tmp, sizeof(prev));
			b = d;
			m = 1;
		} else {
			for(uint8_t i = 0; i + m <= nroots; i++){
				lambda[i + m] ^= gfMul(coef, prev[i]);
			}
			m++;
		}
	}
	if(L == 0 || L > nroots / 2) return -1;

	// Chien search: byte i has locator X = alpha^(len-1-i). It is in error
	// when lambda(X^-1) = 0.
	uint8_t errPos[RS_MAX_ROOTS / 2];
	uint8_t found = 0;
	for(uint8_t i = 0; i < len; i++){
		uint8_t xInv = gfPow(-(int32_t)(len - 1 - i));
		uint8_t v = 0;
		for(int8_t k = (int8_t)L; k >= 0; k--){
			v = gfMul(v, xInv) ^ lambda[k];
		}
		if(v == 0){
			if(found == L) return -1;
			errPos[found++] = i;
		}
	}
	if(found != L) return -1;

	// omega(x) = S(x) * lambda(x) mod x^nroots
	uint8_t omega[RS_MAX_ROOTS];
	for(uint8_t k = 0; k < nroots; k++){
		uint8_t v = 0;
		for(uint8_t i = 0; i <= k && i <= L; i++){
			v ^= gfMul(lambda[i], synd[k - i]);
		}
		omega[k] = v;
	}

	// Forney: e = X^(1-FCR) * omega(X^-1) / lambda'(X^-1)
	uint8_t errVal[RS_MAX_ROOTS / 2];
	for(uint8_t e = 0; e < found; e++){
		int32_t p = len - 1 - errPos[e];
		uint8_t xInv = gfPow(-p);

		uint8_t num = 0;
		for(int8_t k = (int8_t)nroots - 1; k >= 0; k--){
			num = gfMul(num, xInv) ^ omega[k];
		}
		uint8_t den = 0;	// formal derivative: odd terms only
		for(uint8_t k = 1; k <= L; k += 2){
			den ^= gfMul(lambda[k], gfPow(-p * (int32_t)(k - 1)));
		}
		if(den == 0) return -1;

		errVal[e] = gfMul(gfPow(p * (1 - RS_FCR)), gfDiv(num, den));
	}

	for(uint8_t e = 0; e < found; e++){
		cw[errPos[e]] ^= errVal[e];
	}
	return (int8_t)found;
}

uint8_t uat_CorrectFrame(uint8_t *frame, uint8_t *errors){
	uint8_t work[UAT_LONG_FRAME_BYTES];
	int8_t n;

	if(!gfReady) uat_Init();

	// Try Long first: payload type must be non-zero.
	memcpy(work, frame, UAT_LONG_FRAME_BYTES);
	n = rs_Correct(work, UAT_LONG_FRAME_BYTES, UAT_LONG_FRAME_BYTES - UAT_LONG_DATA_BYTES);
	if(n >= 0 && (work[0] >> 3) != 0){
		memcpy(frame, work, UAT_LONG_FRAME_BYTES);
		if(errors) *errors = (uint8_t)n;
		return UAT_FRAME_LONG;
	}

	// Then Basic: payload type must be zero.
	memcpy(work, frame, UAT_BASIC_FRAME_BYTES);
	n = rs_Correct(work, UAT_BASIC_FRAME_BYTES, UAT_BASIC_FRAME_BYTES - UAT_BASIC_DATA_BYTES);
	if(n >= 0 && (work[0] >> 3) == 0){
		memcpy(frame, work, UAT_BASIC_FRAME_BYTES);
		if(errors) *errors = (uint8_t)n;
		return UAT_FRAME_BASIC;
	}

	return UAT_FRAME_INVALID;
}

/*------------------------------ Decoding ------------------------------*/

// Base-40 character set used for callsigns.
static const char base40[41] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ  ..";

// Header: bytes 0-3.
static void uat_DecodeHeader(const uint8_t *f, uat_adsb_t *out){
	out->payloadType      = f[0] >> 3;
	out->addressQualifier = f[0] & 0x07;
	out->address          = ((uint32_t)f[1] << 16) | ((uint32_t)f[2] << 8) | f[3];
}

// Converts an 11-bit sign-magnitude velocity (0 = not available).
static bool uat_Velocity(uint16_t raw, bool supersonic, int16_t *out){
	if((raw & 0x3FF) == 0) return false;
	int16_t v = (int16_t)((raw & 0x3FF) - 1);
	if(supersonic) v *= 4;
	if(raw & 0x400) v = -v;
	*out = v;
	return true;
}

// State vector: bytes 4-16.
static void uat_DecodeStateVector(const uint8_t *f, uat_adsb_t *out){
	uint32_t rawLat = ((uint32_t)f[4] << 15) | ((uint32_t)f[5] << 7) | (f[6] >> 1);
	uint32_t rawLon = ((uint32_t)(f[6] & 0x01) << 23) | ((uint32_t)f[7] << 15) |
	                  ((uint32_t)f[8] << 7) | (f[9] >> 1);
	out->nic = f[11] & 0x0F;

	// All-zero position with NIC 0 means "no position".
	if(out->nic != 0 || rawLat != 0 || rawLon != 0){
		// 360 degrees = 2^24 counts; convert to 1/10000 degree with rounding.
		int32_t lat = (int32_t)(((uint64_t)rawLat * 3600000UL + (1UL << 23)) >> 24);
		int32_t lon = (int32_t)(((uint64_t)rawLon * 3600000UL + (1UL << 23)) >> 24);
		if(lat > 900000)  lat -= 1800000;
		if(lon > 1800000) lon -= 3600000;
		out->positionValid = true;
		out->latitude = lat;
		out->longitude = lon;
	}

	uint16_t rawAlt = ((uint16_t)f[10] << 4) | (f[11] >> 4);
	if(rawAlt != 0){
		out->altitudeValid = true;
		out->altitudeGeometric = (f[9] & 0x01) != 0;
		out->altitude = ((int32_t)rawAlt - 1) * 25 - 1000;
	}

	out->airGround = (f[12] >> 6) & 0x03;
	uint16_t field1 = ((uint16_t)(f[12] & 0x1F) << 6) | (f[13] >> 2);
	uint16_t field2 = ((uint16_t)(f[13] & 0x03) << 9) | ((uint16_t)f[14] << 1) | (f[15] >> 7);

	if(out->airGround == UAT_AG_SUBSONIC || out->airGround == UAT_AG_SUPERSONIC){
		bool super = (out->airGround == UAT_AG_SUPERSONIC);
		out->nsVelocityValid = uat_Velocity(field1, super, &out->nsVelocity);
		out->ewVelocityValid = uat_Velocity(field2, super, &out->ewVelocity);

		uint16_t rawVv = ((uint16_t)(f[15] & 0x7F) << 4) | (f[16] >> 4);
		if((rawVv & 0x1FF) != 0){
			int16_t vv = (int16_t)(((rawVv & 0x1FF) - 1) * 64);
			if(rawVv & 0x200) vv = -vv;
			out->verticalRateValid = true;
			out->verticalRate = vv;
		}
	} else if(out->airGround == UAT_AG_GROUND){
		if(field1 != 0){
			out->groundSpeedValid = true;
			out->groundSpeed = (int16_t)((field1 & 0x3FF) - 1);
		}
	}
}

// Mode status: bytes 17-26 (payload types 1 and 3).
static void uat_DecodeModeStatus(const uint8_t *f, uat_adsb_t *out){
	uint16_t w0 = ((uint16_t)f[17] << 8) | f[18];
	uint16_t w1 = ((uint16_t)f[19] << 8) | f[20];
	uint16_t w2 = ((uint16_t)f[21] << 8) | f[22];

	out->emitterCategory = (w0 / 1600) % 40;
	out->callsign[0] = base40[(w0 / 40) % 40];
	out->callsign[1] = base40[w0 % 40];
	out->callsign[2] = base40[(w1 / 1600) % 40];
	out->callsign[3] = base40[(w1 / 40) % 40];
	out->callsign[4] = base40[w1 % 40];
	out->callsign[5] = base40[(w2 / 1600) % 40];
	out->callsign[6] = base40[(w2 / 40) % 40];
	out->callsign[7] = base40[w2 % 40];
	out->callsign[8] = '\0';

	for(int8_t i = 7; i >= 0 && out->callsign[i] == ' '; i--){
		out->callsign[i] = '\0';
	}

	out->hasCallsign = (out->callsign[0] != '\0');
	out->callsignIsSquawk = out->hasCallsign && ((f[26] & 0x02) == 0);
}

void uat_Decode(const uint8_t *frame, uat_adsb_t *out){
	memset(out, 0, sizeof(*out));
	uat_DecodeHeader(frame, out);

	switch(out->payloadType){
	case 0: case 2: case 4: case 5: case 6:
	case 7: case 8: case 9: case 10:
		uat_DecodeStateVector(frame, out);
		break;
	case 1: case 3:
		uat_DecodeStateVector(frame, out);
		uat_DecodeModeStatus(frame, out);
		break;
	default:
		break;	// types 11-31 are reserved: header only
	}
}
