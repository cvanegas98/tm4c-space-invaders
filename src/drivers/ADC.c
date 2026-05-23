// ADC.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

// ADC driver for potentiometer input
// The potentiometer is read using ADC0 Sample Sequencer 0 (SS0):
//   Potentiometer: AIN0 (PE3)

#include "ADC.h"
#include "tm4c123gh6pm.h"
#include <stdint.h>

// This initialization function sets up ADC0 SS0 for potentiometer sampling
// Parameters:
// - Max sample rate: <=125,000 samples/second
// - Sequencer 0 priority: 1st (highest)
// - SS0 triggering event: software trigger
// - SS0 Sample 0: AIN0 (PE3), potentiometer
// - SS0 interrupts: flag set on completion but no interrupt requested
// 
// Reference: Project 2 ADCSS0.c ADC0_InitSWTriggerSeq0_Ch012()

void ADC0_InitSWTriggerSeq0_Ch0(void) {
  // 1) Activate clock for Port E
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R4;
  while ((SYSCTL_RCGCGPIO_R & SYSCTL_RCGCGPIO_R4) != SYSCTL_RCGCGPIO_R4) {}

  // 2) Make PE3 (potentiometer pin) input
  GPIO_PORTE_DIR_R   &= ~POTENTIOMETER_MASK;
  
  // 3) Enable alternate function for PE3
  GPIO_PORTE_AFSEL_R |=  POTENTIOMETER_MASK;
  
  // 4) Disable digital I/O on PE3
  GPIO_PORTE_DEN_R   &= ~POTENTIOMETER_MASK;
  
  // 5) Enable analog function on PE3
  GPIO_PORTE_AMSEL_R |=  POTENTIOMETER_MASK;

  // 6) Activate ADC0 clock
  SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R0;
  while ((SYSCTL_RCGCADC_R & SYSCTL_RCGCADC_R0) == 0) {}  // wait for ADC0 ready

  // 7) Configure for 125K sample rate (max rate for TM4C123)
  ADC0_PC_R = ADC_PC_SR_125K;
  
  // 8) Set SS0 priority to highest (0x0 = highest, 0x3 = lowest)
  ADC0_SSPRI_R = 0x0000;  // Only SS0 is used, priority doesn't matter
  
  // 9) Disable SS0 before configuring
  ADC0_ACTSS_R &= ~ADC_ACTSS_ASEN0;
  
  // 10) SS0 trigger = software (no hardware trigger)
  ADC0_EMUX_R &= ~ADC_EMUX_EM0_M;

  // 11) Configure SSMUX0 for AIN0 (potentiometer) on slot 0
  // Clear bits for slot 0, then set to channel 0
  ADC0_SSMUX0_R = (ADC0_SSMUX0_R & ~0x0F) | 0x00;  // AIN0 on slot 0

  // 12) Configure SSCTL0: set IE (interrupt enable) and END (end of sequence) on slot 0
  // This tells the ADC to interrupt on slot 0 completion and marks it as end of sequence
  ADC0_SSCTL0_R = (ADC0_SSCTL0_R & ~0x0F) | (ADC_SSCTL0_IE0 | ADC_SSCTL0_END0);

  // 13) Disable SS0 interrupt request (we'll poll the flag instead)
  ADC0_IM_R &= ~ADC0_IM_SS0;
  
  // 14) Enable SS0
  ADC0_ACTSS_R |= ADC_ACTSS_ASEN0;
}

// Reads the potentiometer value from ADC0 SS0
// Returns: 12-bit ADC result (0-4095 corresponding to 0-3.3V)
//
// Reference: Project 2 ADCSS0.c ADC0_InSeq0()
uint16_t ADC0_InSeq0(void) {
  uint16_t result;
  
  // 1) Initiate SS0 sampling
  ADC0_PSSI_R = ADC0_PSSI_SS0;
  
  // 2) Wait for conversion to finish (poll RIS flag)
  while ((ADC0_RIS_R & ADC0_RIS_SS0) == 0) {}
  
  // 3) Read potentiometer value from FIFO (12-bit result)
  result = ADC0_SSFIFO0_R & ADC_RESULT_MASK;
  
  // 4) Acknowledge completion
  ADC0_ISC_R = ADC0_ISC_SS0;
  return result;
  }