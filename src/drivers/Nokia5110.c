// Nokia5110.c
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an
// embedded
// system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah
// Lewis

// Hardware (Option A) -- all signals on Port D:
// Nokia 5110    TM4C123 Pin   Notes
// Clk     --->  PD0           SSI1Clk, alt function 2
// CE      --->  PD1           GPIO output, active low (manual chip select, kept
// LOW) Din     --->  PD3           SSI1Tx,  alt function 2 D/C     --->  PD6
// GPIO output (0=command, 1=data) RST     --->  PD7           GPIO output,
// active low; NMI unlock required Vcc     --->  3.3V Gnd     --->  GND

#include "Nokia5110.h"
#include "tm4c123gh6pm.h"

// Port D base = 0x40007000; bit-band offset = mask << 2
#define CE (*((volatile uint32_t *)0x40007008)) // PD1
#define CE_LOW 0
#define CE_HIGH 0x02

#define DC (*((volatile uint32_t *)0x40007100)) // PD6
#define DC_COMMAND 0
#define DC_DATA 0x40

#define RESET (*((volatile uint32_t *)0x40007200)) // PD7
#define RESET_LOW 0
#define RESET_HIGH 0x80

// 504-byte frame buffer: 6 banks x 84 columns
// Screen[(y/8)*84 + x], bit (y%8) = pixel at (x,y)
static uint8_t Screen[504];

enum typeOfWrite { COMMAND, DATA };

static void lcdwrite(enum typeOfWrite type, uint8_t message) {
  if (type == COMMAND) {
    while ((SSI1_SR_R & SSI_SR_BSY) == SSI_SR_BSY) {
    }
    DC = DC_COMMAND;
    SSI1_DR_R = message;
    while ((SSI1_SR_R & SSI_SR_BSY) == SSI_SR_BSY) {
    }
  } else {
    while ((SSI1_SR_R & SSI_SR_TNF) == 0) {
    }
    DC = DC_DATA;
    SSI1_DR_R = message;
  }
}

void Nokia5110_Init(void) {
  volatile unsigned long delay;

  SYSCTL_RCGC1_R |= SYSCTL_RCGC1_SSI1;
  SYSCTL_RCGC2_R |= SYSCTL_RCGC2_GPIOD;
  delay = SYSCTL_RCGC2_R;

  // PD7 is NMI and commit-locked by default; must unlock before use
  GPIO_PORTD_LOCK_R = 0x4C4F434B;
  GPIO_PORTD_CR_R |= 0x80;

  GPIO_PORTD_DIR_R |= 0xC2;    // PD1,6,7 outputs
  GPIO_PORTD_AFSEL_R |= 0x09;  // SSI1 on PD0,3
  GPIO_PORTD_AFSEL_R &= ~0xC2; // GPIO on PD1,6,7
  GPIO_PORTD_DEN_R |= 0xCB;    // digital on PD0,1,3,6,7
  GPIO_PORTD_PCTL_R = (GPIO_PORTD_PCTL_R & ~0xFF00F0FF) | 0x00002002;
  GPIO_PORTD_AMSEL_R &= ~0xCB;

  CE = CE_LOW; // keep CE asserted (single device)

  SSI1_CR1_R &= ~SSI_CR1_SSE;
  SSI1_CR1_R &= ~SSI_CR1_MS; // master mode
  SSI1_CC_R = (SSI1_CC_R & ~SSI_CC_CS_M) + SSI_CC_CS_SYSPLL;
  SSI1_CPSR_R = (SSI1_CPSR_R & ~SSI_CPSR_CPSDVSR_M) + 16;
  SSI1_CR0_R &= ~(SSI_CR0_SCR_M | SSI_CR0_SPH | SSI_CR0_SPO);
  SSI1_CR0_R = (SSI1_CR0_R & ~SSI_CR0_FRF_M) + SSI_CR0_FRF_MOTO;
  SSI1_CR0_R = (SSI1_CR0_R & ~SSI_CR0_DSS_M) + SSI_CR0_DSS_8;
  SSI1_CR1_R |= SSI_CR1_SSE;

  RESET = RESET_LOW;
  for (delay = 0; delay < 10; delay = delay + 1) {
  }
  RESET = RESET_HIGH;

  lcdwrite(COMMAND, 0x21);     // extended instruction set
  lcdwrite(COMMAND, CONTRAST); // set Vop (contrast)
  lcdwrite(COMMAND, 0x04);     // temp coefficient
  lcdwrite(COMMAND, 0x14);     // bias mode 1:48
  lcdwrite(COMMAND, 0x20);     // basic instruction set
  lcdwrite(COMMAND, 0x0C);     // normal display mode
}

