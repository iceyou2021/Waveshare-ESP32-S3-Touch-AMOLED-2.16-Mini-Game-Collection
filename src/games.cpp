#include "games.h"
#include "sokoban_levels.h"
#include <algorithm>
#include <cstring>
#include <cmath>

uint32_t Games::random(uint32_t n) {
  if (!n) return 0;
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return rng % n;
}
static const int DX[4]={0,1,0,-1}, DY[4]={-1,0,1,0};
static const char *ROOMS[4][Games::SH]={
  {"########","#      #","# .    #","# $    #","# @    #","#      #","#      #","########"},
  {"########","#  .   #","#  $   #","# . $  #","#   @  #","#      #","#      #","########"},
  {"########","# .  . #","# $  $ #","#      #","#  $   #","#  .@  #","#      #","########"},
  {"########","#  .   #","#  $$  #","# #  # #","#  $ . #","# . @  #","#      #","########"}
};

void Games::start(GameId game,int lev) {
  id=game; result=Result::Playing; score=0; moves=0; timer=0; physicsRemainder=0;
  switch(id) {
    case GameId::Merge:
      std::memset(tiles,0,sizeof(tiles)); mergeWon=false; spawnTile(); spawnTile(); break;
    case GameId::Snake:
      snakeLen=4; for(int i=0;i<snakeLen;++i) snake[i]=9*SnakeN+8-i;
      snakeDir=queuedDir=Right; dirQueued=false; snakeFood(); break;
    case GameId::Tetris:
      std::memset(well,0,sizeof(well)); lines=0; bagPos=7;
      nextPiece=drawPiece(); newPiece(); break;
    case GameId::Sokoban:
      level=std::max(0,std::min(lev,Levels-1)); historyCount=0; std::memset(boxes,0,sizeof(boxes));
      for(int y=0;y<SH;++y) for(int x=0;x<SW;++x) {
        int i=y*SW+x; char c=level<4?ROOMS[level][y][x]:EXTRA_ROOMS[level-4][y][x];
        room[i]=c=='#' ? '#' : (c=='.'||c=='*'||c=='+') ? '.' : ' ';
        if(c=='$'||c=='*') boxes[i]=true;
        if(c=='@'||c=='+') player=i;
      }
      break;
    case GameId::Memory:
      for(int i=0;i<16;++i) cards[i]=i/2;
      for(int i=15;i>0;--i) std::swap(cards[i],cards[random(i+1)]);
      std::memset(matched,0,sizeof(matched)); firstCard=secondCard=-1; break;
    case GameId::Mines:
      std::memset(mine,0,sizeof(mine)); std::memset(shown,0,sizeof(shown));
      std::memset(flag,0,sizeof(flag)); std::memset(nearby,0,sizeof(nearby));
      minePlaced=false; flagMode=false; revealed=0; break;
    case GameId::TicTacToe:
      std::memset(board,0,sizeof(board)); for(int &i:winning) i=-1; aiPending=false; break;
    case GameId::Breakout:
      for(auto &row:bricks) for(bool &b:row) b=true;
      lives=3; paddleX=240; resetBall(); break;
    default: startExtra(lev); break;
  }
}

void Games::spawnTile() {
  int empty[16], n=0;
  for(int i=0;i<16;++i) if(!tiles[i]) empty[n++]=i;
  if(n) tiles[empty[random(n)]]=random(10)==0 ? 4 : 2;
}
static int mergeIndex(int dir,int lane,int pos) {
  switch(dir) {
    case Left: return lane*4+pos;
    case Right: return lane*4+3-pos;
    case Up: return pos*4+lane;
    default: return (3-pos)*4+lane;
  }
}
bool Games::mergeMove(int dir) {
  if(id!=GameId::Merge || result!=Result::Playing || dir<0 || dir>3) return false;
  bool changed=false;
  for(int lane=0;lane<4;++lane) {
    uint32_t values[4]={}, out[4]={}; int n=0, k=0;
    for(int j=0;j<4;++j) {uint32_t v=tiles[mergeIndex(dir,lane,j)]; if(v) values[n++]=v;}
    for(int j=0;j<n;++j) {
      uint32_t v=values[j];
      if(j+1<n && v==values[j+1] && v<0x40000000u) {v*=2; ++j; score+=v;}
      out[k++]=v;
    }
    for(int j=0;j<4;++j) {int i=mergeIndex(dir,lane,j); if(tiles[i]!=out[j]) changed=true; tiles[i]=out[j];}
  }
  if(!changed) return false;
  ++moves; spawnTile();
  bool possible=false, reached=false;
  for(int i=0;i<16;++i) {
    if(!tiles[i]) possible=true;
    if(tiles[i]>=2048) reached=true;
    if(i%4<3 && tiles[i]==tiles[i+1]) possible=true;
    if(i<12 && tiles[i]==tiles[i+4]) possible=true;
  }
  if(reached && !mergeWon) {mergeWon=true; result=Result::Won;}
  else if(!possible) result=Result::Lost;
  return true;
}
void Games::continueMerge() {
  if(id!=GameId::Merge || result!=Result::Won) return;
  result=Result::Lost;
  for(int i=0;i<16;++i) {
    if(!tiles[i] || (i%4<3 && tiles[i]==tiles[i+1]) || (i<12 && tiles[i]==tiles[i+4])) {
      result=Result::Playing; return;
    }
  }
}

