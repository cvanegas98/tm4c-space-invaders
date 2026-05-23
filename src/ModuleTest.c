// ModuleTest.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Module description:
//   ADC_TEST  - Reads potentiometer on AIN0 (PE3) via ADC0 SS0 and displays
//               the raw 12-bit result (0-4095) and the mapped x-position (0-83)
//               on the Nokia 5110 LCD. Sweep the pot end-to-end and verify
//               values span the full range.
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

// This starter file is created by Dr. Min He
// Runs on TM4C123
// April 7, 2026

// ******* Required Hardware I/O connections*******************
// Slide/rotary pot pin 1 connected to ground
// Slide/rotary pot pin 2 connected to AIN0 (PE3)
// Slide/rotary pot pin 3 connected to one side of the 1k resistor
// other side of the 1k resistor is connected to +3.3V

#include <stdint.h>
#include "ADC.h"
#include "DAC.h"
#include "PLL.h"
#include "Nokia5110.h"
#include "GPIO.h"
#include "Timer.h"
#include "Sound.h"
#include "Switch.h"

//#define ADC_TEST
//#define LCD_TEST
//#define DAC_TEST
//#define PLL_TEST
//#define GPIO_TEST
//#define TIMER_TEST
//#define SOUND_TEST
#define SWITCH_TEST

#define MAX_X_AXIS  83   // Nokia 5110 x-axis range: 0 to 83

// Global variables visible in debugger Watch Window
#ifdef ADC_TEST
uint16_t adc_value;   // raw 12-bit result from ADC0 SS0 (0-4095)
uint8_t  x_pos;       // potentiometer position mapped to LCD x-axis (0-83)
#endif

#ifdef DAC_TEST
uint8_t dac_value;    // last value written to the DAC (0-15)
#endif

#ifdef PLL_TEST
uint32_t pll_toggle_count;  // increments each LED toggle — watch window
volatile uint8_t pll_led_state;
    // 0 or 1 mirroring PF1 — use this in logic analyzer
#endif

#ifdef GPIO_TEST
uint8_t gpio_sw1;  // 0 = pressed, 1 = released — watch this in debugger
uint8_t gpio_sw2;  // 0 = pressed, 1 = released — watch this in debugger
#endif

#ifdef TIMER_TEST
uint32_t timer0_count;
uint32_t timer1_count;
#endif

#ifdef SOUND_TEST
uint8_t sound_test_state;  // current sound being tested (0-4)
uint8_t sound_is_playing;  // flag showing if sound is currently playing
#endif

#ifdef SWITCH_TEST
uint8_t  sw_last_event;    // last event returned by Switch_GetEvent (0/1=start/2=fire)
uint32_t sw_fire_count;    // SW_EVENT_FIRE count (increments on SW1 *release*)
uint32_t sw_start_count;   // SW_EVENT_START count (increments on SW2 *press*)
uint8_t  sw1_pressed;      // debounced: 1 = SW1 held, 0 = released
uint8_t  sw2_pressed;      // debounced: 1 = SW2 held, 0 = released
#endif

// Function prototypes
void System_Init(void);
void Delay100ms(uint32_t count);
extern void EnableInterrupts(void);
extern void DisableInterrupts(void);

// Module test function prototypes
#ifdef ADC_TEST
void ADC_Test(void);
#endif

#ifdef LCD_TEST
void LCD_Test(void);
#endif

#ifdef DAC_TEST
void DAC_Test(void);
#endif

#ifdef PLL_TEST
void PLL_Test(void);
#endif

#ifdef GPIO_TEST
void GPIO_Test(void);
#endif

#ifdef TIMER_TEST
void Timer0A_Task(void);
void Timer1A_Task(void);
void Timer_Test(void);
#endif

#ifdef SOUND_TEST
void Sound_Test(void);
#endif

#ifdef SWITCH_TEST
void Switch_Task(void);    // Timer0A ISR: ticks Switch_Handler() every 10 ms
void Switch_Test(void);
#endif

// Full-screen stripe pattern for DrawFullImage test: alternating solid/blank columns.
static const uint8_t Stripes[504] = {
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,  // bank 0
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,  // bank 1
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,  // bank 2
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,  // bank 3
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,  // bank 4
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,
  0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00   // bank 5
};

const uint8_t SmallEnemy30PointA[] = {
 0x42, 0x4D, 0xC6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x76, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x01, 0x00, 0x04, 0x00, 0x00, 0x00,
 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x80,
 0x00, 0x00, 0x00, 0x80, 0x80, 0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x80, 0x00, 0x00, 0x80, 0x80, 0x80, 0x00, 0xC0, 0xC0, 0xC0, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0xFF,
 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
 0x0F, 0x00, 0x00, 0xF0, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x0F, 0xF0, 0xF0, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
 0xFF, 0x0F, 0xF0, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00,
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF};

