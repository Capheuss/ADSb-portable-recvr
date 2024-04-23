#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "./inc/ST7735.h"
#include "adsb.h"
#include "Display.h"
#include "encoder.h"
#include "math.h"

flight_t *flights[10];

void FlightPage(uint8_t index){
	Output_Clear();
	ST7735_SetCursor(0,0);
	
	if(flights[index]->icao == NULL) ST7735_OutString("Flight Data\n" 
																										"Unavailable\n");
	else{
		ST7735_OutString("ICAO: "); 	  		ST7735_OutString(flights[index]->icao); 	 		 ST7735_OutString("\n\r");
		ST7735_OutString("Callsign: "); 	  ST7735_OutString(flights[index]->callsign); 	 ST7735_OutString("\n");
		ST7735_OutString("Dest: "); 				ST7735_OutString(flights[index]->destination); ST7735_OutString("\n\r");
		ST7735_OutString("NSS: ");    			ST7735_OutUDec(flights[index]->gNSSpeed);      ST7735_OutString(" MPH\n");
		ST7735_OutString("EWS: "); 					ST7735_OutUDec(flights[index]->gEWSpeed); 	   ST7735_OutString(" MPH\n");
		ST7735_OutString("VSpeed: "); 			ST7735_OutUDec(flights[index]->vSpeed);    		 ST7735_OutString(" MPH\n");
		ST7735_OutString("Long: "); 				ST7735_OutUDec(flights[index]->longitude);   	 ST7735_OutString("\n");
		ST7735_OutString("Lat: "); 					ST7735_OutUDec(flights[index]->latitude);    	 ST7735_OutString("\n");
		ST7735_OutString("Alt: "); 					ST7735_OutUDec(flights[index]->altitude);      ST7735_OutString(" Mi\n");
		ST7735_OutString("Pg: "); 					ST7735_OutUDec(index + 1); 									   ST7735_OutString("/10\n\r");
	}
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

void DisplayInit(flight_t flightData[]){

	*flights = flightData;
}
