// GPIO.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
// system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis
//
// Port F pin assignments:
//   PF0 - SW2 (right switch): start/reset game  [NMI unlock required]
//   PF1 - Red  LED: game active indicator
//   PF2 - Blue LED: bullet fired indicator
//   PF4 - SW1 (left switch): fire bullet on release

#ifndef __GPIO_H__
#define __GPIO_H__

#include <stdint.h>

// Masks
#define SW2_MASK      0x01   // PF0
#define LED_RED_MASK  0x02   // PF1
#define LED_BLUE_MASK 0x04   // PF2
#define SW1_MASK      0x10   // PF4

// Initialize Port F: LEDs as outputs, switches as inputs with pull-ups.
// Interrupt configuration for SW1/SW2 is handled by Switch_Init().
void GPIO_PortF_Init(void);

// LED control
void LED_RedOn(void);
void LED_RedOff(void);
void LED_RedToggle(void);
void LED_BlueOn(void);
void LED_BlueOff(void);
void LED_BlueToggle(void);
void LED_AllOff(void);

// Switch state (1 = pressed, 0 = released)
uint8_t GPIO_SW1_Pressed(void);
uint8_t GPIO_SW2_Pressed(void);

#endif
