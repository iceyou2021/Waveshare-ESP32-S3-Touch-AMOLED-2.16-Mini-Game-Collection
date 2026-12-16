#pragma once
#include "games.h"

enum class SoundEvent : uint8_t { None, Select, Move, Hit, Good, Bad, Start, Cue, Win, Lose };
struct SoundNote { uint16_t hz=0, ms=0; };
struct SoundPattern { SoundNote notes[3]; int count=0; };
SoundPattern soundPattern(GameId game, SoundEvent event);

// A small snapshot of the state changes that should produce sound.
struct SoundSnapshot {
  GameId id=GameId::Count;
  Result result=Result::Playing;
  uint32_t score=0,moves=0;
  int a=0,b=0,c=0,d=0,e=0;
  uint64_t signature=0;
};
SoundSnapshot soundSnapshot(const Games &game);
SoundEvent soundChange(const SoundSnapshot &before,const SoundSnapshot &after);
