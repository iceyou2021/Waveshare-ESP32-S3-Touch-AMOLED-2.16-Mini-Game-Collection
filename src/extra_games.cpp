#include "games.h"
#include "puzzles24.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

static const int EX[4]={0,1,0,-1}, EY[4]={-1,0,1,0};

// Visit every odd-coordinate cell, then add the configured number of loops.
static void makeMaze(bool *wall,int n,int level,int start) {
  std::fill_n(wall,n*n,true);
  uint32_t seed=0x739a51u+uint32_t(level)*0x195a31u;
  auto rand4=[&](int m) {seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return int(seed%uint32_t(m));};
  int stack[25],top=0; stack[top++]=start; wall[start]=false;
  while(top) {
    int p=stack[top-1],x=p%n,y=p/n,candidates[4],count=0;
    for(int d=0;d<4;++d) {
      int xx=x+EX[d]*2,yy=y+EY[d]*2;
      if(xx>0 && xx<n-1 && yy>0 && yy<n-1 && wall[yy*n+xx]) candidates[count++]=d;
    }
    if(!count) {--top; continue;}
    int d=candidates[rand4(count)], q=(y+EY[d]*2)*n+x+EX[d]*2;
    wall[(y+EY[d])*n+x+EX[d]]=false; wall[q]=false; stack[top++]=q;
  }
  static const int loops[Games::MazeLevels]={0,0,0,0,1,1,2,2,3,0,2,4};
  for(int k=0;k<loops[level];++k) {
    int candidates[40],count=0;
    for(int y=1;y<n-1;++y) for(int x=1;x<n-1;++x) {
      int p=y*n+x;
      if(!wall[p] || ((x&1)==(y&1))) continue;
      bool horizontal=(x&1)==0;
      if(horizontal ? (!wall[p-1] && !wall[p+1]) : (!wall[p-n] && !wall[p+n])) candidates[count++]=p;
    }
    if(count) wall[candidates[rand4(count)]]=false;
  }
}
static int farthestGoal(const bool *wall,int n,int start) {
  int distance[Games::MazeN*Games::MazeN],queue[Games::MazeN*Games::MazeN];
  std::fill_n(distance,n*n,-1); int head=0,tail=0,best=start;
  distance[start]=0; queue[tail++]=start;
  while(head<tail) {
    int p=queue[head++],x=p%n,y=p/n;
    if((x&1) && (y&1) && distance[p]>distance[best]) best=p;
    for(int d=0;d<4;++d) {
      int xx=x+EX[d],yy=y+EY[d];
      if(xx<0 || yy<0 || xx>=n || yy>=n) continue;
      int q=yy*n+xx;
      if(!wall[q] && distance[q]<0) {distance[q]=distance[p]+1; queue[tail++]=q;}
    }
  }
  return best;
}
void Games::startExtra(int lev) {
  switch(id) {
    case GameId::Maze: {
      mazeLevel=std::max(0,std::min(lev,MazeLevels-1));
      static const int starts[MazeLevels]={12,12,12,108,20,100,60,12,108,20,100,60};
      int start=starts[mazeLevel]; makeMaze(mazeWall,MazeN,mazeLevel,start);
      mazeGoal=mazeLevel<3?108:farthestGoal(mazeWall,MazeN,start);
      mazeX=float(start%MazeN)+0.5f; mazeY=float(start/MazeN)+0.5f;
      mazeVX=mazeVY=tiltX=tiltY=0; break;
    }
    case GameId::Reaction:
      reactionState=0; reactionRound=0; reactionArmed=false; reactionLast=0;
      std::memset(reactionTimes,0,sizeof(reactionTimes)); break;
    case GameId::Reversi:
      std::memset(discs,0,sizeof(discs)); discs[27]=discs[36]=2; discs[28]=discs[35]=1;
      revDark=revLight=2; revPassed=false; aiPending=false; break;
    case GameId::TwentyFour: puzzleNew(); break;
    case GameId::Rhythm:
      rhythmBeat=rhythmHits=rhythmCombo=rhythmBest=0; rhythmRunning=rhythmJudged=false;
      rhythmDue=rhythmNow=0;
      for(int i=0;i<RhythmBeats;++i) {
        int v; do {v=random(4);} while(i && v==rhythmTargets[i-1]); rhythmTargets[i]=v;
      } break;
    default: break;
  }
}
void Games::mazeTilt(float x,float y) {
  tiltX=std::max(-1.0f,std::min(1.0f,x)); tiltY=std::max(-1.0f,std::min(1.0f,y));
}
void Games::mazeNudge(int d) {
  if(id!=GameId::Maze || result!=Result::Playing || d<0 || d>3) return;
  mazeVX+=EX[d]*2.4f; mazeVY+=EY[d]*2.4f;
}
bool Games::mazeFits(float x,float y) const {
  constexpr float r=0.26f;
  if(x<r||y<r||x>=MazeN-r||y>=MazeN-r) return false;
  int l=int(x-r),t=int(y-r),right=int(x+r),bottom=int(y+r);
  for(int yy=t;yy<=bottom;++yy) for(int xx=l;xx<=right;++xx) if(mazeWall[yy*MazeN+xx]) {
    float nx=std::max(float(xx),std::min(float(xx+1),x));
    float ny=std::max(float(yy),std::min(float(yy+1),y));
    float dx=x-nx,dy=y-ny; if(dx*dx+dy*dy<r*r) return false;
  }
  return true;
}
void Games::mazeStep(float dt) {
  float ax=std::abs(tiltX)<0.045f ? 0 : tiltX, ay=std::abs(tiltY)<0.045f ? 0 : tiltY;
  mazeVX=(mazeVX+ax*10.0f*dt)*std::exp(-2.0f*dt);
  mazeVY=(mazeVY+ay*10.0f*dt)*std::exp(-2.0f*dt);
  mazeVX=std::max(-3.8f,std::min(3.8f,mazeVX)); mazeVY=std::max(-3.8f,std::min(3.8f,mazeVY));
  float nx=mazeX+mazeVX*dt;
  if(mazeFits(nx,mazeY)) mazeX=nx; else mazeVX=0;
  float ny=mazeY+mazeVY*dt;
  if(mazeFits(mazeX,ny)) mazeY=ny; else mazeVY=0;
  float dx=mazeX-(float(mazeGoal%MazeN)+0.5f),dy=mazeY-(float(mazeGoal/MazeN)+0.5f);
  if(dx*dx+dy*dy<0.12f) result=Result::Won;
}