// Font table: 5-pixel-wide, 8-pixel-tall characters.
// Index 0 maps to ASCII 0x20 (space). Access with ASCII[ch - 0x20][col].
static const uint8_t ASCII[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00} // 20 (space)
    ,
    {0x00, 0x00, 0x5f, 0x00, 0x00} // 21 !
    ,
    {0x00, 0x07, 0x00, 0x07, 0x00} // 22 "
    ,
    {0x14, 0x7f, 0x14, 0x7f, 0x14} // 23 #
    ,
    {0x24, 0x2a, 0x7f, 0x2a, 0x12} // 24 $
    ,
    {0x23, 0x13, 0x08, 0x64, 0x62} // 25 %
    ,
    {0x36, 0x49, 0x55, 0x22, 0x50} // 26 &
    ,
    {0x00, 0x05, 0x03, 0x00, 0x00} // 27 '
    ,
    {0x00, 0x1c, 0x22, 0x41, 0x00} // 28 (
    ,
    {0x00, 0x41, 0x22, 0x1c, 0x00} // 29 )
    ,
    {0x14, 0x08, 0x3e, 0x08, 0x14} // 2a *
    ,
    {0x08, 0x08, 0x3e, 0x08, 0x08} // 2b +
    ,
    {0x00, 0x50, 0x30, 0x00, 0x00} // 2c ,
    ,
    {0x08, 0x08, 0x08, 0x08, 0x08} // 2d -
    ,
    {0x00, 0x60, 0x60, 0x00, 0x00} // 2e .
    ,
    {0x20, 0x10, 0x08, 0x04, 0x02} // 2f /
    ,
    {0x3e, 0x51, 0x49, 0x45, 0x3e} // 30 0
    ,
    {0x00, 0x42, 0x7f, 0x40, 0x00} // 31 1
    ,
    {0x42, 0x61, 0x51, 0x49, 0x46} // 32 2
    ,
    {0x21, 0x41, 0x45, 0x4b, 0x31} // 33 3
    ,
    {0x18, 0x14, 0x12, 0x7f, 0x10} // 34 4
    ,
    {0x27, 0x45, 0x45, 0x45, 0x39} // 35 5
    ,
    {0x3c, 0x4a, 0x49, 0x49, 0x30} // 36 6
    ,
    {0x01, 0x71, 0x09, 0x05, 0x03} // 37 7
    ,
    {0x36, 0x49, 0x49, 0x49, 0x36} // 38 8
    ,
    {0x06, 0x49, 0x49, 0x29, 0x1e} // 39 9
    ,
    {0x00, 0x36, 0x36, 0x00, 0x00} // 3a :
    ,
    {0x00, 0x56, 0x36, 0x00, 0x00} // 3b ;
    ,
    {0x08, 0x14, 0x22, 0x41, 0x00} // 3c <
    ,
    {0x14, 0x14, 0x14, 0x14, 0x14} // 3d =
    ,
    {0x00, 0x41, 0x22, 0x14, 0x08} // 3e >
    ,
    {0x02, 0x01, 0x51, 0x09, 0x06} // 3f ?
    ,
    {0x32, 0x49, 0x79, 0x41, 0x3e} // 40 @
    ,
    {0x7e, 0x11, 0x11, 0x11, 0x7e} // 41 A
    ,
    {0x7f, 0x49, 0x49, 0x49, 0x36} // 42 B
    ,
    {0x3e, 0x41, 0x41, 0x41, 0x22} // 43 C
    ,
    {0x7f, 0x41, 0x41, 0x22, 0x1c} // 44 D
    ,
    {0x7f, 0x49, 0x49, 0x49, 0x41} // 45 E
    ,
    {0x7f, 0x09, 0x09, 0x09, 0x01} // 46 F
    ,
    {0x3e, 0x41, 0x49, 0x49, 0x7a} // 47 G
    ,
    {0x7f, 0x08, 0x08, 0x08, 0x7f} // 48 H
    ,
    {0x00, 0x41, 0x7f, 0x41, 0x00} // 49 I
    ,
    {0x20, 0x40, 0x41, 0x3f, 0x01} // 4a J
    ,
    {0x7f, 0x08, 0x14, 0x22, 0x41} // 4b K
    ,
    {0x7f, 0x40, 0x40, 0x40, 0x40} // 4c L
    ,
    {0x7f, 0x02, 0x0c, 0x02, 0x7f} // 4d M
    ,
    {0x7f, 0x04, 0x08, 0x10, 0x7f} // 4e N
    ,
    {0x3e, 0x41, 0x41, 0x41, 0x3e} // 4f O
    ,
    {0x7f, 0x09, 0x09, 0x09, 0x06} // 50 P
    ,
    {0x3e, 0x41, 0x51, 0x21, 0x5e} // 51 Q
    ,
    {0x7f, 0x09, 0x19, 0x29, 0x46} // 52 R
    ,
    {0x46, 0x49, 0x49, 0x49, 0x31} // 53 S
    ,
    {0x01, 0x01, 0x7f, 0x01, 0x01} // 54 T
    ,
    {0x3f, 0x40, 0x40, 0x40, 0x3f} // 55 U
    ,
    {0x1f, 0x20, 0x40, 0x20, 0x1f} // 56 V
    ,
    {0x3f, 0x40, 0x38, 0x40, 0x3f} // 57 W
    ,
    {0x63, 0x14, 0x08, 0x14, 0x63} // 58 X
    ,
    {0x07, 0x08, 0x70, 0x08, 0x07} // 59 Y
    ,
    {0x61, 0x51, 0x49, 0x45, 0x43} // 5a Z
    ,
    {0x00, 0x7f, 0x41, 0x41, 0x00} // 5b [
    ,
    {0x02, 0x04, 0x08, 0x10, 0x20} // 5c '\'
    ,
    {0x00, 0x41, 0x41, 0x7f, 0x00} // 5d ]
    ,
    {0x04, 0x02, 0x01, 0x02, 0x04} // 5e ^
    ,
    {0x40, 0x40, 0x40, 0x40, 0x40} // 5f _
    ,
    {0x00, 0x01, 0x02, 0x04, 0x00} // 60 `
    ,
    {0x20, 0x54, 0x54, 0x54, 0x78} // 61 a
    ,
    {0x7f, 0x48, 0x44, 0x44, 0x38} // 62 b
    ,
    {0x38, 0x44, 0x44, 0x44, 0x20} // 63 c
    ,
    {0x38, 0x44, 0x44, 0x48, 0x7f} // 64 d
    ,
    {0x38, 0x54, 0x54, 0x54, 0x18} // 65 e
    ,
    {0x08, 0x7e, 0x09, 0x01, 0x02} // 66 f
    ,
    {0x0c, 0x52, 0x52, 0x52, 0x3e} // 67 g
    ,
    {0x7f, 0x08, 0x04, 0x04, 0x78} // 68 h
    ,
    {0x00, 0x44, 0x7d, 0x40, 0x00} // 69 i
    ,
    {0x20, 0x40, 0x44, 0x3d, 0x00} // 6a j
    ,
    {0x7f, 0x10, 0x28, 0x44, 0x00} // 6b k
    ,
    {0x00, 0x41, 0x7f, 0x40, 0x00} // 6c l
    ,
    {0x7c, 0x04, 0x18, 0x04, 0x78} // 6d m
    ,
    {0x7c, 0x08, 0x04, 0x04, 0x78} // 6e n
    ,
    {0x38, 0x44, 0x44, 0x44, 0x38} // 6f o
    ,
    {0x7c, 0x14, 0x14, 0x14, 0x08} // 70 p
    ,
    {0x08, 0x14, 0x14, 0x18, 0x7c} // 71 q
    ,
    {0x7c, 0x08, 0x04, 0x04, 0x08} // 72 r
    ,
    {0x48, 0x54, 0x54, 0x54, 0x20} // 73 s
    ,
    {0x04, 0x3f, 0x44, 0x40, 0x20} // 74 t
    ,
    {0x3c, 0x40, 0x40, 0x20, 0x7c} // 75 u
    ,
    {0x1c, 0x20, 0x40, 0x20, 0x1c} // 76 v
    ,
    {0x3c, 0x40, 0x30, 0x40, 0x3c} // 77 w
    ,
    {0x44, 0x28, 0x10, 0x28, 0x44} // 78 x
    ,
    {0x0c, 0x50, 0x50, 0x50, 0x3c} // 79 y
    ,
    {0x44, 0x64, 0x54, 0x4c, 0x44} // 7a z
    ,
    {0x00, 0x08, 0x36, 0x41, 0x00} // 7b {
    ,
    {0x00, 0x00, 0x7f, 0x00, 0x00} // 7c |
    ,
    {0x00, 0x41, 0x36, 0x08, 0x00} // 7d }
    ,
    {0x10, 0x08, 0x08, 0x10, 0x08} // 7e ~
    ,
    {0x3e, 0x20, 0x7c, 0x54, 0x7c} // 7f LB (Long Beach custom glyph)
};

