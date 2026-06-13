#ifndef AUDIO_H
#define AUDIO_H

#include "game.h"

void AudioInit(void);
void AudioClose(void);
void AudioPlayTrade(void);
void AudioPlayCombo(void);
void AudioPlayPillage(void);
void AudioPlayTierUp(void);
void AudioPlayEasterEgg(void);
void AudioToggleMusic(bool mute);
void AudioUpdateMusic(void);

#endif // AUDIO_H
