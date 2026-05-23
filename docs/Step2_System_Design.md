# Step 2 – System Design & Module Planning

## Design Option A

### Hardware Plan

**Nokia 5110 LCD (SSI1 on Port D):**
- PD0: SSI1Clk (clock to LCD)
- PD3: SSI1Tx (data/MOSI to LCD DN pin)
- PD1: GPIO output, CE (chip enable, active low)
- PD6: GPIO output, DC (data/command select)
- PD7: GPIO output, RST (reset, active low)

**ADC (Potentiometer for Spaceship Movement):**
- Module: ADC0, Sample Sequencer 0 (SS0) 
- Input pin: PE3 (AIN0)
- ADC resolution: 12-bit, producing values from 0 to 4095 
- Software filtering: A simple FIR averaging filter will be applied to reduce potentiometer noise before scaling

**4-bit R-2R DAC (Sound Output):**
- Output pins: PB0, PB1, PB2, PB3 (4 GPIO outputs)
- External R-2R ladder: 10 kOhm and 5 kOhm resistors in standard 4-bit ladder configuration
- Audio output fed into LM386 amplifier driving speaker

**Switches (onboard):**
- PF4: SW1, edge-triggered interrupt (falling edge on press, rising on release), fires bullet on release
- PF0: SW2, edge-triggered interrupt, starts/resets game

**LEDs (onboard):**
- PF1: Red LED (game active indicator)
- PF2: Blue LED (bullet fired indicator)

### Software Feature Implementation Method

**Game State Machine:**

| State | Entry Condition | Exit Condition |
|-------|----------------|----------------|
| START_SCREEN | Power on or game reset | SW2 pressed |
| GAME_ACTIVE | SW2 pressed | All enemies eliminated |
| GAME_OVER | All enemies eliminated | 3 second timer expires |

**Game Loop:**
- Driven by 10 Hz hardware timer interrupt (Timer0)
- Each tick: read ADC, check flags, update game state, redraw LCD

**ADC & Spaceship Movement:**
- ADC0 SS0 samples PE3 each timer tick
- FIR averaging filter applied before scaling
- Scaled from 0–4095 to x = 0–83 for spaceship position

**Input Handling:**
- SW1 (PF4): falling edge sets press flag, rising edge sets fire flag
- SW2 (PF0): rising edge sets start/reset flag
- Flags checked and cleared at the start of each game loop tick

**Display:**
- LCD buffer cleared, all active sprites drawn, buffer pushed to SSI1 (Port D) each tick
- Explosion animation held for exactly 1 tick before clearing

**Sound:**
- Separate sound timer interrupt writes 4-bit waveform samples to PB0–PB3
- Distinct waveforms for shoot and enemy hit events

**LEDs:**
- PF1 Red LED: set high during active gameplay, cleared on game over
- PF2 Blue LED: flashes on bullet fire event

**Sprite Design**
- All sprites stored as const uint8_t arrays in Flash
- Each sprite is an 8x8 pixel bitmap (8 bytes)
- Rendered by writing bytes to LCD pixel buffer at (x, y) coordinates

## Design Option B

### Hardware Plan

**Nokia 5110 LCD (SSI2 on Port B):**
- PB4: SSI2Clk (clock to LCD)
- PB5: SSI2Tx (data/MOSI to LCD DN pin)
- PB6: GPIO output, CE (chip enable, active low)
- PB7: GPIO output, DC (data/command select)
- PA6: GPIO output, RST (reset, active low)

**ADC (Potentiometer for Spaceship Movement):**
- Module: ADC0, Sample Sequencer 1 (SS1) 
- Input pin: PE3 (AIN0)
- ADC resolution: 12-bit, producing values from 0 to 4095 

**4-bit R-2R DAC (Sound Output):**
- Output pins: PC4, PC5, PC6, PC7 (4 GPIO outputs)
- External R-2R ladder: 10 kOhm and 5 kOhm resistors in standard 4-bit ladder configuration
- Audio output fed into LM386 amplifier driving speaker

**Switches (onboard):**
- PF4: SW1, edge-triggered interrupt (falling edge on press, rising on release), fires bullet on release 
- PF0: SW2, edge-triggered interrupt, starts/resets game