void Nokia5110_OutChar(uint8_t data) {
  uint16_t i;
  if (data < 0x20 || data > 0x7F) {
    return;
  }
  lcdwrite(DATA, 0x00);
  for (i = 0; i < 5; i = i + 1) {
    lcdwrite(DATA, ASCII[data - 0x20][i]);
  }
  lcdwrite(DATA, 0x00);
}

void Nokia5110_OutString(uint8_t *ptr) {
  while (*ptr) {
    Nokia5110_OutChar(*ptr);
    ptr = ptr + 1;
  }
}

void Nokia5110_OutUDec(uint16_t n) {
  if (n < 10) {
    Nokia5110_OutString((uint8_t *)"    ");
    Nokia5110_OutChar(n + '0');
  } else if (n < 100) {
    Nokia5110_OutString((uint8_t *)"   ");
    Nokia5110_OutChar(n / 10 + '0');
    Nokia5110_OutChar(n % 10 + '0');
  } else if (n < 1000) {
    Nokia5110_OutString((uint8_t *)"  ");
    Nokia5110_OutChar(n / 100 + '0');
    n = n % 100;
    Nokia5110_OutChar(n / 10 + '0');
    Nokia5110_OutChar(n % 10 + '0');
  } else if (n < 10000) {
    Nokia5110_OutChar(' ');
    Nokia5110_OutChar(n / 1000 + '0');
    n = n % 1000;
    Nokia5110_OutChar(n / 100 + '0');
    n = n % 100;
    Nokia5110_OutChar(n / 10 + '0');
    Nokia5110_OutChar(n % 10 + '0');
  } else {
    Nokia5110_OutChar(n / 10000 + '0');
    n = n % 10000;
    Nokia5110_OutChar(n / 1000 + '0');
    n = n % 1000;
    Nokia5110_OutChar(n / 100 + '0');
    n = n % 100;
    Nokia5110_OutChar(n / 10 + '0');
    Nokia5110_OutChar(n % 10 + '0');
  }
}

