#include "sound_events.h"
#include "sound_level.h"
#include <cassert>
#include <cstdio>

int main() {
  assert((CodecUnityVolume*256/100)-1==0xbf);
  assert(soundPeak(-1)==0 && soundPeak(0)==0 && soundPeak(40)==8000);
  assert(soundPeak(100)==SoundMaxPeak && soundPeak(101)==SoundMaxPeak && SoundMaxPeak<32767);
  for(int level=1;level<=100;++level) assert(soundPeak(level)>soundPeak(level-1));
  for(int game=0;game<GameCount;++game) {
    for(int event=int(SoundEvent::Select);event<=int(SoundEvent::Lose);++event) {
      auto p=soundPattern(GameId(game),SoundEvent(event));
      assert(p.count>=1 && p.count<=3);
      for(int i=0;i<p.count;++i) assert(p.notes[i].hz>=100 && p.notes[i].hz<2000 && p.notes[i].ms>0);
    }
    Games g; g.start(GameId(game));
    auto before=soundSnapshot(g); assert(soundChange(before,before)==SoundEvent::None);
    g.result=Result::Won; assert(soundChange(before,soundSnapshot(g))==SoundEvent::Win);
  }
  Games g; g.start(GameId::Sokoban); auto before=soundSnapshot(g);
  assert(g.warehouseMove(Up)); assert(soundChange(before,soundSnapshot(g))==SoundEvent::Win);
  g.start(GameId::Reaction); before=soundSnapshot(g); g.reactionTap(100);
  assert(soundChange(before,soundSnapshot(g))==SoundEvent::Move);
  before=soundSnapshot(g); while(g.reactionState==1) g.advance(100);
  assert(soundChange(before,soundSnapshot(g))==SoundEvent::Cue);
  std::puts("Sound event tests passed");
}
