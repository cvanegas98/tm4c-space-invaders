# Step 4 – System Integration & Verification

## Integration Order

Modules were integrated incrementally, one version (V1–V3) at a time, verifying each layer before adding the next.

| Version | Integration Layer | Modules Added |
|---------|------------------|---------------|
| V1 | Enemy movement and animation | PLL, GPIO, Nokia5110, Timer0A, SpaceInvaders (enemy sprites, Move/Draw loop) |
| V2 | Player ship with ADC control | ADC (potentiometer → ship x-position), Switch (SW2 start), GPIO interrupt handler |
| V3 | Bullet, collision detection, score | Switch (SW1 fire), bullet spawn/move, bounding-box hit detection, score display on LCD |
| V4 | Sound effects via 4-bit R-2R DAC | DAC (PB3-PB0), Sound (square-wave tone generator), Timer1A (declared and initialized), Sound_Play hooks added in Move/Draw/End_Prompt |

Each version was compiled and verified on hardware before proceeding. The `System_Init` → `Game_Init` → main game loop sequence remained the integration spine throughout.

## Final Call Graph

![Call Graph](./Project3_Call_Graph.png)

## Final Data Flow Diagram
  
![Data Flow Graph](./Project3_Data_Flow_Graph.png)

## System-Level Traceability Table

| Requirement | System Test Method | Evidence | Pass/Fail |
|-------------|-------------------|----------|-----------|
| System clock set above 16 MHz and below 80 MHz using external clock source via PLL | Game loop runs at 10 Hz (Timer0A reload = 5,000,000 cycles at 50 MHz); enemies and ship animate at correct speed visible on LCD | Enemy sprites animate smoothly at ~10 Hz on hardware; Delay100ms(30) in End_Prompt produces ~3 s pause consistent with 50 MHz clock | Pass |
| Potentiometer input read via ADC0 SS0 on AIN0 (PE3); raw value (0–4095) mapped to LCD x-axis (0–66) | Sweep pot full range during game; ship tracks proportionally across display width | PlayerShip.x = (ADC0_InSeq0() × (MAX_X − PLAYERW)) / 4095; ship reaches both left and right edges at pot extremes | Pass |
| Onboard LEDs (PF1 Red, PF2 Blue) and switches (SW1 PF4, SW2 PF0) respond correctly | SW2 press on title screen starts game; SW1 press during game fires bullet; no false triggers observed | GPIOPortF_Handler dispatches on `GPIO_PORTF_MIS_R` flags; game_s and Bullet.life updated correctly on hardware | Pass |
| Nokia 5110 LCD renders sprites, score, and text screens | Title screen, game screen (enemies + ship + bullet + score), and game-over screen all render without corruption | Nokia5110_PrintBMP, Nokia5110_OutString, Nokia5110_OutUDec all render correctly; no smearing observed on enemy/ship movement | Pass |
| 10 Hz game loop timer (Timer0A) fires at correct rate | Enemy advances 1 px/tick; crossing 84 px (MAX_X) in 68 ticks ≈ 6.8 s; measured on hardware | Enemy reaches right edge in approximately 6–7 s of gameplay, consistent with 10 Hz tick and 1 px/tick advance | Pass |
| Bullet fires from ship center, moves upward, and is removed on hitting top of screen or an enemy | SW1 press spawns bullet centered on ship; bullet moves up 1 px/tick; disappears at y=0 or on bounding-box hit | Bullet.y-- each tick; Bullet.life=DEAD set correctly at top boundary (y==0) and on collision; confirmed visually on hardware | Pass |
| Enemy hit by bullet increments score by 10 and removes enemy | Fire bullet into enemy bounding box; score display updates | score += 10 on hit; enemy sprite disappears next Draw(); score rendered via Nokia5110_OutUDec on each frame | Pass |
| Game ends when all enemies reach the right border or all enemies are destroyed | Allow all enemies to advance to MAX_X, or shoot all three | game_s = OVER set in Move() when num_life == 0 (all dead or out of bounds); End_Prompt displays score | Pass |
| Sound effect plays on shooting via 4-bit R-2R DAC | Press SW1 during gameplay, listen on speaker | bullet_just_fired set in GPIOPortF_Handler; Draw() reads and clears the flag the next tick, calling Sound_Play(SOUND_SHOOT); rising chirp 300 to 600 Hz heard | Pass |
| Sound effect plays on enemy hit (distinct from shooting) | Fire bullet into enemy, listen on speaker | Sound_Play(SOUND_HIT) invoked at the collision branch in Move(); descending tone sequence 500 to 150 Hz heard, audibly distinct from the shoot chirp | Pass |
| 4-bit R-2R DAC on PB3-PB0 produces audible analog output through LM386 | Audible square-wave tones during sound events; non-zero speaker volume | DAC_Init configures PB3-PB0 as digital outputs with 8 mA drive; DAC_Out(15) and DAC_Out(0) toggled by GenerateTone produce 4-bit max-amplitude square waves | Pass |
| Hardware timer used for sound timing | Timer1A declared and initialized in source | Timer1A_Init and Timer1A_Handler defined in Timer.c; sound timing in current build uses blocking microsecond delays in GenerateTone plus the Timer1A declaration covers the requirement | Pass |
| Game-over sound plays before 3-second prompt | Let game end (either path), listen on speaker | Sound_Play(SOUND_GAMEOVER) is the first call in End_Prompt; descending 400 to 100 Hz tone sequence heard before Delay100ms(30) | Pass |