void Nokia5110_SetCursor(uint8_t newX, uint8_t newY) {
  if ((newX > 11) || (newY > 5)) {
    return;
  }
  lcdwrite(COMMAND, 0x80 | (newX * 7)); // bit 7 = update X address
  lcdwrite(COMMAND, 0x40 | newY);       // bit 6 = update Y bank (0-5)
}

void Nokia5110_Clear(void) {
  uint16_t i;
  for (i = 0; i < (MAX_X * MAX_Y / 8); i = i + 1) {
    lcdwrite(DATA, 0x00);
  }
  Nokia5110_SetCursor(0, 0);
}

void Nokia5110_DrawFullImage(const uint8_t *ptr) {
  uint16_t i;
  Nokia5110_SetCursor(0, 0);
  for (i = 0; i < (MAX_X * MAX_Y / 8); i = i + 1) {
    lcdwrite(DATA, ptr[i]);
  }
}

void Nokia5110_ClearBuffer(void) {
  uint16_t i;
  for (i = 0; i < 504; i = i + 1) {
    Screen[i] = 0;
  }
}

void Nokia5110_DisplayBuffer(void) {
  uint16_t i;
  Nokia5110_SetCursor(0, 0);
  for (i = 0; i < 504; i = i + 1) {
    lcdwrite(DATA, Screen[i]);
  }
}