void Games::reactionTap(uint32_t now) {
  if(id!=GameId::Reaction || result!=Result::Playing) return;
  if(reactionState==0 || reactionState==3) {
    reactionState=1; reactionArmed=false; timer=0; reactionDelay=1800+random(2701); return;
  }
  if(reactionState==1) {result=Result::Lost; return;}
  if(reactionState==2 && reactionArmed) {
    reactionLast=now-reactionCueTime; reactionTimes[reactionRound++]=reactionLast;
    uint32_t sum=0; for(int i=0;i<reactionRound;++i) sum+=reactionTimes[i];
    score=sum/reactionRound; reactionArmed=false;
    if(reactionRound==5) result=Result::Won; else reactionState=3;
  }
}
void Games::reactionCueShown(uint32_t now) {
  if(id==GameId::Reaction && reactionState==2 && !reactionArmed) {reactionCueTime=now; reactionArmed=true;}
}

static int flipLine(const uint8_t *b,int index,int color,uint8_t *out) {
  if(index<0||index>=64||b[index]) return 0;
  int x=index%8,y=index/8,total=0,other=3-color;
  for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) if(dx||dy) {
    int xx=x+dx,yy=y+dy,n=0;
    while(xx>=0&&xx<8&&yy>=0&&yy<8&&b[yy*8+xx]==other) {++n; xx+=dx; yy+=dy;}
    if(n && xx>=0&&xx<8&&yy>=0&&yy<8&&b[yy*8+xx]==color) {
      total+=n;
      if(out) for(int k=1;k<=n;++k) out[(y+k*dy)*8+x+k*dx]=color;
    }
  }
  if(total && out) out[index]=color;
  return total;
}
bool Games::reversiLegal(int i,int color) const {return flipLine(discs,i,color,nullptr)>0;}
int Games::reversiFlips(int i,int color,bool apply) {return flipLine(discs,i,color,apply?discs:nullptr);}
bool Games::reversiHasMove(int color) const {
  for(int i=0;i<64;++i) if(reversiLegal(i,color)) return true;
  return false;
}
void Games::reversiCount() {
  revDark=revLight=0; for(uint8_t c:discs) {if(c==1) ++revDark; if(c==2) ++revLight;}
}
void Games::reversiFinish() {
  reversiCount();
  score=revDark; aiPending=false; result=revDark>revLight ? Result::Won : Result::Lost;
}
void Games::reversiTap(int i) {
  if(id!=GameId::Reversi || result!=Result::Playing || aiPending || !reversiLegal(i,1)) return;
  reversiFlips(i,1,true); reversiCount(); ++moves; revPassed=false;
  if(reversiHasMove(2)) {aiPending=true; timer=0;}
  else if(reversiHasMove(1)) revPassed=true;
  else reversiFinish();
}
void Games::reversiReply() {
  static const int weight[64]={
    120,-25,20,5,5,20,-25,120, -25,-45,-5,-5,-5,-5,-45,-25,
    20,-5,15,3,3,15,-5,20, 5,-5,3,3,3,3,-5,5,
    5,-5,3,3,3,3,-5,5, 20,-5,15,3,3,15,-5,20,
    -25,-45,-5,-5,-5,-5,-45,-25, 120,-25,20,5,5,20,-25,120};
  int best=-10000,choice=-1;
  for(int i=0;i<64;++i) if(reversiLegal(i,2)) {
    uint8_t copy[64]; std::memcpy(copy,discs,64); int flips=flipLine(discs,i,2,copy),mobility=0;
    for(int j=0;j<64;++j) if(flipLine(copy,j,1,nullptr)) ++mobility;
    int value=weight[i]*4-mobility*3+flips;
    if(value>best) {best=value; choice=i;}
  }
  if(choice>=0) reversiFlips(choice,2,true);
  reversiCount();
  aiPending=false; revPassed=false;
  if(!reversiHasMove(1)) {
    if(reversiHasMove(2)) {aiPending=true; revPassed=true; timer=0;}
    else reversiFinish();
  }
}

