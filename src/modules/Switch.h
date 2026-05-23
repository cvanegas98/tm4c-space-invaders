// Switch.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis


#ifndef __SWITCH_H__
#define __SWITCH_H__

#include <stdint.h>

// Event definitions
#define SW_EVENT_NONE  0
#define SW_EVENT_START 1   // SW2 pressed: start game
#define SW_EVENT_FIRE  2   // SW1 released: fire bullet

// Legacy aliases kept for any callers using the old names
#define SW_MODE_NONE  SW_EVENT_NONE
#define SW_MODE_START SW_EVENT_START
#define SW_MODE_FIRE  SW_EVENT_FIRE

// Function prototypes
void Switch_Init(void);
void Switch_Handler(void);
uint8_t Switch_GetEvent(void);
uint8_t Switch_IsStartPressed(void);
uint8_t Switch_IsFirePressed(void);

#endif
