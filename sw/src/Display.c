
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "./inc/ST7735.h"
#include "Display.h"
#include "math.h"

#define SCREEN_WIDTH 127
#define SCREEN_HEIGHT 63
#define RADIUS 10
#define M_PI 3.14159

void FlightPage(int index);
void LoadingPage(int i);
void ClearScreen(void);

//Shows Flight#, Destination, Speed, and Altitude for the specified index
//Call again with a new index to cycle through pages
void FlightPage(int index /*add with array of flight information*/){
	ST7735_SetCursor(0,0);
	ST7735_OutString("Flight #" /*concatenate with flightnumber from array*/);
	ST7735_SetCursor(0,1);
	ST7735_OutString("To: ");
	ST7735_SetCursor(0,2);
	ST7735_OutString("Ground Speed: MPH");
	ST7735_SetCursor(0,3);
	ST7735_OutString("Vertical Speed: MPH");
	ST7735_SetCursor(0,4);
	ST7735_OutString("Longitude: °");
	ST7735_SetCursor(0,5);
	ST7735_OutString("Latitude: °");
	ST7735_SetCursor(0,6);
	ST7735_OutString("Altitude: Miles");

	ST7735_SetCursor(0,15);
//	ST7735_OutString("Page: " + index + "/10"); //what index of array we are at
}

//displays one section of the loading circle
//call multiple times to show a full spinning circle/loading animation
//i can be from 1 to 100
void LoadingPage(int i){
    int centerX = SCREEN_WIDTH / 2;
    int centerY = SCREEN_HEIGHT / 2;
    double theta, x, y, oldTheta, oldX, oldY;

    theta = 2 * M_PI * i / 100;
	if(i > 0){
		oldTheta = 2 * M_PI * (i-1) / 100;
	}
	else{
		oldTheta = 2 * M_PI * (100) / 100;
	}

    x = centerX + RADIUS * cos(theta);
    y = centerY + RADIUS * sin(theta);
	oldX = centerX + RADIUS * cos(oldTheta);
    oldY = centerY + RADIUS * sin(oldTheta);

	ST7735_DrawPixel((int) x, (int) y, ST7735_WHITE);
	ST7735_DrawPixel((int) oldX, (int) oldY, ST7735_BLACK);
}

void ClearScreen(void){
	//ST7735_Fill(0);
}