static int64_t gcd64(int64_t a,int64_t b) {while(b) {int64_t t=a%b; a=b; b=t;} return a<0?-a:a;}
static Games::Fraction fraction(int64_t n,int64_t d) {
  if(d<0) {n=-n; d=-d;} int64_t g=gcd64(n,d); if(!g) g=1;
  return {int32_t(n/g),int32_t(d/g)};
}
void Games::puzzleNew() {
  int next=random(PUZZLE24_COUNT);
  if(next==puzzleIndex) next=(next+1+random(PUZZLE24_COUNT-1))%PUZZLE24_COUNT;
  puzzleIndex=next; puzzleReset();
}
void Games::puzzleReset() {
  int next=puzzleIndex;
  if(next<0 || next>=PUZZLE24_COUNT) return;
  puzzleFirst=puzzleOperator=-1; puzzleDepth=0;
  puzzleFinished=puzzleHintVisible=false; result=Result::Playing; score=moves=0;
  for(int i=0;i<4;++i) {
    puzzle.values[i]={PUZZLES24[next][i],1}; puzzle.active[i]=true;
    std::snprintf(puzzle.expr[i],sizeof(puzzle.expr[i]),"%d",PUZZLES24[next][i]);
  }
}
void Games::puzzleOp(int op) {
  if(id!=GameId::TwentyFour || puzzleFinished || puzzleFirst<0 || op<0||op>3) return;
  puzzleOperator=op; puzzleHintVisible=false;
}
void Games::puzzleTap(int i) {
  if(id!=GameId::TwentyFour || puzzleFinished || i<0||i>=4 || !puzzle.active[i]) return;
  puzzleHintVisible=false;
  if(puzzleFirst<0 || puzzleOperator<0 || puzzleFirst==i) {
    puzzleFirst=(puzzleFirst==i ? -1 : i); puzzleOperator=-1; return;
  }
  int a=puzzleFirst,b=i,op=puzzleOperator; Fraction x=puzzle.values[a],y=puzzle.values[b];
  if(op==3 && !y.n) return;
  int64_t n=0,d=1;
  if(op==0||op==1) {n=int64_t(x.n)*y.d+(op==0?1:-1)*int64_t(y.n)*x.d; d=int64_t(x.d)*y.d;}
  if(op==2) {n=int64_t(x.n)*y.n; d=int64_t(x.d)*y.d;}
  if(op==3) {n=int64_t(x.n)*y.d; d=int64_t(x.d)*y.n;}
  if(puzzleDepth<3) puzzleHistory[puzzleDepth++]=puzzle;
  puzzle.values[a]=fraction(n,d); puzzle.active[b]=false;
  char expression[64]; const char ops[]="+-*/";
  std::snprintf(expression,sizeof(expression),"(%.27s%c%.27s)",puzzle.expr[a],ops[op],puzzle.expr[b]);
  std::strcpy(puzzle.expr[a],expression); puzzleFirst=puzzleOperator=-1; ++moves;
  int count=0,last=-1; for(int k=0;k<4;++k) if(puzzle.active[k]) {++count; last=k;}
  if(count==1) {
    puzzleFinished=true; Fraction v=puzzle.values[last];
    if(int64_t(v.n)==24LL*v.d) {result=Result::Won; score=24;}
  }
}
void Games::puzzleUndo() {
  if(id!=GameId::TwentyFour || !puzzleDepth) return;
  puzzle=puzzleHistory[--puzzleDepth]; puzzleFirst=puzzleOperator=-1;
  puzzleFinished=puzzleHintVisible=false; result=Result::Playing; if(moves) --moves;
}
const char *Games::puzzleHint() const {return puzzleIndex>=0 ? HINTS24[puzzleIndex] : "";}

