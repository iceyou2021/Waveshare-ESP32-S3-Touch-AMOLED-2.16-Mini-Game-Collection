#include "sound_events.h"
#include <cassert>
#include <cstdio>

int main() {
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
