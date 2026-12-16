#pragma once
#include <stdint.h>

enum class GameId : uint8_t { Merge, Snake, Tetris, Sokoban, Memory, Mines, TicTacToe, Breakout,
                             Maze, Reaction, Reversi, TwentyFour, Rhythm, Count };
// The final cards open the order editor and sound settings.
constexpr int GameCount=int(GameId::Count), MenuPages=(GameCount+2+3)/4;
enum class Result : uint8_t { Playing, Lost, Won };
enum Direction : int { Up=0, Right=1, Down=2, Left=3 };

// Game rules have no Arduino or display dependencies.
struct Games {
  GameId id = GameId::Merge;
  Result result = Result::Playing;
  uint32_t score=0, moves=0;
  uint32_t rng=1;
  void seed(uint32_t s) { rng=s ? s : 1; }
  uint32_t random(uint32_t limit);
  void start(GameId game, int level=0);
  void advance(uint32_t ms);

  uint32_t tiles[16] = {};
  bool mergeMove(int dir);
  bool mergeWon = false;
  void continueMerge();

  static constexpr int SnakeN=18, SnakeMax=SnakeN*SnakeN;
  int snake[SnakeMax] = {}, snakeLen=0, snakeDir=Right, queuedDir=Right, food=-1;
  bool dirQueued=false;
  void snakeTurn(int dir);

  static constexpr int TW=10, TH=20;
  uint8_t well[TH][TW] = {};
  int piece=0, rotation=0, px=3, py=-2, nextPiece=0, lines=0;
  int bag[7]={}, bagPos=7;
  bool pieceCell(int type,int rot,int x,int y) const;
  bool tetrisAction(int action); // 0 left, 1 rotate, 2 right, 3 down, 4 hard drop

  static constexpr int SW=8, SH=8, Levels=16;
  char room[SW*SH] = {};
  bool boxes[SW*SH] = {};
  int player=0, level=0;
  struct Undo { int player; uint32_t moves; bool boxes[SW*SH]; };
  Undo history[128];
  int historyCount=0;
  bool warehouseMove(int dir);
  bool warehouseUndo();

  int cards[16]={};
  bool matched[16]={};
  int firstCard=-1, secondCard=-1;
  void memoryTap(int index);

  static constexpr int MN=9, MineCount=10;
  bool mine[MN*MN]={}, shown[MN*MN]={}, flag[MN*MN]={};
  uint8_t nearby[MN*MN]={};
  bool minePlaced=false, flagMode=false;
  int revealed=0;
  void mineTap(int index, bool mark);

  int board[9]={}, winning[3]={-1,-1,-1};
  bool aiPending=false;
  void ticTap(int index);

  static constexpr int BrickRows=5, BrickCols=8;
  bool bricks[BrickRows][BrickCols]={};
  float ballX=240, ballY=424, vx=0, vy=0, paddleX=240;
  int lives=3;
  bool ballActive=false;
  void paddle(float x);
  void launch();

  static constexpr int MazeN=11, MazeLevels=12;
  bool mazeWall[MazeN*MazeN]={};
  float mazeX=1.5f,mazeY=1.5f,mazeVX=0,mazeVY=0,tiltX=0,tiltY=0;
  int mazeLevel=0, mazeGoal=108;
  void mazeTilt(float x,float y);
  void mazeNudge(int dir);

  // Reaction states are ready, waiting, cue, and round summary.
  int reactionState=0,reactionRound=0;
  uint32_t reactionTimes[5]={},reactionCueTime=0,reactionLast=0,reactionDelay=0;
  bool reactionArmed=false;
  void reactionTap(uint32_t now);
  void reactionCueShown(uint32_t now);

  uint8_t discs[64]={};
  int revDark=2,revLight=2;
  bool revPassed=false;
  bool reversiLegal(int index,int color) const;
  void reversiTap(int index);

  struct Fraction {int32_t n=0,d=1;};
  struct PuzzleState {
    Fraction values[4]; bool active[4]; char expr[4][64];
  } puzzle, puzzleHistory[3];
  int puzzleIndex=-1,puzzleFirst=-1,puzzleOperator=-1,puzzleDepth=0;
  bool puzzleFinished=false,puzzleHintVisible=false;
  void puzzleTap(int index);
  void puzzleOp(int op);
  void puzzleUndo();
  void puzzleNew();
  void puzzleReset();
  const char *puzzleHint() const;

  static constexpr int RhythmBeats=20;
  int rhythmTargets[RhythmBeats]={},rhythmBeat=0,rhythmHits=0,rhythmCombo=0,rhythmBest=0;
  bool rhythmRunning=false,rhythmJudged=false;
  uint32_t rhythmDue=0,rhythmNow=0;
  void rhythmTap(int pad,uint32_t now);
  void rhythmTick(uint32_t now);
  void shiftClock(uint32_t delta); // keep timed games paused with the UI

 private:
  uint32_t timer=0, physicsRemainder=0;
  void spawnTile();
  void snakeFood();
  void snakeStep();
  int drawPiece();
  bool fits(int type,int rot,int x,int y) const;
  void lockPiece();
  void newPiece();
  void placeMines(int safe);
  void ticReply();
  void ballStep(float dt);
  void resetBall();
  void startExtra(int level);
  void advanceExtra(uint32_t ms);
  void mazeStep(float dt);
  bool mazeFits(float x,float y) const;
  int reversiFlips(int index,int color,bool apply);
  bool reversiHasMove(int color) const;
  void reversiReply();
  void reversiFinish();
  void reversiCount();
};
