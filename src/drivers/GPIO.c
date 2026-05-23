// GPIO.c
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
//
// Note: edge-triggered interrupt configuration for SW1/SW2 is done in Switch_Init().

#include "GPIO.h"
#include "tm4c123gh6pm.h"
#include <stdint.h>

void GPIO_PortF_Init(void) {
  // 1) Enable Port F clock via both modern and legacy registers
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R5;
  SYSCTL_RCGC2_R    |= 0x20;
  while ((SYSCTL_RCGC2_R & 0x20) == 0) {}

  // 2) Unlock PF0 (shared with NMI — must unlock before configuring)
  GPIO_PORTF_LOCK_R  = GPIO_LOCK_KEY;
  GPIO_PORTF_CR_R   |= SW2_MASK;

  // 3) Disable analog on all Port F pins
  GPIO_PORTF_AMSEL_R &= ~(LED_RED_MASK | LED_BLUE_MASK | SW1_MASK | SW2_MASK);

  // 4) Select regular GPIO function (no alternate function)
  GPIO_PORTF_PCTL_R  &= ~0x000F00FF;

  // 5) PF1, PF2 outputs (LEDs); PF0, PF4 inputs (switches)
  GPIO_PORTF_DIR_R    =  (GPIO_PORTF_DIR_R & ~(SW1_MASK | SW2_MASK))
                        | LED_RED_MASK | LED_BLUE_MASK;

  // 6) No alternate function
  GPIO_PORTF_AFSEL_R &= ~(LED_RED_MASK | LED_BLUE_MASK | SW1_MASK | SW2_MASK);

  // 7) Enable pull-ups on switch pins (switches are active-low on LaunchPad)
  GPIO_PORTF_PUR_R   |= SW1_MASK | SW2_MASK;

  // 8) Enable digital I/O on all used pins
  GPIO_PORTF_DEN_R   |= LED_RED_MASK | LED_BLUE_MASK | SW1_MASK | SW2_MASK;

  // 9) Start with LEDs off
  GPIO_PORTF_DATA_R  &= ~(LED_RED_MASK | LED_BLUE_MASK);
}

void LED_RedOn(void)     { GPIO_PORTF_DATA_R |=  LED_RED_MASK;  }
void LED_RedOff(void)    { GPIO_PORTF_DATA_R &= ~LED_RED_MASK;  }
void LED_RedToggle(void) { GPIO_PORTF_DATA_R ^=  LED_RED_MASK;  }

void LED_BlueOn(void)     { GPIO_PORTF_DATA_R |=  LED_BLUE_MASK; }
void LED_BlueOff(void)    { GPIO_PORTF_DATA_R &= ~LED_BLUE_MASK; }
void LED_BlueToggle(void) { GPIO_PORTF_DATA_R ^=  LED_BLUE_MASK; }

void LED_AllOff(void)    { GPIO_PORTF_DATA_R &= ~(LED_RED_MASK | LED_BLUE_MASK); }

uint8_t GPIO_SW1_Pressed(void) { return (GPIO_PORTF_DATA_R & SW1_MASK) ? 0 : 1; }
uint8_t GPIO_SW2_Pressed(void) { return (GPIO_PORTF_DATA_R & SW2_MASK) ? 0 : 1; }