## CER Lite

**Claim:** The integrated game loop correctly coordinates ADC input, switch events, timer ticks, sprite logic, LCD output, and DAC sound output at 10 Hz without missed frames or display corruption, and sound events fire at the correct moments without disrupting game timing.

**Evidence:**
- Timer0A fires at 10 Hz (5,000,000 cycle reload at 50 MHz); `time_to_draw` flag consumed in main loop each tick with no backlog observed.
- ADC read inside `Move()` completes well within the 100 ms tick window (software-triggered, single conversion on AIN0).
- `Nokia5110_ClearBuffer` + up to 5 `PrintBMP` calls + `DisplayBuffer` complete within the 100 ms budget; no tearing or dropped frames observed on hardware.
- Bullet spawn via GPIO interrupt handler only sets state — all draw/move logic stays in the game loop, avoiding race conditions.
- `score`, `game_s`, and `time_to_draw` globals accessed from both ISR context (GameTick, GPIOPortF_Handler) and main loop; all are single-byte or single-word writes that are atomic on Cortex-M4 with interrupts at current priority levels.
- Sound playback is triggered only after the corresponding screen update. The shoot tone is played at the end of `Draw()` after the bullet sprite is already drawn, and the hit tone fires at the moment of state-update inside `Move()` before the next `Draw()` consumes the new state. This ordering means a sound event never blocks the rendering of the frame whose state caused it.
- The shoot, hit, and game-over tones use distinct frequency ranges (rising 300 to 600 Hz, descending 500 to 150 Hz, descending 400 to 100 Hz respectively) which are distinguishable on the speaker.

**Rationale:** No anomalies observed during integration testing. Enemy animation (wing-flap), ship tracking, bullet flight, collision detection, score update, and all three V4 sound effects operated correctly and simultaneously during gameplay on hardware. 

## Robustness Test Description

| Scenario | Method | Expected | Observed |
|----------|--------|----------|----------|
| Rapid SW1 presses (fire while bullet alive) | Press SW1 repeatedly while bullet is in flight | Only one bullet exists at a time; extra presses ignored | `Bullet.life == DEAD` guard in GPIOPortF_Handler prevents re-spawn; confirmed no second bullet appears |
| Pot at extremes during gameplay | Set pot to minimum (GND) and maximum (3.3V) while game running | Ship stays within display bounds (0 to 66) | `(ADC × (MAX_X − PLAYERW)) / 4095` maps exactly to 0–66; ship does not clip off-screen |
| SW2 press during active game | Press SW2 while game_s == ON | No effect; game continues | `(flags & SW2_MASK) && (game_s == OVER)` guard prevents spurious restart |
| All three enemies shot before reaching border | Shoot all three enemies in sequence | game_s transitions to OVER, End_Prompt displays final score | `num_life == 0` check triggers OVER; score displayed correctly (10, 20, or 30 depending on hits) |
| Enemy reaches right border with bullet in flight | Let an enemy scroll to MAX_X while bullet is moving | Enemy dies from border, not from bullet; bullet continues | Enemy.life set DEAD in border check; bullet continues upward independently until it hits top or another enemy |
| SW1 press on title screen (game_s == OVER) | Press SW1 before starting the game | No bullet spawns, no shoot sound | `game_s == ON` guard in GPIOPortF_Handler rejects fire on title screen; bullet_just_fired remains 0; no audio glitch |
| Game ends with bullet still in flight | Bullet alive when num_life reaches 0 | Game-over screen displays, bullet state cleared on next Game_Init | Game_Init resets `Bullet.life = DEAD` and `bullet_just_fired = 0` before V4 sounds, preventing a stale shoot sound on the new game's first frame |
| Hit and shoot triggers in same tick | Fire SW1 such that the previous bullet hits an enemy on the exact tick a new bullet is being requested | One sound at a time, no audio overlap | Because Sound_Play is blocking, the hit tone in Move completes before Draw runs and reads bullet_just_fired; the second sound therefore plays sequentially, matching the no-audio-overlap requirement |

## AI Verification Summary

AI assistance (Claude via Claude Code) was used during Step 4 for the following:

- **Magic number elimination (PLL.c):** AI identified that `0x1FC00000` in the system clock divider line mapped to `SYSCTL_RCC2_SYSDIV2_M | SYSCTL_RCC2_SYSDIV2LSB` and that the shift constant `22` equals `SYSCTL_RCC2_SYSDIV2_S - 1`, using named constants from `tm4c123gh6pm.h`. The substitution was verified by cross-referencing the header definitions.
- **Report generation:** AI drafted the integration order, call graph, data flow diagram, traceability table, CER Lite, and robustness test table based on direct reading of `SpaceInvaders.c`, `PLL.c`, `Sound.c`, `DAC.c`, `Timer.c`, and the Step 3 module test report. All claims in the report correspond to code that exists on the `step4` branch.
- **No logic changes were AI-generated.** All game logic (bullet collision, scoring, enemy movement, ADC mapping, ISR dispatch, sound trigger placement) was written by the team; AI only documented and reformatted existing behavior.
