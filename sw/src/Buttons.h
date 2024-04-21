#ifndef BUTTON_H
#define BUTTON_H

#include "../inc/tm4c123gh6pm.h"
#include "../inc/Unified_Port_Init.h"
#include "../inc/Timer5A.h"
#include <stdio.h>
#include <stdint.h>

#define BUTTONSAMPLEFREQ 	10
#define BUSCLOCKFREQ 		80000000

extern void (*Button1Task)(void);
extern void (*Button2Task)(void);
extern void (*Button3Task)(void);
extern void (*Button4Task)(void);

/**
 * @brief Checks the state of the buttons and executes corresponding tasks.
 */
void Buttons(void);

/**
 * @brief Initializes the buttons and assigns tasks to them.
 * @param task1 Pointer to the task function for button 1.
 * @param task2 Pointer to the task function for button 2.
 * @param task3 Pointer to the task function for button 3.
 * @param task4 Pointer to the task function for button 4.
 */
void Buttons_Init(void (*task1)(void), void (*task2)(void), void (*task3)(void), void (*task4)(void));

#endif /* BUTTON_H */
