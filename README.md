# TM4C Space Invaders

A playable Space Invaders game built in bare-metal **C** on a TI **TM4C123**
LaunchPad. A potentiometer moves the ship, the action renders on a Nokia 5110 LCD,
and sound effects play through a 4-bit R-2R DAC into an LM386 amplifier and speaker.
The game ties together ADC, GPIO, timers, a DAC audio path, and SPI display
interfacing into one real-time system.

![Platform](https://img.shields.io/badge/MCU-TM4C123GH6PM%20(Cortex--M4)-blue)
![Language](https://img.shields.io/badge/Language-C%20(bare--metal)-orange)
![Peripherals](https://img.shields.io/badge/Peripherals-ADC%20%7C%20DAC%20%7C%20SPI%20%7C%20Timers-green)
![Display](https://img.shields.io/badge/Display-Nokia%205110%20(SPI)-informational)
![License](https://img.shields.io/badge/License-MIT-yellow)

> Originally built as a team project for **CECS 347 - Embedded Systems II** at
> California State University, Long Beach. See [My Contributions](#my-contributions)
> and [Team](#team) for who did what.

---

## Demo

**Full gameplay** (start screen, moving the ship, firing, hits, explosions, scoring, game over):

<video src="https://github.com/cvanegas98/tm4c-space-invaders/raw/main/docs/media/demo.mp4" controls width="640"></video>

**Sound subsystem** (DAC audio effects through the LM386 amplifier and speaker):

<video src="https://github.com/cvanegas98/tm4c-space-invaders/raw/main/docs/media/sound-demo.mp4" controls width="640"></video>

> If the embedded players don't load in your viewer, download the clips directly:
> [demo.mp4](docs/media/demo.mp4) and [sound-demo.mp4](docs/media/sound-demo.mp4).

---

## Overview

The game runs off a single **10 Hz hardware timer** interrupt (one tick every
0.1 s). On each tick the firmware samples the potentiometer through the ADC to set
the ship's horizontal position, advances bullets and enemies by one pixel, checks
for bullet/enemy collisions, updates the score, and redraws the Nokia 5110 LCD.
The same 10 Hz timebase counts out the fixed 3-second game-over screen.

Game state flows through three screens:

1. **Start screen:** title and instructions. Press **SW2** to begin.
2. **Main game:** move the ship with the potentiometer, press **SW1** to fire.
   Score goes up by one for each enemy destroyed.
3. **Game over:** shows the final score for exactly 3 seconds, then returns to
   the start screen.

## Gameplay Rules

- **Ship:** moves horizontally across the full 84-pixel LCD width, driven by the
  12-bit ADC reading of the potentiometer.
- **Firing:** SW1 fires a bullet *on release*, not on press, so holding the button
  does not auto-fire. Only **one bullet** may exist on screen at a time.
- **Bullet:** travels up one pixel per tick and disappears on an enemy hit or at
  the top edge.
- **Enemies:** move across the screen one pixel per tick; an enemy is removed when
  hit by a bullet or when it reaches the edge. An explosion animation shows for one
  tick where the enemy was.
- **Audio:** distinct sound effects for shooting, enemy hit, explosion, game start,
  and game over.

## Key Features

- **Real-time game loop** paced by a single 10 Hz timer interrupt for deterministic
  motion and timing.
- **DAC sound engine** (`DAC.c` + `Sound.c`): a 4-bit R-2R ladder DAC plays sampled
  effects (shoot / hit / explosion / start / game over) selected through a small
  sound API and clocked out by a timer handler.
- **Nokia 5110 LCD driver** (`Nokia5110.c`) over SPI, with sprite drawing for the
  ship, enemies, bullet, and explosion.
- **Potentiometer control** via 12-bit ADC sampled every tick.
- **Edge-detected firing** on SW1 release with debouncing, enforcing the one-bullet
  rule.
- **`ModuleTest.c` harness** for bringing up the LCD, ADC, DAC/sound, and timers
  independently before assembling the full game.

## Hardware Used

| Component | Part | Interface | Notes |
|-----------|------|-----------|-------|
| MCU board | TI **TM4C123GH6PM** LaunchPad | N/A | Cortex-M4F, PLL clock via PLL.c |
| Display | **Nokia 5110** (PCD8544) LCD | SPI (SSI, 5-pin: CLK, MOSI, CS, DC, RST) | 84x48 monochrome |
| Player input | Potentiometer | ADC, 12-bit | Sets ship X position |
| Buttons | On-board **SW1** (fire), **SW2** (start/reset) | GPIO, debounced | SW1 fires on release |
| Audio | 4-bit **R-2R ladder DAC** + **LM386** amp + speaker | 4 GPIO bits | Sound effects |
| Status | On-board RGB LED | GPIO | Indicates game state |

## Architecture

```
   10 Hz Timer IRQ (every 0.1 s)
            │
            ▼
   ┌─────────────────────────────────────────────────────────┐
   │                       game tick                           │
   │  read pot (ADC) ─► move ship                              │
   │  advance bullet + enemies ─► collision check ─► score     │
   │  trigger sound effects ─► redraw frame                    │
   └───┬───────────────┬───────────────┬──────────────┬───────┘
       ▼               ▼               ▼              ▼
   ADC (pot)     Nokia 5110 LCD    DAC + Sound     GPIO LEDs
                   (SPI)        (R-2R ► LM386 ► spkr)
       ▲                                              ▲
       │                                              │
   SW1 fire (on release) / SW2 start-reset (debounced GPIO)
```

## Repository Structure

```
tm4c-space-invaders/
├── src/
│   ├── MovingInvaders.c          # Full game engine: gameplay, collisions, score, audio
│   ├── SpaceInvaders.c           # Earlier V1 engine (enemy movement/animation), kept for reference
│   ├── ModuleTest.c              # Per-peripheral bring-up tests
│   ├── drivers/
│   │   ├── Nokia5110.c/.h        #   PCD8544 LCD over SPI + sprite drawing
│   │   ├── DAC.c/.h              #   4-bit R-2R ladder DAC output
│   │   ├── ADC.c/.h              #   12-bit potentiometer sampling
│   │   ├── Timer.c/.h            #   10 Hz game tick + sound timing
│   │   ├── GPIO.c/.h             #   Buttons / LEDs
│   │   ├── PLL.c/.h              #   System clock
│   │   └── tm4c123gh6pm.h        #   TI register definitions
│   ├── modules/
│   │   ├── Sound.c/.h            #   Sound effect engine (shoot/hit/explosion/start/over)
│   │   └── Switch.c/.h           #   Debounced SW1/SW2 input
│   └── startup.s                 # Vector table / reset handler
├── docs/
│   ├── Step1_Requirements.md
│   ├── Step2_System_Design.md            # Pin map, two design solutions
│   ├── Step3_Module_Test_Report.md
│   ├── Step4_System_Integration_Report.md
│   ├── Project3_Call_Graph.png
│   ├── Project3_Data_Flow_Graph.png
│   ├── reports/
│   │   ├── Final-Report.pdf              # Submitted final project report
│   │   └── Final-Report.md               # Markdown version of the report
│   └── media/                            # Demo clips used in this README
├── keil/                                 # Keil uVision project files
├── LICENSE
└── README.md
```

## Build & Run

**Requirements:** Keil uVision (MDK-ARM) with the TM4C123 device pack, a TM4C123
LaunchPad, a Nokia 5110 LCD, a potentiometer, and the R-2R DAC + LM386 + speaker
audio circuit.

1. **Open the Keil project** in `keil/` (or create a new project for device
   `TM4C123GH6PM` and add the files under `src/`).
2. **Pick one entry point.** `src/` ships with more than one `main()`:
   **`MovingInvaders.c`** is the complete game and should be in the build target;
   exclude `SpaceInvaders.c` (the earlier V1) and `ModuleTest.c` (the test harness)
   from the target, or add them only when you want to run them instead.
3. **Wire the hardware** per the pin map in
   [`docs/Step2_System_Design.md`](docs/Step2_System_Design.md): Nokia 5110 on the
   SPI pins, potentiometer on the ADC input, SW1/SW2 on GPIO, and the 4 DAC bits to
   the R-2R ladder feeding the LM386 and speaker.
4. **Build and flash** to the LaunchPad.
5. **Play:** press **SW2** to start, move the ship with the potentiometer, and
   press **SW1** to fire.

## Results & Limitations

- **Working:** full playable game with moving enemies, single-bullet firing,
  collision detection, scoring, explosion animation, sound effects, and the timed
  game-over screen (see the demo clips and
  [`docs/Step4_System_Integration_Report.md`](docs/Step4_System_Integration_Report.md)).
- **Single bullet by design:** only one bullet exists at a time, per the project spec.
- **4-bit audio:** the R-2R DAC is 4-bit, so effects are intentionally lo-fi
  (fitting for the arcade theme) rather than high-fidelity audio.
- **Two engine files:** an earlier `SpaceInvaders.c` (V1) is kept in the repo for
  reference; the shipping game is `MovingInvaders.c`. Only one can be in the build
  target at a time.

## My Contributions

This was a 4-person Team 5 project. My specific contributions (**Christian Vanegas**):

- **Audio path:** wrote the `DAC` driver (4-bit R-2R output) and the `Sound` engine
  that plays the shoot / hit / explosion / start / game-over effects.
- **Display:** worked on the `Nokia5110` LCD driver and the SPI display path.
- **Timing:** implemented the `Timer` module used for the 10 Hz game tick and sound
  playback timing.
- **Testing:** contributed the LCD and audio bring-up tests in `ModuleTest.c`.

## Team

CECS 347 Project 3, Team 5 ("i2c-you-later"), CSU Long Beach (Spring 2026):

- **Christian Vanegas:** DAC/sound engine, Nokia 5110 LCD path, game-tick timer, tests.
- **Nathan Sarkozy**
- **Ansel Bratawira**
- **Isaiah Lewis**

## Acknowledgments

The Nokia 5110 LCD driver and the Space Invaders starter framework are based on the
example code from Jonathan Valvano's *Embedded Systems* textbooks (UT Austin), which
is the standard reference used in CECS 347. Game and sound assets follow the classic
Space Invaders design.

## License

Released under the [MIT License](LICENSE).