int main(void) {
  System_Init();

  while (1) {
    #ifdef ADC_TEST
    ADC_Test();
    #endif

    #ifdef LCD_TEST
    LCD_Test();
    #endif

    #ifdef DAC_TEST
    DAC_Test();
    #endif

    #ifdef PLL_TEST
    PLL_Test();
    #endif

    #ifdef GPIO_TEST
    GPIO_Test();
    #endif

    #ifdef TIMER_TEST
    Timer_Test();
    #endif

    #ifdef SOUND_TEST
    Sound_Test();
    #endif

    #ifdef SWITCH_TEST
    Switch_Test();
    #endif

    Delay100ms(1);   // ~100 ms between samples
  }
}

void System_Init(void) {
  PLL_Init();   // set system clock to 50 MHz

  #ifdef ADC_TEST
  ADC0_InitSWTriggerSeq0_Ch0();
  Nokia5110_Init();
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"ADC Test");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutString((uint8_t *)"Raw:");
  Nokia5110_SetCursor(0, 2);
  Nokia5110_OutString((uint8_t *)"X:");
  #endif

  #ifdef LCD_TEST
  Nokia5110_Init();
  Nokia5110_Clear();
  #endif

  #ifdef DAC_TEST
  DAC_Init();
  Nokia5110_Init();
  Nokia5110_Clear();
  #endif

  #ifdef PLL_TEST
  GPIO_PortF_Init();
  pll_toggle_count = 0;
  #endif

  #ifdef GPIO_TEST
  GPIO_PortF_Init();
  #endif

  #ifdef TIMER_TEST
  DisableInterrupts();
  GPIO_PortF_Init();
  timer0_count = 0;
  timer1_count = 0;
  Timer0A_Init(Timer0A_Task, 5000000);
  Timer1A_Init(Timer1A_Task, 4545);
  Timer0A_Start();
  Timer1A_Start();
  EnableInterrupts();
  #endif

  #ifdef SOUND_TEST
  GPIO_PortF_Init();
  DisableInterrupts();
  Sound_Init();
  EnableInterrupts();
  Nokia5110_Init();
  Nokia5110_Clear();
  sound_test_state = 0;
  sound_is_playing = 0;
  #endif

  #ifdef SWITCH_TEST
  DisableInterrupts();
  GPIO_PortF_Init();
  Switch_Init();
  Nokia5110_Init();
  Nokia5110_Clear();
  sw_last_event  = SW_EVENT_NONE;
  sw_fire_count  = 0;
  sw_start_count = 0;
  sw1_pressed    = 0;
  sw2_pressed    = 0;
  // 100 Hz tick -> 10 ms cadence that Switch.c's DEBOUNCE_MAX assumes.
  Timer0A_Init(Switch_Task, 500000);
  Timer0A_Start();
  EnableInterrupts();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Switch Test");
  #endif

}

void Delay100ms(uint32_t count) {
  uint32_t time;
  while (count > 0) {
    time = 727240;  // 0.1 sec at 50 MHz
    while (time) {
      time--;
    }
    count--;
  }
}

// Module test function definitions

#ifdef PLL_TEST
void PLL_Test(void) {
  LED_RedToggle();
  pll_led_state = (GPIO_PORTF_DATA_R & LED_RED_MASK) ? 1 : 0;
  pll_toggle_count++;
  Delay100ms(5);
}
#endif

#ifdef GPIO_TEST
void GPIO_Test(void) {
  // Read switch states (active-low: 0 = pressed, 1 = released)
  gpio_sw1 = (GPIO_PORTF_DATA_R & SW1_MASK) ? 1 : 0;
  gpio_sw2 = (GPIO_PORTF_DATA_R & SW2_MASK) ? 1 : 0;

  // Blue LED mirrors SW1 (bullet fire): on while SW1 held, off when released
  if (gpio_sw1 == 0)
    LED_BlueOn();
  else
    LED_BlueOff();

  // Red LED mirrors SW2 (game start): on while SW2 held, off when released
  if (gpio_sw2 == 0)
    LED_RedOn();
  else
    LED_RedOff();
}
#endif

#ifdef ADC_TEST
void ADC_Test(void) {
  adc_value = ADC0_InSeq0();
  x_pos = (uint8_t)((adc_value * MAX_X_AXIS) / 4095);
  // Observe adc_value (0-4095) and x_pos (0-83) in the debugger Watch Window
}
#endif

