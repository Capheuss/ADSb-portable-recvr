#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "encoder.c"
#include "./inc/ST7735.h"
void FlightPage(int index, struct FlightInformation flights[]);
void LoadingPage(int i);
void ClearScreen(void);