void Games::snakeFood() {
  bool used[SnakeMax]={};
  for(int i=0;i<snakeLen;++i) used[snake[i]]=true;
  int free=SnakeMax-snakeLen;
  if(free<=0) {food=-1; result=Result::Won; return;}
  int target=random(free);
  for(int i=0;i<SnakeMax;++i) if(!used[i] && target--==0) {food=i; return;}
}
void Games::snakeTurn(int dir) {
  if(id!=GameId::Snake || result!=Result::Playing || dir<0 || dir>3 || dirQueued) return;
  if(dir==snakeDir || ((dir+2)&3)==snakeDir) return;
  queuedDir=dir; dirQueued=true;
}
void Games::snakeStep() {
  if(dirQueued) {snakeDir=queuedDir; dirQueued=false;}
  int x=snake[0]%SnakeN+DX[snakeDir], y=snake[0]/SnakeN+DY[snakeDir];
  if(x<0||y<0||x>=SnakeN||y>=SnakeN) {result=Result::Lost; return;}
  int head=y*SnakeN+x; bool eat=head==food;
  for(int i=0;i<snakeLen-(eat?0:1);++i) if(snake[i]==head) {result=Result::Lost; return;}
  int len=snakeLen+(eat?1:0);
  for(int i=len-1;i>0;--i) snake[i]=snake[i-1];
  snake[0]=head; snakeLen=len;
  if(eat) {score+=10; snakeFood();}
}

// Base masks in a 4x4 grid, with clockwise rotation around the piece's center.
static const uint16_t MASKS[7]={0x00f0,0x0071,0x0074,0x0033,0x0036,0x0072,0x0063};
bool Games::pieceCell(int type,int rot,int x,int y) const {
  if(type<0||type>=7||x<0||y<0||x>=4||y>=4) return false;
  for(int i=0;i<(rot&3);++i) {
    if(type==3) break;
    int n=type==0 ? 4 : 3;
    int old=x; x=y; y=n-1-old;
    if(x<0||y<0||x>=4||y>=4) return false;
  }
  return (MASKS[type] & (1u<<(y*4+x)))!=0;
}
int Games::drawPiece() {
  if(bagPos>=7) {
    for(int i=0;i<7;++i) bag[i]=i;
    for(int i=6;i>0;--i) std::swap(bag[i],bag[random(i+1)]);
    bagPos=0;
  }
  return bag[bagPos++];
}
bool Games::fits(int type,int rot,int x,int y) const {
  for(int j=0;j<4;++j) for(int i=0;i<4;++i) if(pieceCell(type,rot,i,j)) {
    int xx=x+i, yy=y+j;
    if(xx<0||xx>=TW||yy>=TH||(yy>=0 && well[yy][xx])) return false;
  }
  return true;
}
void Games::newPiece() {
  piece=nextPiece; nextPiece=drawPiece(); rotation=0; px=3; py=-2;
  if(!fits(piece,rotation,px,py)) result=Result::Lost;
}
void Games::lockPiece() {
  for(int j=0;j<4;++j) for(int i=0;i<4;++i) if(pieceCell(piece,rotation,i,j)) {
    int x=px+i,y=py+j;
    if(y<0) {result=Result::Lost; return;}
    well[y][x]=piece+1;
  }
  int cleared=0;
  for(int y=TH-1;y>=0;--y) {
    bool full=true; for(int x=0;x<TW;++x) if(!well[y][x]) full=false;
    if(full) {
      ++cleared;
      for(int yy=y;yy>0;--yy) std::memcpy(well[yy],well[yy-1],TW);
      std::memset(well[0],0,TW); ++y;
    }
  }
  static const int points[]={0,100,300,500,800};
  score+=points[cleared]*(1+lines/10); lines+=cleared; newPiece(); timer=0;
}
bool Games::tetrisAction(int a) {
  if(id!=GameId::Tetris || result!=Result::Playing) return false;
  if(a==0||a==2) {
    int nx=px+(a==0?-1:1); if(!fits(piece,rotation,nx,py)) return false;
    px=nx; return true;
  }
  if(a==1) {
    int r=(rotation+1)&3; const int kicks[][2]={{0,0},{-1,0},{1,0},{-2,0},{2,0},{0,-1}};
    for(auto &k:kicks) if(fits(piece,r,px+k[0],py+k[1])) {px+=k[0]; py+=k[1]; rotation=r; return true;}
    return false;
  }
  if(a==3) {
    if(fits(piece,rotation,px,py+1)) {++py; ++score; return true;}
    lockPiece(); return true;
  }
  if(a==4) {
    while(fits(piece,rotation,px,py+1)) {++py; score+=2;}
    lockPiece(); return true;
  }
  return false;
}

