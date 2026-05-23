// Sound.h
// Course number: CECS 347
// Term: Spring 2026
// Project number: 3
// Project description: design and implement a Space Invaders-style game on an embedded
//system using the TM4C123 LaunchPad platform
// Team #: 5
// Team members: Nathan Sarkozy, Christian Vanegas, Ansel Bratawira, Isaiah Lewis

#ifndef __SOUND_H__
#define __SOUND_H__

#include <stdint.h>

// Sound effect identifiers
#define SOUND_SHOOT       0
#define SOUND_HIT         1
#define SOUND_EXPLOSION   2
#define SOUND_START       3
#define SOUND_GAMEOVER    4

void Sound_Init(void);
void Sound_Play(uint8_t sound);
void Sound_Stop(void);
uint8_t Sound_IsPlaying(void);
void Sound_Handler(void);

#endif // __SOUND_H__
