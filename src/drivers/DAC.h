// DAC.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#ifndef __DAC_H__
#define __DAC_H__

#include "stdint.h"

// **************DAC_Init*********************
// Initialize 4-bit DAC on Port B (PB0-PB3) as GPIO outputs.
// Drives all outputs low on completion.
// Input: none
// Output: none
void DAC_Init(void);

// **************DAC_Out*********************
// Write a 4-bit value to the R-2R DAC on PB0-PB3.
// Input: data — value 0-15 (upper bits ignored)
// Output: none
void DAC_Out(uint8_t data);

#endif // __DAC_H__
