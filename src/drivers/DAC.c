// DAC.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#include "DAC.h"
#include "tm4c123gh6pm.h"

// Bit-banded address for PB3-PB0 (mask = 0x0F).
// Port B base = 0x40005000; offset = 0x0F << 2 = 0x3C.
// Sound.c uses this address directly to write 4-bit samples.
#define DAC (*((volatile uint32_t *)0x4000503C))

// **************DAC_Init*********************
void DAC_Init(void){
  volatile unsigned long delay;

  SYSCTL_RCGC2_R |= SYSCTL_RCGC2_GPIOB; // enable Port B clock
  delay = SYSCTL_RCGC2_R;                 // allow time to finish activating

  GPIO_PORTB_AMSEL_R &= ~0x0F;            // disable analog on PB3-PB0
  GPIO_PORTB_PCTL_R  &= ~0x0000FFFF;     // GPIO, not alternate function
  GPIO_PORTB_DIR_R   |=  0x0F;           // PB3-PB0 as outputs
  GPIO_PORTB_AFSEL_R &= ~0x0F;           // no alternate function
  GPIO_PORTB_DEN_R   |=  0x0F;           // enable digital I/O on PB3-PB0
  GPIO_PORTB_DR8R_R  |=  0x0F;           // 8 mA drive strength for speaker load

  DAC = 0;                                // start with outputs at zero (silence)
}

// **************DAC_Out*********************
void DAC_Out(uint8_t data) {
  DAC = data & 0x0F;
}