#ifdef LCD_TEST

void LCD_Test(void) {

  // Test 1: Nokia5110_Clear
  // Screen fills with junk from previous test, then goes blank.
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Test 1:Clear");
  Delay100ms(20);
  Nokia5110_Clear();
  Delay100ms(20);  // blank screen for 2 s

  // Test 2: Nokia5110_OutChar
  // Row 0 shows label while row 1 shows three characters: A B C
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Test 2:Char");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutChar('A');
  Nokia5110_OutChar(' ');
  Nokia5110_OutChar('B');
  Nokia5110_OutChar(' ');
  Nokia5110_OutChar('C');
  Delay100ms(20);

  // Test 3: Nokia5110_OutString
  // Row 0 shows label while row 1 shows "Hello CSULB!"
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Test 3:Str");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutString((uint8_t *)"Hello CSULB!");
  Delay100ms(20);

  // Test 4: Nokia5110_OutUDec 
  // Row 0 shows label while rows 1-4 show right-justified 5-digit fields:
  // "    0"  "   42"  " 9999"  "65535"
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Test 4:UDec");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutUDec(0);
  Nokia5110_SetCursor(0, 2);
  Nokia5110_OutUDec(42);
  Nokia5110_SetCursor(0, 3);
  Nokia5110_OutUDec(9999);
  Nokia5110_SetCursor(0, 4);
  Nokia5110_OutUDec(65535);
  Delay100ms(20);

  // Test 5: Nokia5110_SetCursor
  // Shows "TL" at top-left, "BR" at bottom-right, "MID" near center
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"TL");          // top-left
  Nokia5110_SetCursor(10, 5);
  Nokia5110_OutString((uint8_t *)"BR");           // bottom-right (cols 10-11, row 5)
  Nokia5110_SetCursor(4, 2);
  Nokia5110_OutString((uint8_t *)"MID");          // center
  Delay100ms(20);

  // Test 6: Nokia5110_DrawFullImage
  // The entire screen is covered with alternating vertical stripes
  Nokia5110_DrawFullImage(Stripes);
  Delay100ms(20);

  // Test 7: Nokia5110_ClearBuffer + Nokia5110_PrintBMP + Nokia5110_DisplayBuffer
  // Shows a blank screen with the space-invader enemy sprite drawn near center
  Nokia5110_ClearBuffer();
  Nokia5110_PrintBMP(34, 19, SmallEnemy30PointA, 0);  // 16x10 sprite, centered ~(34,19)
  Nokia5110_DisplayBuffer();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Test 7:BMP");
  Delay100ms(20);
}
#endif

#ifdef DAC_TEST

void DAC_Test(void) {
  uint8_t i;
  uint32_t t, d;

  // Test 1: Staircase 0-15. 
  // dac_value will show a stepped ramp rising from 0 to 15, one step per 100 ms.
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"DAC Staircase");
  for(i = 0; i <= 15; i = i + 1){
    dac_value = i;
    DAC_Out(dac_value);
    Nokia5110_SetCursor(0, 1);
    Nokia5110_OutUDec(i);
    Delay100ms(1);               // hold each step 100 ms
  }
  dac_value = 0;
  DAC_Out(0);

  // Test 2: ~440 Hz square wave for 2 seconds
  // dac_value will alternate between 0 and 15 at 440 Hz.
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"DAC 440Hz");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutString((uint8_t *)"Listen...");
  for(t = 0; t < 880; t = t + 1){   // 880 half-cycles = ~2 s at 440 Hz
    dac_value = (t & 1) ? 0x0F : 0x00;
    DAC_Out(dac_value);              // alternate full-scale and zero
    d = 8000;                        // ~1.1 ms half-period at 50 MHz
    while(d){ d = d - 1; }
  }
  dac_value = 0;
  DAC_Out(0);
  Delay100ms(10);                    // 1 s gap before loop repeats
}
#endif

#ifdef TIMER_TEST

void Timer0A_Task(void) {
  LED_BlueToggle();
  timer0_count++;
}

void Timer1A_Task(void) {
  LED_RedToggle();
  timer1_count++;
}

void Timer_Test(void) {
}

#endif

#ifdef SOUND_TEST

