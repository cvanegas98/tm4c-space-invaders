// ADC.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis
//
// ADC driver for potentiometer input
// Reference: Project 2 ADCSS0 implementation

#ifndef __ADC_H__
#define __ADC_H__

#include <stdint.h>
#include "tm4c123gh6pm.h"

// Potentiometer GPIO pin mask (Port E)
// Potentiometer is connected to AIN0 (PE3)
#define POTENTIOMETER_MASK  0x08    // PE3 — AIN0

// ADC0 SS0 trigger and status
#define ADC0_PSSI_SS0      0x0001   // initiate SS0 sampling
#define ADC0_ISC_SS0       0x0001   // acknowledge SS0 completion
#define ADC0_RIS_SS0       0x0001   // SS0 raw interrupt status bit
#define ADC0_IM_SS0        0x0001   // SS0 interrupt mask bit
#define ADC_RESULT_MASK    0x0FFF   // 12-bit ADC result from FIFO

// Function prototypes
// Initializes ADC0 SS0 for software-triggered potentiometer sampling (AIN0)
// Max sample rate: <=125,000 samples/second
// SS0 priority: 1st (highest)
// ADC0 is configured for single-shot sampling
void ADC0_InitSWTriggerSeq0_Ch0(void);

// Reads the potentiometer value from ADC0 SS0
// Returns: 12-bit ADC result (0-4095 corresponding to 0-3.3V)
uint16_t ADC0_InSeq0(void);

#endif