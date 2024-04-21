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

void FlightPage(int index, struct FlightInformation flights[]);
void LoadingPage(int i);
void ClearScreen(void);

//Shows Flight#, Destination, Speed, and Altitude for the specified index
//Call again with a new index to cycle through pages

/*
	//this needs to be a global struct or somehow accessible in the reciever handler
	Struct FlightInformation
		int num
		String destination
		int gSpeed
		int vSpeed
		
		//these need to be in the format of 1234 = 12.34 (fixed point with 2 decimals)
		int longitutde
		int latitude
		int altitude
*/
void FlightPage(int index, struct FlightInformation flights[]){
	ST7735_SetCursor(0,0);
	ST7735_OutString("Flight #");
	ST7735_OutUDec(flights[index].num);
	ST7735_SetCursor(0,1);
	ST7735_OutString("To: ");
	ST7735_OutString(flights[index].destination);
	ST7735_SetCursor(0,2);
	ST7735_OutString("Ground Speed: ");
	ST7735_OutUDec(flights[index].gNSSpeed);
	ST7735_OutString("MPH (N-S), ");
	ST7735_OutUDec(flights[index].gEWSpeed);
	ST7735_OutString("MPH (E-W)");
	ST7735_SetCursor(0,3);
	ST7735_OutString("Vertical Speed: ");
	ST7735_OutUDec(flights[index].vSpeed);
	ST7735_OutString("MPH");
	ST7735_SetCursor(0,4);
	ST7735_OutString("Longitude: ");
	ST7735_uBinOut6(flights[index].longitude);
	ST7735_OutString("°");
	ST7735_SetCursor(0,5);
	ST7735_OutString("Latitude: ");
	ST7735_uBinOut6(flights[index].latitude);
	ST7735_OutString("°");
	ST7735_SetCursor(0,6);
	ST7735_OutString("Altitude: ");
	ST7735_uBinOut6(flights[index].altitude);
	ST7735_OutString("Miles");
	ST7735_SetCursor(0,15);
	ST7735_OutString("Page: ");
	ST7735_OutUDec(index);
	ST7735_OutString("/10");
}

//displays one section of the loading circle
//call multiple times to show a full spinning circle/loading animation
//i can be from 1 to 100

/*
		//example call - waits until GetADSBData() returns true
		while(GetADSBData()){
			for (int i = 1; i<101; 1++){
				LoadingPage(i);
			}
		}

*/
void LoadingPage(int i){
	
    int centerX = SCREEN_WIDTH / 2;
    int centerY = SCREEN_HEIGHT / 2;
    double theta, x, y, oldTheta, oldX, oldY;

    theta = 2 * M_PI * i / 100;
	if(i > 1){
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
	ST7735_FillScreen(0);
}
