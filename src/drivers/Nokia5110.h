// Nokia5110.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#ifndef NOKIA5110_H
#define NOKIA5110_H

// Hardware (Option A) — all signals on Port D:
// Nokia 5110    TM4C123 Pin   Type
// Clk     --->  PD0           SSI1Clk (alt function 2)
// CE      --->  PD1           GPIO output, active low (manual chip select)
// Din     --->  PD3           SSI1Tx  (alt function 2)
// D/C     --->  PD6           GPIO output (0=command, 1=data)
// RST     --->  PD7           GPIO output, active low (NMI -- requires unlock)
// Vcc     --->  3.3V
// Gnd     --->  GND

#include <stdint.h>

// Maximum dimensions of the LCD. Pixels are numbered 0 to (MAX-1).
#define MAX_X                   84
#define MAX_Y                   48

// Contrast: 0xA0 (lighter) to 0xCF (darker). 0xBF is a good starting point.
#define CONTRAST                0xBF

// Index for the custom LB (Long Beach) glyph appended at the end of the ASCII table.
#define LB                      127

void Nokia5110_Init(void);

void Nokia5110_OutChar(uint8_t data);

void Nokia5110_OutString(uint8_t *ptr);

void Nokia5110_OutUDec(uint16_t n);

void Nokia5110_SetCursor(uint8_t newX, uint8_t newY);

void Nokia5110_Clear(void);

void Nokia5110_DrawFullImage(const uint8_t *ptr);

void Nokia5110_ClearBuffer(void);

void Nokia5110_DisplayBuffer(void);

void Nokia5110_PrintBMP(uint8_t xpos, uint8_t ypos, const uint8_t *ptr, uint8_t threshold);

#endif // NOKIA5110_H