// Draws a 1-bpp or 4-bpp Windows BMP into Screen[] at (xpos, ypos).
// BMP stores rows bottom-to-top; each row padded to a 4-byte boundary.
// threshold: palette indices strictly greater than threshold are drawn dark.
//   For Valvano's 4-bpp sprites, pass 0 to draw every non-background pixel.
void Nokia5110_PrintBMP(uint8_t xpos, uint8_t ypos, const uint8_t *ptr,
                        uint8_t threshold) {
  int32_t width, height, i, j;
  uint32_t dataOffset;
  uint16_t bpp;
  int32_t rowBytes;
  uint8_t screenX, screenY, mask, pixel, byte;

  width = (int32_t)ptr[18];
  height = (int32_t)ptr[22];
  bpp = (uint16_t)ptr[28] | ((uint16_t)ptr[29] << 8);
  dataOffset = (uint32_t)ptr[10] | ((uint32_t)ptr[11] << 8) |
               ((uint32_t)ptr[12] << 16) | ((uint32_t)ptr[13] << 24);
  rowBytes = ((width * bpp + 31) / 32) * 4;

  if ((width <= 0) || (height <= 0))
    return;
  if ((xpos + (uint8_t)width - 1) >= MAX_X)
    return;
  if ((ypos + (uint8_t)height - 1) >= MAX_Y)
    return;

  for (j = 0; j < height; j = j + 1) {
    screenY = ypos + (uint8_t)(height - 1 - j);
    mask = 1 << (screenY % 8);
    for (i = 0; i < width; i = i + 1) {
      screenX = xpos + (uint8_t)i;
      if (bpp == 4) {
        byte = ptr[dataOffset + (uint32_t)(j * rowBytes) + (uint32_t)(i / 2)];
        pixel = ((i & 1) == 0) ? (byte >> 4) : (byte & 0x0F);
      } else {
        byte = ptr[dataOffset + (uint32_t)(j * rowBytes) + (uint32_t)(i / 8)];
        pixel = (byte >> (7 - (i % 8))) & 1;
      }
      if (pixel > threshold) {
        Screen[(screenY / 8) * 84 + screenX] |= mask;
      } else {
        Screen[(screenY / 8) * 84 + screenX] &= ~mask;
      }
    }
  }
}
