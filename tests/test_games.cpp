#include "games.h"
#include <cassert>
#include <cstring>
#include <cstdio>

static void testMerge() {
  Games g; g.seed(7); g.start(GameId::Merge);
  std::memset(g.tiles,0,sizeof(g.tiles));
  for(int i=0;i<4;++i) g.tiles[i]=2;
  assert(g.mergeMove(Left));
  assert(g.tiles[0]==4 && g.tiles[1]==4 && g.score==8 && g.moves==1);
  std::memset(g.tiles,0,sizeof(g.tiles)); g.tiles[0]=2; g.tiles[1]=2; g.tiles[2]=4;
  g.score=0; assert(g.mergeMove(Left));
  assert(g.tiles[0]==4 && g.tiles[1]==4 && g.score==4);
  std::memset(g.tiles,0,sizeof(g.tiles)); g.tiles[0]=1024; g.tiles[1]=1024;
  assert(g.mergeMove(Left) && g.result==Result::Won);
  g.continueMerge(); assert(g.result==Result::Playing);
}
static void testSnake() {
  Games g; g.seed(9); g.start(GameId::Snake);
  g.snakeTurn(Left); assert(!g.dirQueued);
  g.snakeTurn(Up); g.snakeTurn(Left); assert(g.queuedDir==Up);
  int head=g.snake[0]; g.advance(100); g.advance(90);
  assert(g.snake[0]==head-Games::SnakeN && g.snakeDir==Up);
  g.food=g.snake[0]-Games::SnakeN; g.advance(100); g.advance(90);
  assert(g.snakeLen==5 && g.score==10);
}
static void testTetris() {
  Games g; g.seed(8); g.start(GameId::Tetris);
  for(int t=0;t<7;++t) for(int r=0;r<4;++r) {
    int n=0; for(int y=0;y<4;++y) for(int x=0;x<4;++x) if(g.pieceCell(t,r,x,y)) ++n;
    assert(n==4);
  }
  std::memset(g.well,0,sizeof(g.well));
  for(int x=0;x<10;++x) if(x<3||x>6) g.well[19][x]=1;
  g.piece=0; g.rotation=0; g.px=3; g.py=18;
  assert(g.tetrisAction(4)); assert(g.lines==1 && g.score>=100);
}
static void testWarehouse() {
  Games g; g.start(GameId::Sokoban);
  assert(g.warehouseMove(Up)); assert(g.result==Result::Won);
  assert(g.warehouseUndo()); assert(g.moves==0 && g.result==Result::Playing);
  assert(!g.warehouseUndo());
}
static void testMemory() {
  Games g; g.seed(23); g.start(GameId::Memory);
  int other=1; while(g.cards[other]==g.cards[0]) ++other;
  g.memoryTap(0); g.memoryTap(other); assert(g.secondCard==other);
  for(int i=0;i<8;++i) g.advance(100);
  assert(g.firstCard==-1 && g.secondCard==-1);
  for(int i=0;i<16;++i) if(!g.matched[i]) {
    int j=i+1; while(j<16 && (g.matched[j]||g.cards[j]!=g.cards[i])) ++j;
    assert(j<16); g.memoryTap(i); g.memoryTap(j);
  }
  assert(g.result==Result::Won && g.score==8);
}
static void testMines() {
  Games g; g.seed(5); g.start(GameId::Mines); g.mineTap(40,false);
  assert(g.minePlaced && !g.mine[40] && g.nearby[40]==0);
  int count=0; for(bool m:g.mine) if(m) ++count; assert(count==10);
  for(int i=0;i<81;++i) if(!g.mine[i]) g.mineTap(i,false);
  assert(g.result==Result::Won && g.revealed==71);
  g.start(GameId::Mines); g.mineTap(0,true); assert(g.flag[0]);
  g.mineTap(0,false); assert(!g.shown[0]); g.mineTap(0,true); assert(!g.flag[0]);
}
static void testTic() {
  Games g; g.start(GameId::TicTacToe); g.ticTap(0); assert(g.aiPending);
  for(int i=0;i<3;++i) g.advance(100);
  assert(!g.aiPending && g.board[4]==2);
  g.ticTap(8); for(int i=0;i<3;++i) g.advance(100);
  assert(g.board[0]==1 && g.board[8]==1);
  bool humanCanWin=false;
  for(uint32_t seed=1;seed<500 && !humanCanWin;++seed) {
    g.seed(seed); g.start(GameId::TicTacToe);
    for(int i=0;i<9 && g.result==Result::Playing;++i) {
      if(!g.board[i]) {g.ticTap(i); for(int j=0;j<3;++j) g.advance(100);}
    }
    humanCanWin=g.result==Result::Won;
  }
  assert(humanCanWin);
}
static void testBreakout() {
  Games g; g.seed(1); g.start(GameId::Breakout); g.paddle(-10); assert(g.paddleX==66);
  g.paddle(600); assert(g.paddleX==414); g.launch(); assert(g.ballActive);
  g.ballY=477; g.vy=300; g.vx=0; g.advance(8);
  assert(g.lives==2 && !g.ballActive);
}
static void testMaze() {
  Games g;
  bool maps[Games::MazeLevels][Games::MazeN*Games::MazeN];
  for(int level=0;level<Games::MazeLevels;++level) {
    g.start(GameId::Maze,level);
    std::memcpy(maps[level],g.mazeWall,sizeof(g.mazeWall));
    for(int prev=0;prev<level;++prev) assert(std::memcmp(maps[prev],maps[level],sizeof(g.mazeWall))!=0);
    int start=int(g.mazeY)*Games::MazeN+int(g.mazeX);
    bool seen[121]={}; int q[121],h=0,t=0; q[t++]=start; seen[start]=true;
    while(h<t) {int p=q[h++]; const int delta[]={-11,1,11,-1};
      for(int d:delta) {int n=p+d; if(n>=0&&n<121&&!g.mazeWall[n]&&!seen[n]) {seen[n]=true; q[t++]=n;}}
    }
    assert(seen[g.mazeGoal] && t>=49 && !g.mazeWall[g.mazeGoal]);
    g.mazeTilt(1,0); for(int j=0;j<10;++j) g.advance(100);
    g.mazeX=float(g.mazeGoal%Games::MazeN)+0.5f; g.mazeY=float(g.mazeGoal/Games::MazeN)+0.5f;
    g.mazeTilt(0,0); g.advance(10); assert(g.result==Result::Won);
  }
}
static void testReaction() {
  Games g; g.seed(4); g.start(GameId::Reaction); g.reactionTap(100); g.reactionTap(120);
  assert(g.result==Result::Lost);
  g.start(GameId::Reaction);
  for(int r=0;r<5;++r) {
    g.reactionTap(1000); while(g.reactionState==1) g.advance(100);
    g.reactionCueShown(2000); g.shiftClock(300); g.reactionTap(2540);
  }
  assert(g.result==Result::Won && g.score==240 && g.reactionRound==5);
}
static void testReversi() {
  Games g; g.start(GameId::Reversi);
  assert(g.reversiLegal(19,1) && !g.reversiLegal(0,1));
  g.reversiTap(19); assert(g.aiPending && g.revDark==4 && g.revLight==1);
  for(int turn=0;turn<150 && g.result==Result::Playing;++turn) {
    if(g.aiPending) {for(int j=0;j<4;++j) g.advance(100);}
    else {int i=0; while(i<64 && !g.reversiLegal(i,1)) ++i; assert(i<64); g.reversiTap(i);}
  }
  assert(g.result!=Result::Playing && g.revDark+g.revLight<=64);
}
static void testPuzzle() {
  Games g; g.seed(2); g.start(GameId::TwentyFour);
  for(int i=0;i<4;++i) g.puzzle.values[i]={int32_t(i==0?1:i==1?3:i==2?4:6),1};
  g.puzzleTap(1); g.puzzleOp(3); g.puzzleTap(2);
  assert(g.puzzle.values[1].n==3 && g.puzzle.values[1].d==4);
  g.puzzleTap(0); g.puzzleOp(1); g.puzzleTap(1);
  g.puzzleTap(3); g.puzzleOp(3); g.puzzleTap(0); assert(g.result==Result::Won);
  g.puzzleUndo(); assert(g.result==Result::Playing && g.puzzleDepth==2);
  g.puzzleNew(); assert(g.puzzleDepth==0 && g.puzzleHint()[0]);
}
static void testRhythm() {
  Games g; g.seed(42); g.start(GameId::Rhythm); g.rhythmTap(-1,1000);
  assert(g.rhythmDue==2800); g.shiftClock(500); assert(g.rhythmDue==3300);
  for(int i=0;i<Games::RhythmBeats;++i) {
    assert(g.rhythmBeat==i); uint32_t due=g.rhythmDue;
    g.rhythmTick(due); g.rhythmTap(g.rhythmTargets[i],due); g.rhythmTap(g.rhythmTargets[i],due);
    g.rhythmTick(due+161);
  }
  assert(g.result==Result::Won && g.rhythmHits==20 && g.rhythmBest==20);
}
int main() {
  testMerge(); testSnake(); testTetris(); testWarehouse(); testMemory(); testMines(); testTic(); testBreakout();
  testMaze(); testReaction(); testReversi(); testPuzzle(); testRhythm();
  std::puts("All game rule tests passed.");
}