void Games::rhythmTap(int pad,uint32_t now) {
  if(id!=GameId::Rhythm || result!=Result::Playing) return;
  if(!rhythmRunning) {
    if(pad<0) {rhythmRunning=true; rhythmDue=now+1800; rhythmNow=now;}
    return;
  }
  if(pad<0||pad>=4||rhythmBeat>=RhythmBeats||rhythmJudged) return;
  int32_t delta=int32_t(now-rhythmDue);
  if(delta < -160 || delta > 160) return;
  rhythmJudged=true;
  if(pad==rhythmTargets[rhythmBeat]) {
    ++rhythmHits; ++rhythmCombo; rhythmBest=std::max(rhythmBest,rhythmCombo); score+=100+std::min(10,rhythmCombo)*10;
  } else rhythmCombo=0;
}
void Games::rhythmTick(uint32_t now) {
  if(id!=GameId::Rhythm || !rhythmRunning || result!=Result::Playing) return;
  rhythmNow=now;
  while(int32_t(now-rhythmDue)>160 && rhythmBeat<RhythmBeats) {
    if(!rhythmJudged) rhythmCombo=0;
    ++rhythmBeat; rhythmJudged=false; rhythmDue+=600;
    if(rhythmBeat==RhythmBeats) {
      rhythmRunning=false; result=rhythmHits>=12 ? Result::Won : Result::Lost; break;
    }
  }
}
void Games::shiftClock(uint32_t delta) {
  if(id==GameId::Reaction && reactionArmed) reactionCueTime+=delta;
  if(id==GameId::Rhythm && rhythmRunning) {rhythmDue+=delta; rhythmNow+=delta;}
}
void Games::advanceExtra(uint32_t ms) {
  switch(id) {
    case GameId::Maze:
      moves+=ms;
      for(uint32_t t=0;t<ms && result==Result::Playing;t+=10) mazeStep(float(std::min<uint32_t>(10,ms-t))/1000.0f);
      break;
    case GameId::Reaction:
      if(reactionState==1) {timer+=ms; if(timer>=reactionDelay) {reactionState=2; reactionArmed=false;}}
      break;
    case GameId::Reversi:
      if(aiPending) {timer+=ms; if(timer>=350) reversiReply();}
      break;
    default: break;
  }
}
