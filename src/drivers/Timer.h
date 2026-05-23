// Timer.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
// system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#ifndef __TIMER_H__
#define __TIMER_H__

#include <stdint.h>

// Timer0A - 10Hz game loop
// Timer0A_Init(GameUpdate, 5000000) for 10Hz at 50MHz
// dont start,  call Timer0A_Start() after SW2 pressed
void Timer0A_Init(void(*task)(void), uint32_t period);
void Timer0A_Start(void);
void Timer0A_Stop(void);
void Timer0A_SetTask(void(*task)(void));

// Timer1A - sound sample playback
// sample rate: 50MHz / period = Hz  ex: 50000000/11000 = 4545 for ~11kHz
void Timer1A_Init(void(*task)(void), uint32_t period);
void Timer1A_Start(void);
void Timer1A_Stop(void);

#endif