// Sound_Test: Play all 5 sound effects sequentially
// LEDs provide visual feedback:
//   RED LED = active indicator (all sounds)
//   BLUE LED = toggles to show samples being generated
void Sound_Test(void) {
  static uint32_t frame_count = 0;
  
  frame_count++;
  
  // Display current sound state
  Nokia5110_Clear();
  Nokia5110_SetCursor(0, 0);
  Nokia5110_OutString((uint8_t *)"Sound Test");
  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutString((uint8_t *)"Sound:");
  
  Nokia5110_SetCursor(0, 2);
  Nokia5110_OutString((uint8_t *)"Playing:");
  
  // Check if sound is currently playing
  sound_is_playing = Sound_IsPlaying();
  
  // Each sound plays for ~1 second, then we pause 0.5 sec before next sound
  if (sound_is_playing == 0) {
    // Sound finished, determine what to play next
    if (frame_count < 10) {
      // Play SOUND_SHOOT (rising pitch)
      Sound_Play(SOUND_SHOOT);
      Nokia5110_SetCursor(0, 1);
      Nokia5110_OutString((uint8_t *)"Shoot");
    } else if (frame_count < 20) {
      // Play SOUND_HIT (falling pitch)
      Sound_Play(SOUND_HIT);
      Nokia5110_SetCursor(0, 1);
      Nokia5110_OutString((uint8_t *)"Hit");
    } else if (frame_count < 30) {
      // Play SOUND_EXPLOSION (rapid changes)
      Sound_Play(SOUND_EXPLOSION);
      Nokia5110_SetCursor(0, 1);
      Nokia5110_OutString((uint8_t *)"Explosion");
    } else if (frame_count < 40) {
      // Play SOUND_START (up-down sweep)
      Sound_Play(SOUND_START);
      Nokia5110_SetCursor(0, 1);
      Nokia5110_OutString((uint8_t *)"Start");
    } else if (frame_count < 50) {
      // Play SOUND_GAMEOVER (descending)
      Sound_Play(SOUND_GAMEOVER);
      Nokia5110_SetCursor(0, 1);
      Nokia5110_OutString((uint8_t *)"GameOver");
    } else {
      // Loop back to beginning
      frame_count = 0;
    }
  }
  
  // Show if playing
  Nokia5110_SetCursor(0, 3);
  if (sound_is_playing) {
    Nokia5110_OutString((uint8_t *)"Yes");
    LED_RedOn();      // RED = sound active
  } else {
    Nokia5110_OutString((uint8_t *)"No");
    LED_RedOff();     // RED = idle
  }
  
  // Display frame counter for timing reference
  Nokia5110_SetCursor(0, 4);
  Nokia5110_OutString((uint8_t *)"Frame:");
  Nokia5110_SetCursor(6, 4);
  Nokia5110_OutUDec(frame_count);

}

#endif

#ifdef SWITCH_TEST

// Switch_Test: Drives Switch module verification.
//   - Timer0A @ 100 Hz calls Switch_Task() -> Switch_Handler() for debouncing.
//   - SW1 release -> SW_EVENT_FIRE  -> Blue LED toggles, sw_fire_count++
//   - SW2 press   -> SW_EVENT_START -> Red  LED toggles, sw_start_count++
// Holding SW1 must NOT generate repeated FIRE events (fire-on-release only),
// which matches the Step 1 requirement.
void Switch_Task(void) {
  Switch_Handler();
}

void Switch_Test(void) {
  uint8_t event;

  sw1_pressed = Switch_IsFirePressed();
  sw2_pressed = Switch_IsStartPressed();

  event = Switch_GetEvent();
  if (event != SW_EVENT_NONE) {
    sw_last_event = event;
    if (event == SW_EVENT_FIRE) {
      sw_fire_count++;
      LED_BlueToggle();
    } else if (event == SW_EVENT_START) {
      sw_start_count++;
      LED_RedToggle();
    }
  }

  Nokia5110_SetCursor(0, 1);
  Nokia5110_OutString((uint8_t *)"Fire :");
  Nokia5110_SetCursor(6, 1);
  Nokia5110_OutUDec(sw_fire_count);

  Nokia5110_SetCursor(0, 2);
  Nokia5110_OutString((uint8_t *)"Start:");
  Nokia5110_SetCursor(6, 2);
  Nokia5110_OutUDec(sw_start_count);

  Nokia5110_SetCursor(0, 3);
  Nokia5110_OutString((uint8_t *)"SW1  :");
  Nokia5110_SetCursor(6, 3);
  Nokia5110_OutUDec(sw1_pressed);

  Nokia5110_SetCursor(0, 4);
  Nokia5110_OutString((uint8_t *)"SW2  :");
  Nokia5110_SetCursor(6, 4);
  Nokia5110_OutUDec(sw2_pressed);

  Nokia5110_SetCursor(0, 5);
  Nokia5110_OutString((uint8_t *)"Evt  :");
  Nokia5110_SetCursor(6, 5);
  Nokia5110_OutUDec(sw_last_event);
}

#endif