bool Games::warehouseMove(int dir) {
  if(id!=GameId::Sokoban || result!=Result::Playing || dir<0||dir>3) return false;
  int x=player%SW+DX[dir], y=player/SW+DY[dir];
  if(x<0||x>=SW||y<0||y>=SH) return false;
  int next=y*SW+x;
  if(room[next]=='#') return false;
  int dest=-1;
  if(boxes[next]) {
    x+=DX[dir]; y+=DY[dir];
    if(x<0||x>=SW||y<0||y>=SH) return false;
    dest=y*SW+x;
    if(room[dest]=='#'||boxes[dest]) return false;
  }
  if(historyCount==128) {
    std::memmove(history,history+1,127*sizeof(Undo)); --historyCount;
  }
  Undo &u=history[historyCount++]; u.player=player; u.moves=moves; std::memcpy(u.boxes,boxes,sizeof(boxes));
  if(dest>=0) {boxes[next]=false; boxes[dest]=true;}
  player=next; ++moves;
  for(int i=0;i<SW*SH;++i) if(boxes[i] && room[i]!='.') return true;
  result=Result::Won; return true;
}
bool Games::warehouseUndo() {
  if(id!=GameId::Sokoban || !historyCount) return false;
  Undo &u=history[--historyCount]; player=u.player; moves=u.moves;
  std::memcpy(boxes,u.boxes,sizeof(boxes)); result=Result::Playing; return true;
}

void Games::memoryTap(int i) {
  if(id!=GameId::Memory || result!=Result::Playing || i<0||i>=16 || matched[i] || firstCard==i || secondCard>=0) return;
  if(firstCard<0) {firstCard=i; return;}
  secondCard=i; ++moves;
  if(cards[firstCard]==cards[secondCard]) {
    matched[firstCard]=matched[secondCard]=true; firstCard=secondCard=-1; ++score;
    if(score==8) result=Result::Won;
  } else timer=0;
}

void Games::placeMines(int safe) {
  int count=0, sx=safe%MN, sy=safe/MN;
  while(count<MineCount) {
    int i=random(MN*MN);
    if(mine[i] || (std::abs(i%MN-sx)<=1 && std::abs(i/MN-sy)<=1)) continue;
    mine[i]=true; ++count;
  }
  for(int i=0;i<MN*MN;++i) if(!mine[i]) {
    int x=i%MN,y=i/MN,n=0;
    for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) {
      int xx=x+dx,yy=y+dy;
      if(xx>=0&&xx<MN&&yy>=0&&yy<MN&&mine[yy*MN+xx]) ++n;
    }
    nearby[i]=n;
  }
  minePlaced=true;
}
void Games::mineTap(int i,bool mark) {
  if(id!=GameId::Mines || result!=Result::Playing || i<0||i>=MN*MN || shown[i]) return;
  if(mark) {
    if(flag[i]) flag[i]=false;
    else {int n=0; for(bool f:flag) if(f) ++n; if(n<MineCount) flag[i]=true;}
    return;
  }
  if(flag[i]) return;
  if(!minePlaced) placeMines(i);
  if(mine[i]) {shown[i]=true; result=Result::Lost; return;}
  int q[MN*MN],head=0,tail=0;
  q[tail++]=i; shown[i]=true;
  while(head<tail) {
    int v=q[head++]; ++revealed; int x=v%MN,y=v/MN;
    if(nearby[v]) continue;
    for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) {
      int xx=x+dx,yy=y+dy;
      if(xx<0||xx>=MN||yy<0||yy>=MN) continue;
      int n=yy*MN+xx;
      if(!shown[n]&&!flag[n]&&!mine[n]) {shown[n]=true; q[tail++]=n;}
    }
  }
  score=revealed;
  if(revealed==MN*MN-MineCount) result=Result::Won;
}

