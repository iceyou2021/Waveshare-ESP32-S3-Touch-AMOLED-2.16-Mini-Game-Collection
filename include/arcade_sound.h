#pragma once
#include "sound_events.h"

void soundBegin();
bool soundAvailable();
void soundConfigure(bool enabled,int volume);
void soundPlay(GameId game,SoundEvent event);
void soundSuspend();
void soundResume();
