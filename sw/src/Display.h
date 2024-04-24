#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "./inc/ST7735.h"
#include "adsb.h"
#include "encoder.h"
#include "math.h"

#define SCREEN_WIDTH 127
#define SCREEN_HEIGHT 63
#define RADIUS 10
#define M_PI 3.14159

/**
 * @brief Displays flight information on the screen.
 * @param index Index of the flight to be displayed.
 * @param flights Array of flight data.
 */
void FlightPage(flight_t *flight, uint8_t index);

/**
 * @brief Displays one section of the loading circle.
 * @param i The section of the loading circle to be displayed (from 1 to 100).
 */
void LoadingPage(int i);

void DisplayInit(flight_t flightData[]);

#endif /* DISPLAY_H */
