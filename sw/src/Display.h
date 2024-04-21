#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "encoder.c"
#include "./inc/ST7735.h"
void FlightPage(int index, flight_t flights[]);
void LoadingPage(int i);
void ClearScreen(void);