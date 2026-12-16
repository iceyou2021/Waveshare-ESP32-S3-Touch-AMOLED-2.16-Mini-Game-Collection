#include "sound_events.h"

static uint64_t bits(const bool *values,int count) {
  uint64_t result=0;
  for(int i=0;i<count && i<64;++i) if(values[i]) result|=uint64_t(1)<<i;
  return result;
}
SoundSnapshot soundSnapshot(const Games &g) {
  SoundSnapshot s; s.id=g.id; s.result=g.result; s.score=g.score; s.moves=g.moves;
  switch(g.id) {
    case GameId::Tetris: s.a=g.lines; s.b=g.px; s.c=g.rotation; s.d=g.piece; s.e=g.py; break;
    case GameId::Sokoban: s.signature=bits(g.boxes,64); break;
    case GameId::Memory: s.a=g.firstCard; s.b=g.secondCard; break;
    case GameId::Mines:
      s.a=g.revealed; s.b=g.flagMode; s.signature=bits(g.flag,64);
      for(int i=64;i<Games::MN*Games::MN;++i) if(g.flag[i]) s.signature^=uint64_t(1)<<(i-64);
      break;
    case GameId::TicTacToe: s.a=g.aiPending; break;
    case GameId::Breakout: s.a=g.lives; s.b=g.ballActive; break;
    case GameId::Reaction: s.a=g.reactionState; s.b=g.reactionRound; break;
    case GameId::Reversi: s.a=g.revDark; s.b=g.revLight; break;
    case GameId::TwentyFour: s.a=g.puzzleFirst; s.b=g.puzzleOperator; s.c=g.puzzleDepth;
      s.d=g.puzzleIndex; s.e=g.puzzleFinished; break;
    case GameId::Rhythm: s.a=g.rhythmBeat; s.b=g.rhythmHits; s.c=g.rhythmRunning; break;
    default: break;
  }
  return s;
}
SoundEvent soundChange(const SoundSnapshot &p,const SoundSnapshot &n) {
  using E=SoundEvent;
  if(p.id!=n.id || p.result!=Result::Playing) return E::None;
  if(n.result==Result::Won) return E::Win;
  if(n.result==Result::Lost) return E::Lose;
  switch(n.id) {
    case GameId::Merge: return n.moves!=p.moves?(n.score>p.score?E::Good:E::Move):E::None;
    case GameId::Snake: return n.score>p.score?E::Hit:E::None;
    case GameId::Tetris:
      if(n.a>p.a) return E::Good;
      if(n.d!=p.d || n.e<p.e) return E::Hit;
      return n.b!=p.b || n.c!=p.c?E::Move:E::None;
    case GameId::Sokoban:
      if(n.moves!=p.moves) return n.signature!=p.signature?E::Hit:E::Move;
      return E::None;
    case GameId::Memory:
      if(n.score>p.score) return E::Good;
      if(n.b>=0 && n.b!=p.b) return E::Bad;
      return n.a>=0 && n.a!=p.a?E::Move:E::None;
    case GameId::Mines: return n.a!=p.a || n.b!=p.b || n.signature!=p.signature?E::Move:E::None;
    case GameId::TicTacToe: return n.moves!=p.moves?E::Move:(p.a && !n.a?E::Hit:E::None);
    case GameId::Breakout:
      if(n.a<p.a) return E::Bad;
      if(n.score>p.score) return E::Hit;
      return !p.b && n.b?E::Start:E::None;
    case GameId::Reaction:
      if(n.a==2 && p.a!=2) return E::Cue;
      if(n.b>p.b) return E::Hit;
      return n.a==1 && p.a!=1?E::Move:E::None;
    case GameId::Reversi:
      return n.moves!=p.moves?E::Move:(n.b!=p.b?E::Hit:E::None);
    case GameId::TwentyFour:
      if(n.d!=p.d) return E::Start;
      if(n.e && !p.e) return E::Bad;
      if(n.c>p.c) return E::Good;
      return n.a!=p.a || n.b!=p.b?E::Move:E::None;
    case GameId::Rhythm:
      if(n.b>p.b) return E::Hit;
      if(n.a>p.a) return E::Bad;
      return !p.c && n.c?E::Start:E::None;
    default: return E::None;
  }
}

SoundPattern soundPattern(GameId game,SoundEvent event) {
  static constexpr uint16_t base[]={523,392,330,440,587,294,494,349,415,659,370,523,554};
  static_assert(sizeof(base)/sizeof(base[0])==GameCount,"Add a sound pitch for each game");
  uint16_t f=int(game)<GameCount?base[int(game)]:660;
  SoundPattern p;
  auto one=[&](int hz,int ms){p.notes[p.count++]={uint16_t(hz),uint16_t(ms)};};
  switch(event) {
    case SoundEvent::Select: one(660,38); break;
    case SoundEvent::Move: one(f,40); break;
    case SoundEvent::Hit: one(f*5/4,55); break;
    case SoundEvent::Good: one(f,55); one(f*5/4,75); break;
    case SoundEvent::Bad: one(f,60); one(f*3/4,90); break;
    case SoundEvent::Start: one(f,55); one(f*3/2,75); break;
    case SoundEvent::Cue: one(f*3/2,90); break;
    case SoundEvent::Win: one(f,75); one(f*5/4,75); one(f*3/2,140); break;
    case SoundEvent::Lose: one(f,80); one(f*4/5,80); one(f*3/5,130); break;
    default: break;
  }
  return p;
}
