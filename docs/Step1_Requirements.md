# Step 1 – Requirements & Constraints
## Overview
Design and implement a Space Invaders-style game on an embedded
system using the TM4C123 LaunchPad platform. The project integrates multiple embedded
concepts including ADC, interrupts, timers, DAC circuit, speaker and audio amplifier, and
LCD interfacing

The final system will feature a fully playable game with user input, animated graphics, and
sound output.

## Functional Requirements

**Initial State:**
- System starts in an inactive state displaying the start screen
- No gameplay should be happening at this point ( no enemy or shooting )
  
**Game Screen States:**
- Start Screen: Display title, instructions, and wait for SW2 press to begin
- Main Game Screen: Display game and score during active gameplay
- Game Over Screen: Display final score and option to restart via SW2
- Score increments by 1 for each enemy eliminated by bullet

**Input Handling:**
- SW2 used to start or reset the game
- SW1 used to fire bullets, executed after the release of the switch
- Onboard LEDs indicate game state (e.g. active gameplay, game over)
- A new bullet may only fire after SW1 is released and pressed again; holding SW1 does not auto-fire

**Visual Sprites:**
- Minimum of three different enemy designs
- One spaceship
- One bullet
- One explosion animation

**Spaceship Behavior:**
- Spaceship moves horizontally within x = 0 to 83 (full LCD width), controlled by potentiometer ADC input
- ADC sampled each timer tick (0.1s) to update spaceship horizontal position

**Bullet Behavior:**
- Fired from the top-center of the spaceship
- Moves upward at 1 pixel per 0.1 seconds
- Disappears on enemy collision or upon reaching the top of the screen

**Enemy Behavior:**
- Enemies move left to right at 1 pixel per 0.1 seconds
- An enemy is eliminated when hit by a bullet or when it reaches the right edge of the screen
- Enemies spawn at the left edge of the screen at the start of each game
- Explosion animation renders for exactly 1 timer tick (0.1s) in place of hit enemy before being cleared
- Total enemy count per game: 5 enemies

**Sound Requirements:**
- Shooting sound effect on bullet fire
- Enemy hit sound effect on collision
- Background game music (optional/extra credit)

## Constraints

**Hardware Constraints:**
- Target platform: TM4C123GH6PM LaunchPad.
- Display: Nokia 5110 LCD connected via SSI.
- Input: 
  - Onboard potentiometer through ADC (PE0 or equivalent, 12-bit resolution)
  - SW1 for fire control (GPIO with debouncing)
  - SW2 for start/pause (GPIO with debouncing)
- Audio: 
  - DAC: 4-bit R-2R ladder DAC for sound generation
  - Speaker: passive buzzer or 8Ω speaker driven via LM386
  - Audio amplifier: LM386 or equivalent (low-noise single-supply audio amplifier) for speaker driving
- Port Pin Usage: ~12 GPIO pins total
  - LCD (SSI): 5 pins (CLK, MOSI, CS, DC, RST)
  - Input: 3 pins (ADC input, SW1, SW2)
  - Audio: 4 pins (DAC output bits)
- Use only the available LaunchPad pins and peripherals

**Design Constraints:**
- Use of ADC0 SS2 and ADC0 SS3 are not allowed
- Use of SSI0 is not allowed for LCD communication
- Only 0 or 1 bullet may exist on screen at any given time
- Game Over screen must display for exactly 3 seconds before returning to Start
- Collision detection must be implemented for bullet-enemy interactions

**Timing Constraints:**
- Generate a system clock in the range of 16 MHz to 80 MHz via PLL 
- Generate a 10 Hz hardware timer interrupt for:
	- 3 seconds of game end timing
	- 0.1 seconds of screen update rate


## AI Verification Summary

**Requirements & Constraints Verified with AI:**
- Hardware specifications (DAC 4-bit R-2R ladder, LM386 amplifier, speaker type)
- LCD communication protocol (SSI, 5-pin configuration)
- ADC sampling requirements and input specifications

**Clarifications & Refinements Made:**
- Confirmed TM4C123GH6PM pin availability for LCD, audio, and input peripherals
- Verified DAC/audio amplifier compatibility for 3.3V system
- Corrected DAC specification from 8-bit to 4-bit R-2R per project specs

**Team Review & Validation:**
- All AI-suggested specifications have been reviewed by the team
- No unverified requirements were incorporated
- Constraints align with project scope and available resources
