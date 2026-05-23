// Switch.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#include "switch.h"
#include "GPIO.h"
#include "tm4c123gh6pm.h"
#include <stdint.h>

#define DEBOUNCE_MAX    5   // 5 * 10ms = 50ms debounce

// state variables
static uint8_t sw1_count;
static uint8_t sw2_count;
static uint8_t sw1_state;
static uint8_t sw2_state;

// edge detection (previous state)
static uint8_t sw1_prev_state;
static uint8_t sw2_prev_state;

// Event queue handling
static uint8_t pending_event;

void Switch_Init(void) {
    sw1_count = 0;
    sw2_count = 0;
    sw1_state = 1;
    sw2_state = 1;
    sw1_prev_state = 1;
    sw2_prev_state = 1;
    pending_event = SW_EVENT_NONE;

    // Configure Port F edge-triggered interrupts for SW1 (PF4) and SW2 (PF0)
    GPIO_PORTF_IS_R  &= ~(SW1_MASK | SW2_MASK);  // edge-sensitive
    GPIO_PORTF_IBE_R &= ~(SW1_MASK | SW2_MASK);  // single edge
    GPIO_PORTF_IEV_R |=  (SW1_MASK | SW2_MASK);  // rising edge (button release)
    GPIO_PORTF_ICR_R  =  (SW1_MASK | SW2_MASK);  // clear any stale flags
    GPIO_PORTF_IM_R  |=  (SW1_MASK | SW2_MASK);  // arm interrupts
    NVIC_PRI7_R = (NVIC_PRI7_R & 0xFF00FFFF) | 0x00A00000; // IRQ30 priority 5
    NVIC_EN0_R |= 0x40000000;                               // enable IRQ30 (GPIO Port F)
}

void Switch_Handler(void) {
    uint8_t sw1_raw, sw2_raw;

    // check if sw1 and sw2 is pressed, then take its raw value
    sw1_raw = GPIO_SW1_Pressed() ? 0 : 1;   
    sw2_raw = GPIO_SW2_Pressed() ? 0 : 1;

    if (sw1_raw == sw1_state) {
        sw1_count = 0;
    } else {
        sw1_count++;
        if (sw1_count >= DEBOUNCE_MAX) {
            sw1_state = sw1_raw;
            sw1_count = 0;
            
            // Detect rising edge (released -> pressed) for fire on release
            if (sw1_state == 1 && sw1_prev_state == 0) {
                // SW1 was just released
                pending_event = SW_EVENT_FIRE;
            }
            sw1_prev_state = sw1_state;
        }
    }
    
    if (sw2_raw == sw2_state) {
        sw2_count = 0;
    } else {
        sw2_count++;
        if (sw2_count >= DEBOUNCE_MAX) {
            sw2_state = sw2_raw;
            sw2_count = 0;
            
            // Detect falling edge (pressed) for start
            if (sw2_state == 0 && sw2_prev_state == 1) {
                // SW2 was just pressed
                pending_event = SW_EVENT_START;
            }
            sw2_prev_state = sw2_state;
        }
    }
}


uint8_t Switch_GetEvent(void) {    // returns event, stores, then clears
    uint8_t event = pending_event;
    pending_event = SW_EVENT_NONE;
    return event;
}

// check if sw1 or sw2 is pressed
uint8_t Switch_IsStartPressed(void) {
    return (sw2_state == 0) ? 1 : 0;
}

uint8_t Switch_IsFirePressed(void) {
    return (sw1_state == 0) ? 1 : 0;
}
