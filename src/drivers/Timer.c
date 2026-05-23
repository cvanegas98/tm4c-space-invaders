// Timer.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
// system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#include "Timer.h"
#include "tm4c123gh6pm.h"
#include <stdint.h>

static void (*TimerTask0)(void);
static void (*TimerTask1)(void);

// ---- Timer0A: 10Hz game loop ----

void Timer0A_Init(void(*task)(void), uint32_t period) {
  TimerTask0 = task;

  SYSCTL_RCGCTIMER_R |= 0x01;
  while ((SYSCTL_PRTIMER_R & 0x01) == 0) {}

  TIMER0_CTL_R  = 0x00000000;
  TIMER0_CFG_R  = 0x00000000;  // 32-bit mode
  TIMER0_TAMR_R = 0x00000002;  // periodic

  // period - 1 because counter goes TAILR down to 0
  // pass 5000000 for 10Hz at 50MHz
  TIMER0_TAILR_R = period - 1;
  TIMER0_TAPR_R  = 0;

  TIMER0_ICR_R = 0x00000001;
  TIMER0_IMR_R = 0x00000001;

  // IRQ 19, priority 2
  NVIC_PRI4_R = (NVIC_PRI4_R & 0x00FFFFFF) | 0x40000000;
  NVIC_EN0_R  = 1 << 19;

  // dont start yet, call Timer0A_Start() after SW2 is pressed
}

void Timer0A_Handler(void) {
  TIMER0_ICR_R = 0x00000001;
  if (TimerTask0) {
    (*TimerTask0)();
  }
}

void Timer0A_Start(void) {
  TIMER0_CTL_R |= 0x01;
}

void Timer0A_Stop(void) {
  TIMER0_CTL_R &= ~0x01;
}

void Timer0A_SetTask(void(*task)(void)) {
  TimerTask0 = task;
}


// ---- Timer1A: sound sample playback ---

void Timer1A_Init(void(*task)(void), uint32_t period) {
  TimerTask1 = task;

  SYSCTL_RCGCTIMER_R |= 0x02;  // enable Timer1 clock
  while ((SYSCTL_PRTIMER_R & 0x02) == 0) {}

  TIMER1_CTL_R  = 0x00000000;
  TIMER1_CFG_R  = 0x00000000;  // 32-bit mode
  TIMER1_TAMR_R = 0x00000002;  // periodic

  // sample rate: 50MHz / desired_Hz = period
  // 50,000,000 / 11,000 = 4545 cycles → ~11kHz sample rate
  TIMER1_TAILR_R = period - 1;
  TIMER1_TAPR_R  = 0;

  TIMER1_ICR_R = 0x00000001;
  TIMER1_IMR_R = 0x00000001;

  // IRQ 21, priority 2 - sits in bits 15:13 of NVIC_PRI5
  NVIC_PRI5_R = (NVIC_PRI5_R & 0xFFFF00FF) | 0x00004000;
  NVIC_EN0_R  = 1 << 21;

  // dont start until a sound is triggered
}

void Timer1A_Handler(void) {
  TIMER1_ICR_R = 0x00000001;
  if (TimerTask1) {
    (*TimerTask1)();
  }
}

void Timer1A_Start(void) {
  TIMER1_CTL_R |= 0x01;
}

void Timer1A_Stop(void) {
  TIMER1_CTL_R &= ~0x01;
}