static const int WINS[8][3]={{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
static int winner(const int *b,int *line=nullptr) {
  for(auto &w:WINS) if(b[w[0]] && b[w[0]]==b[w[1]] && b[w[0]]==b[w[2]]) {
    if(line) for(int k=0;k<3;++k) line[k]=w[k];
    return b[w[0]];
  }
  for(int i=0;i<9;++i) if(!b[i]) return 0;
  return 3; // draw
}
static int minimax(int *b,int turn,int depth) {
  int win=winner(b);
  if(win) return win==2 ? 10-depth : win==1 ? depth-10 : 0;
  int best=turn==2 ? -100 : 100;
  for(int i=0;i<9;++i) if(!b[i]) {
    b[i]=turn; int v=minimax(b,3-turn,depth+1); b[i]=0;
    best=turn==2 ? std::max(best,v) : std::min(best,v);
  }
  return best;
}
void Games::ticTap(int i) {
  if(id!=GameId::TicTacToe || result!=Result::Playing || aiPending || i<0||i>=9 || board[i]) return;
  board[i]=1; ++moves;
  int w=winner(board,winning);
  if(w) {result=w==1 ? Result::Won : Result::Lost; return;}
  aiPending=true; timer=0;
}
void Games::ticReply() {
  int best=-100, choice=-1;
  for(int i=0;i<9;++i) if(!board[i]) {
    board[i]=2; int v=minimax(board,1,0); board[i]=0;
    if(v>best) {best=v; choice=i;}
  }
  // Occasionally choose a legal move without searching, so the opponent is beatable.
  if(best<9 && random(4)==0) {
    int available[9],n=0;
    for(int i=0;i<9;++i) if(!board[i]) available[n++]=i;
    if(n) choice=available[random(n)];
  }
  if(choice>=0) board[choice]=2;
  aiPending=false;
  int w=winner(board,winning);
  if(w) result=w==1 ? Result::Won : Result::Lost;
}

void Games::paddle(float x) {paddleX=std::max(66.0f,std::min(414.0f,x)); if(!ballActive) ballX=paddleX;}
void Games::resetBall() {ballActive=false; ballX=paddleX; ballY=429; vx=vy=0; physicsRemainder=0;}
void Games::launch() {
  if(id!=GameId::Breakout || result!=Result::Playing || ballActive) return;
  ballActive=true; vx=random(2) ? 155.0f : -155.0f; vy=-280.0f;
}
void Games::ballStep(float dt) {
  float oldX=ballX,oldY=ballY;
  ballX+=vx*dt; ballY+=vy*dt;
  if(ballX<24) {ballX=24; vx=std::abs(vx);}
  if(ballX>456) {ballX=456; vx=-std::abs(vx);}
  if(ballY<125) {ballY=125; vy=std::abs(vy);}
  if(vy>0 && oldY<=433 && ballY>=433 && ballX>=paddleX-53 && ballX<=paddleX+53) {
    ballY=433; float offset=std::max(-1.0f,std::min(1.0f,(ballX-paddleX)/48));
    float speed=std::min(480.0f,std::sqrt(vx*vx+vy*vy)+8.0f);
    vx=speed*0.8f*offset; vy=-std::sqrt(speed*speed-vx*vx);
    if(std::abs(vx)<45) vx=offset<0 ? -45 : 45;
  }
  for(int r=0;r<BrickRows;++r) for(int c=0;c<BrickCols;++c) if(bricks[r][c]) {
    float l=25+c*54, t=136+r*25, right=l+50, bottom=t+21;
    float nx=std::max(l,std::min(right,ballX)), ny=std::max(t,std::min(bottom,ballY));
    float dx=ballX-nx,dy=ballY-ny;
    if(dx*dx+dy*dy<=36) {
      bricks[r][c]=false; score+=10;
      if(oldX+6<=l || oldX-6>=right) {vx=-vx; ballX=oldX;} else {vy=-vy; ballY=oldY;}
      bool any=false; for(auto &row:bricks) for(bool b:row) if(b) any=true;
      if(!any) result=Result::Won;
      return;
    }
  }
  if(ballY>478) {
    if(--lives<=0) result=Result::Lost;
    else resetBall();
  }
}

void Games::advance(uint32_t ms) {
  if(result!=Result::Playing) return;
  ms=std::min<uint32_t>(ms,100);
  switch(id) {
    case GameId::Snake: {
      timer+=ms; uint32_t interval=std::max(85,190-int(score/50)*8);
      if(timer>=interval) {timer-=interval; snakeStep();} break;
    }
    case GameId::Tetris: {
      timer+=ms; uint32_t interval=std::max(100,700-(lines/10)*60);
      if(timer>=interval) {
        timer=0;
        if(fits(piece,rotation,px,py+1)) ++py; else lockPiece();
      } break;
    }
    case GameId::Memory:
      if(secondCard>=0) {timer+=ms; if(timer>=750) {firstCard=secondCard=-1; timer=0;}} break;
    case GameId::TicTacToe:
      if(aiPending) {timer+=ms; if(timer>=300) ticReply();} break;
    case GameId::Breakout:
      if(ballActive) {
        physicsRemainder+=ms;
        while(physicsRemainder>=8 && ballActive && result==Result::Playing) {
          physicsRemainder-=8; ballStep(0.008f);
        }
      } break;
    default: advanceExtra(ms); break;
  }
}