**LEDs (onboard):**
- PF1: Red LED (game active / bullet hit (flash) indicator)
- PF2: Blue LED (game over indicator)

### Software Feature Implementation Method

**Game State Machine:**

| State | Entry Condition | Exit Condition |
|-------|----------------|----------------|
| START_SCREEN | Power on or game reset | SW2 pressed |
| GAME_ACTIVE | SW2 pressed | All enemies eliminated |
| GAME_OVER | All enemies eliminated | 3 second timer expires |

**Game Loop:**
- Driven by 10 Hz hardware timer interrupt (Timer0)
- Each tick: read ADC, check flags, update game state, redraw LCD

**ADC & Spaceship Movement:**
- ADC0 SS1 samples PE3 each timer tick
- Scaled from 0–4095 to x = 0–83 for spaceship position

**Input Handling:**
- SW1 (PF4): falling edge sets press flag, rising edge sets fire flag
- SW2 (PF0): rising edge sets start/reset flag
- Flags checked and cleared at the start of each game loop tick

**Display:**
- LCD buffer cleared, all active sprites drawn, buffer pushed to SSI2 (Port B) each tick
- Explosion animation held for exactly 1 tick before clearing

**Sound:**
- Separate sound timer interrupt writes 4-bit waveform samples to PC4–PC7
- Distinct waveforms for shoot and enemy hit events

**LEDs:**
- PF1 Red LED: flashes on enemy hit, set solid during active gameplay
- PF2 Blue LED: set high on game over screen, cleared on game reset

**Sprite Design**
- All sprites stored as const uint8_t arrays in Flash
- Each sprite is an 8x8 pixel bitmap (8 bytes)
- Rendered by writing bytes to LCD pixel buffer at (x, y) coordinates

## Selected Design

**Selected: Option A (SSI1 on Port D)**

**Comparison:**

| Factor | Option A (SSI1 on Port D) | Option B (SSI2 on Port B) |
|--------|--------------------------|--------------------------|
| LCD Port Isolation | All LCD signals on Port D | LCD signals split across Port B and Port A (RST on PA6) |
| ADC Sequencer | SS0 — highest priority, up to 8 samples | SS1 — medium priority, up to 4 samples |
| DAC Pin Safety | PB0–PB3 are clean GPIO with no conflicts | PC4–PC7 are safe but adjacent to JTAG pins (PC0–PC3) |
| Known Hardware Gotcha | PD7 requires NMI unlock sequence before GPIO use | No equivalent unlock required |

**Decision:**
Option A is chosen  for its cleaner peripheral isolation and higher priority ADC sequencer. All five LCD signals are kept within Port D, making wiring and debugging simple. ADC0 SS0 provides higher sampling priority and greater sample depth than SS1, which benefits potentiometer responsiveness. The only tradeoff is that PD7 requires an NMI unlock sequence before using it as a GPIO, which will be handled in the Nokia5110 initialization routine. Option B's LCD signals are split across two ports (Port B and Port A), and its ADC sequencer offers less depth, making Option A the stronger choice overall.

## Module Design & Assignment Table

| Module Name | Responsibility | Assigned Team Member |
|-------------|---------------|----------------------|
| PLL.c / PLL.h | System clock configuration at 50 MHz via PLL | Nathan S. |
| ADC.c / ADC.h | ADC0 SS0 initialization (PE3/AIN0) and sample read function | Nathan S. |
| Nokia5110.c / Nokia5110.h | SSI1 initialization, pixel buffer management, sprite rendering | Christian V. |
| GPIO.c / GPIO.h | LED output initialization and state control | Isaiah Lewis |
| Switch.c / Switch.h | Bullet firing and game start/reset | Ansel Bratawira |
| Timer.c / Timer.h | 10 Hz game timer interrupt, sound timing, 3-second game over countdown | Isaiah Lewis |
| DAC.c / DAC.h | 4-bit R-2R DAC initialization, GPIO output configuration for PB0–PB3, and raw 4-bit sample output function | Christian V. |
|  Sound.c / Sound.h | Waveform tables for shoot/hit effects, DAC output sequencing | Ansel Bratawira |
