#include "views.h"
#include "ui.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
using namespace ui;

static const char *NAMES[]={"2048","贪吃蛇","俄罗斯方块","推箱子","记忆翻牌","扫雷","井字棋","打砖块",
                           "重力迷宫","反应力挑战","黑白棋","二十四点","节奏点击"};
static const char *TAGS[]={"益智 · 滑动合并","街机 · 躲避障碍","街机 · 消除方块","益智 · 关卡挑战",
                           "记忆 · 配对图案","益智 · 排查地雷","棋类 · 对战电脑","街机 · 接住弹球",
                           "体感 · 倾斜过关","反应 · 速度挑战","棋类 · 翻转棋子","算术 · 组合运算","节奏 · 跟拍点击"};
static const Color ACCENTS[]={GOLD,MINT,VIOLET,CORAL,BLUE,GOLD,MINT,CORAL,BLUE,CORAL,MINT,GOLD,VIOLET};
const char *gameName(GameId id) {return NAMES[std::max(0,std::min(GameCount-1,int(id)))];}

static void tile(int x,int y,int n,Color c) {
  roundRect(x,y,n,n,std::max(3,n/6),c);
  roundRect(x+3,y+3,n-6,std::max(2,n/8),3,mix(c,TEXT,45));
}
static void icon(int id,int x,int y,int n) {
  // Icons use a 64-unit coordinate space.
  auto X=[&](int v){return x+v*n/64;};
  auto Y=[&](int v){return y+v*n/64;};
  auto S=[&](int v){return std::max(1,v*n/64);};
  auto box=[&](int a,int b,int w,int h,Color c){roundRect(X(a),Y(b),S(w),S(h),S(5),c);};
  switch(id) {
    case 0:
      for(int r=0;r<2;++r) for(int c=0;c<2;++c) {
        Color col=(r+c==0)?GOLD:(r+c==1?rgb(0xd69950):rgb(0xa66b37));
        box(3+c*30,3+r*30,26,26,col);
        center(X(16+c*30),Y(16+r*30),r+c==0?"2":r+c==1?"4":"8",n>60?24:20,BG);
      } break;
    case 1:
      box(3,31,15,15,MINT); box(17,31,15,15,MINT); box(31,31,15,15,MINT);
      box(31,18,15,15,MINT); box(31,5,23,19,MINT);
      circle(X(48),Y(11),S(2),BG); circle(X(48),Y(18),S(2),BG);
      circle(X(10),Y(13),S(6),CORAL); break;
    case 2:
      box(2,30,19,19,VIOLET); box(22,30,19,19,VIOLET); box(42,30,19,19,VIOLET); box(22,10,19,19,VIOLET); break;
    case 3:
      box(5,9,54,47,rgb(0x50313b)); circle(X(32),Y(32),S(13),CORAL);
      box(12,16,40,32,rgb(0xb55e54)); line(X(15),Y(19),X(49),Y(45),S(4),GOLD);
      line(X(49),Y(19),X(15),Y(45),S(4),GOLD); break;
    case 4:
      box(3,7,30,48,rgb(0x325f94)); box(29,12,31,48,BLUE);
      symbol(X(34),Y(20),S(22),1,TEXT); break;
    case 5:
      circle(X(32),Y(32),S(17),GOLD);
      for(int i=0;i<4;++i) {const int dx[]={0,1,1,1},dy[]={1,0,1,-1};
        line(X(32-24*dx[i]),Y(32-24*dy[i]),X(32+24*dx[i]),Y(32+24*dy[i]),S(4),GOLD);}
      circle(X(32),Y(32),S(15),GOLD); circle(X(27),Y(27),S(3),TEXT); break;
    case 6:
      line(X(22),Y(4),X(22),Y(60),S(2),MINT); line(X(43),Y(4),X(43),Y(60),S(2),MINT);
      line(X(4),Y(22),X(60),Y(22),S(2),MINT); line(X(4),Y(43),X(60),Y(43),S(2),MINT);
      line(X(7),Y(8),X(17),Y(17),S(3),TEXT); line(X(17),Y(8),X(7),Y(17),S(3),TEXT);
      circle(X(33),Y(33),S(7),TEXT); circle(X(33),Y(33),S(4),BG); break;
    case 7:
      for(int r=0;r<2;++r) for(int c=0;c<3;++c) box(3+c*20,4+r*12,17,9,r?GOLD:CORAL);
      circle(X(41),Y(38),S(5),TEXT); box(10,52,44,7,CORAL); break;
    case 8:
      box(3,3,58,58,EDGE); box(7,7,50,50,PANEL);
      line(X(18),Y(7),X(18),Y(43),S(5),BLUE); line(X(18),Y(43),X(43),Y(43),S(5),BLUE);
      line(X(42),Y(7),X(42),Y(28),S(5),BLUE); circle(X(29),Y(22),S(6),GOLD); break;
    case 9:
      circle(X(32),Y(32),S(26),CORAL); circle(X(32),Y(32),S(20),PANEL);
      line(X(32),Y(32),X(32),Y(17),S(4),TEXT); line(X(32),Y(32),X(43),Y(36),S(4),TEXT);
      box(26,1,12,7,CORAL); break;
    case 10:
      circle(X(24),Y(33),S(20),EDGE); circle(X(24),Y(32),S(18),rgb(0x111722));
      circle(X(43),Y(27),S(18),TEXT); circle(X(40),Y(22),S(12),rgb(0xffffff)); break;
    case 11:
      box(3,6,58,50,GOLD); center(X(32),Y(31),"24",n>60?32:24,BG); break;
    case 12:
      for(int i=0;i<4;++i) box(3+(i%2)*30,3+(i/2)*30,25,25,i==1?VIOLET:EDGE);
      circle(X(44),Y(15),S(5),TEXT); break;
  }
}
static void backdrop() {
  clear(BG);
  // Quiet corner details keep the main playing area clear.
  for(int x=368;x<480;x+=14) for(int y=8;y<64;y+=14) circle(x,y,1,EDGE);
}
void drawMenu(int page, const char *clock, bool connected, const MenuOrder *order) {
  backdrop();
  roundRect(16,14,46,46,14,MINT);
  for(int r=0;r<2;++r) for(int c=0;c<2;++c) roundRect(26+c*13,24+r*13,10,10,3,BG);
  text(74,29,"掌上游乐场",32,TEXT); text(75,54,"POCKET ARCADE",20,MUTED);
  roundRect(338,10,126,54,12,PANEL);
  circle(351,29,4,connected?MINT:EDGE);
  center(411,28,clock,24,TEXT); center(405,52,"联网设置",20,MUTED);
  roundRect(16,76,448,1,0,EDGE);
  int base=page*4;
  for(int k=0;k<4;++k) {
    int slot=base+k, x=16+(k%2)*232, y=90+(k/2)*173;
    if(slot==GameCount) {
      roundRect(x,y,216,161,20,EDGE); roundRect(x+1,y+1,214,159,19,PANEL);
      roundRect(x+12,y+12,79,70,15,mix(PANEL,MINT,35));
      // Three bars with handles represent the order editor.
      for(int r=0;r<3;r++) {
        roundRect(x+24,y+25+r*16,10,10,3,MINT);
        roundRect(x+40,y+28+r*16,36-r*5,4,2,MINT);
      }
      text(x+15,y+106,"编辑排序",32,TEXT); text(x+15,y+140,"自定义游戏顺序",20,MUTED);
      continue;
    }
    if(slot==GameCount+1) {
      roundRect(x,y,216,161,20,EDGE); roundRect(x+1,y+1,214,159,19,PANEL);
      roundRect(x+12,y+12,79,70,15,mix(PANEL,BLUE,35));
      rect(x+25,y+40,13,15,BLUE);
      line(x+37,y+47,x+50,y+33,5,BLUE); line(x+37,y+47,x+50,y+61,5,BLUE);
      circle(x+55,y+47,15,BLUE); circle(x+55,y+47,11,mix(PANEL,BLUE,35));
      text(x+15,y+106,"音效设置",32,TEXT); text(x+15,y+140,"开关与音量",20,MUTED);
      continue;
    }
    if(slot>GameCount) {
      roundRect(x,y,216,161,20,PANEL); roundRect(x+1,y+1,214,159,19,BG);
      continue;
    }
    int id=order?order->ids[slot]:slot;
    Color a=ACCENTS[id];
    roundRect(x,y,216,161,20,EDGE); roundRect(x+1,y+1,214,159,19,PANEL);
    roundRect(x+12,y+12,79,70,15,mix(PANEL,a,35));
    icon(id,x+20,y+15,59);
    char num[16]; std::snprintf(num,sizeof(num),"%02d",slot+1);
    center(x+188,y+24,num,20,MUTED);
    rect(x+167,y+43,32,2,a);
    text(x+15,y+106,NAMES[id],32,TEXT);
    text(x+15,y+140,TAGS[id],20,MUTED);
  }
  roundRect(16,438,62,38,12,PANEL); arrow(47,457,Left,18,page?MINT:MUTED);
  roundRect(402,438,62,38,12,PANEL); arrow(433,457,Right,18,page<MenuPages-1?MINT:MUTED);
  for(int i=0;i<MenuPages;++i) circle(240-(MenuPages-1)*25/2+i*25,457,5,page==i?MINT:EDGE);
}
void drawSoundSettings(bool enabled,int volume,bool available) {
  backdrop();
  button(16,12,88,48,"返回",MUTED); center(240,36,"音效设置",32,TEXT);
  rect(16,76,448,1,EDGE);
  roundRect(20,96,440,320,20,PANEL);
  text(40,131,"游戏音效",24,TEXT);
  button(326,105,112,50,enabled?"已开启":"已关闭",enabled?MINT:MUTED,enabled);
  char value[16]; std::snprintf(value,sizeof(value),"%d%%",volume);
  text(40,197,"音量",24,TEXT); center(394,197,value,24,MINT);
  roundRect(48,224,384,14,7,EDGE);
  if(volume) roundRect(48,224,384*volume/100,14,7,BLUE);
  circle(48+384*volume/100,231,13,TEXT);
  button(48,259,88,46,"－",MUTED); button(344,259,88,46,"＋",MUTED);
  button(138,324,204,58,"试听音效",BLUE,true);
  if(!available) center(240,440,"音频接口不可用",20,CORAL);
  else center(240,440,"设置自动保存",20,MUTED);
}
void drawOrderEditor(const MenuOrder &order,int page,bool saveFailed) {
  backdrop();
  button(16,12,88,48,"取消",MUTED); center(240,36,"编辑游戏顺序",32,TEXT);
  button(376,12,88,48,"重置",MINT); rect(16,76,448,1,EDGE);
  for(int row=0;row<4;row++) {
    int pos=page*4+row, y=90+row*72;
    if(pos>=GameCount) continue;
    roundRect(16,y,448,64,15,PANEL);
    char num[16]; std::snprintf(num,sizeof(num),"%02d",pos+1);
    text(28,y+32,num,20,MUTED); text(69,y+32,gameName(GameId(order.ids[pos])),24,TEXT);
    for(int d=0;d<2;d++) {
      int x=346+d*58; bool enabled=d==0?pos>0:pos<GameCount-1;
      roundRect(x,y+7,50,50,12,enabled?RAISED:BG);
      arrow(x+25,y+32,d==0?Up:Down,20,enabled?MINT:EDGE);
    }
  }
  roundRect(16,382,62,38,12,PANEL); arrow(47,401,Left,18,page?MINT:EDGE);
  roundRect(402,382,62,38,12,PANEL); arrow(433,401,Right,18,page<MenuPages-1?MINT:EDGE);
  char pages[16]; std::snprintf(pages,sizeof(pages),"%d / %d",page+1,MenuPages);
  center(240,401,pages,20,MUTED);
  button(92,430,296,46,saveFailed?"保存失败，重试":"保存顺序",saveFailed?CORAL:MINT,true);
}
static void gameHeader(GameId id) {
  backdrop();
  button(14,12,82,48,"菜单",MUTED);
  center(240,36,gameName(id),32,TEXT);
  button(384,12,82,48,"重开",MUTED);
  rect(16,67,448,1,EDGE);
}
static void numberText(char *buf,size_t n,const char *label,uint32_t value) {
  std::snprintf(buf,n,"%s %lu",label,(unsigned long)value);
}
static void stat(const char *left,const char *right,Color a=MINT) {
  roundRect(16,76,448,36,11,PANEL);
  text(28,94,left,20,a);
  if(right) {int w=textWidth(right,20); text(452-w,94,right,20,MUTED);}
}
static void drawMerge(const Games &g) {
  using namespace layout;
  roundRect(56,116,368,362,18,PANEL);
  const Color colors[]={rgb(0x557083),rgb(0x846d52),rgb(0xb4794b),rgb(0xc28b43),rgb(0xd69b3a),rgb(0xe28547),rgb(0xde6955),rgb(0xc85d76),rgb(0xa766af),rgb(0x806ac4),rgb(0x568bd0)};
  for(int i=0;i<16;++i) {
    int x=MergeX+(i%4)*(MergeCell+MergeGap), y=MergeY+(i/4)*(MergeCell+MergeGap);
    uint32_t v=g.tiles[i];
    if(!v) {roundRect(x,y,MergeCell,MergeCell,14,RAISED); continue;}
    int power=0; for(uint32_t k=v;k>2;k>>=1) ++power;
    Color c=colors[std::min(10,power)]; tile(x,y,MergeCell,c);
    char s[16]; std::snprintf(s,sizeof(s),"%lu",(unsigned long)v);
    center(x+41,y+43,s,v<100?40:v<10000?32:24,TEXT);
  }
}
static void drawSnake(const Games &g) {
  using namespace layout;
  roundRect(64,118,352,357,14,EDGE); roundRect(66,120,348,353,12,PANEL);
  for(int y=0;y<Games::SnakeN;++y) for(int x=0;x<Games::SnakeN;++x)
    roundRect(SnakeX+x*SnakeCell+1,SnakeY+y*SnakeCell+1,17,17,4,((x+y)&1)?PANEL:RAISED);
  if(g.food>=0) {
    int x=SnakeX+(g.food%Games::SnakeN)*SnakeCell+9, y=SnakeY+(g.food/Games::SnakeN)*SnakeCell+10;
    circle(x,y,7,CORAL); line(x,y-5,x+3,y-9,2,MINT);
  }
  for(int i=g.snakeLen-1;i>=0;--i) {
    int x=SnakeX+(g.snake[i]%Games::SnakeN)*SnakeCell, y=SnakeY+(g.snake[i]/Games::SnakeN)*SnakeCell;
    roundRect(x+1,y+1,17,17,i?5:8,i?mix(MINT,PANEL,40):MINT);
    if(!i) {circle(x+9,y+8,2,BG);}
  }
}
static const Color PIECE_COL[]={BLUE,rgb(0x5e8dec),CORAL,GOLD,MINT,VIOLET,rgb(0xe56c9f)};
static void block(int x,int y,int n,Color c) {
  roundRect(x+1,y+1,n-2,n-2,3,c); rect(x+3,y+3,n-6,2,mix(c,TEXT,75));
}
static bool ghostFits(const Games &g,int yy) {
  for(int j=0;j<4;++j) for(int i=0;i<4;++i) if(g.pieceCell(g.piece,g.rotation,i,j)) {
    int x=g.px+i,y=yy+j;
    if(x<0||x>=Games::TW||y>=Games::TH||(y>=0&&g.well[y][x])) return false;
  }
  return true;
}
static void drawTetris(const Games &g) {
  using namespace layout;
  roundRect(20,122,172,332,12,EDGE); rect(TetrisX,TetrisY,160,320,PANEL);
  for(int y=0;y<Games::TH;++y) for(int x=0;x<Games::TW;++x) {
    int sx=TetrisX+x*TetrisCell,sy=TetrisY+y*TetrisCell;
    rect(sx,sy,15,15,((x+y)&1)?PANEL:RAISED);
    if(g.well[y][x]) block(sx,sy,16,PIECE_COL[g.well[y][x]-1]);
  }
  int gy=g.py; while(ghostFits(g,gy+1)) ++gy;
  for(int j=0;j<4;++j) for(int i=0;i<4;++i) if(g.pieceCell(g.piece,g.rotation,i,j)) {
    int x=g.px+i;
    if(gy+j>=0 && gy+j<Games::TH) roundRect(TetrisX+x*16+3,TetrisY+(gy+j)*16+3,10,10,3,EDGE);
    if(g.py+j>=0 && g.py+j<Games::TH) block(TetrisX+x*16,TetrisY+(g.py+j)*16,16,PIECE_COL[g.piece]);
  }
  roundRect(204,122,260,140,16,PANEL);
  text(220,145,"下一个",20,MUTED);
  for(int j=0;j<4;++j) for(int i=0;i<4;++i) if(g.pieceCell(g.nextPiece,0,i,j))
    block(292+i*20,161+j*20,20,PIECE_COL[g.nextPiece]);
  const int xs[]={204,292,380};
  for(int k=0;k<3;++k) {
    roundRect(xs[k],276,84,64,15,EDGE); roundRect(xs[k]+1,277,82,62,14,PANEL);
    if(k==1) center(xs[k]+42,308,"旋转",24,VIOLET);
    else arrow(xs[k]+42,308,k==0?Left:Right,21,VIOLET);
  }
  button(204,352,124,64,"下移",VIOLET); button(340,352,124,64,"落下",VIOLET,true);
  center(334,441,"也可滑动操作",20,MUTED);
}
static void drawStore(const Games &g) {
  using namespace layout;
  roundRect(91,117,298,298,14,EDGE);
  for(int i=0;i<64;++i) {
    int x=StoreX+(i%8)*StoreCell,y=StoreY+(i/8)*StoreCell;
    if(g.room[i]=='#') {
      rect(x,y,36,36,EDGE); roundRect(x+2,y+2,32,31,5,rgb(0x47566a));
      rect(x+5,y+4,26,2,rgb(0x627389)); continue;
    }
    rect(x,y,36,36,((i/8+i%8)&1)?PANEL:RAISED);
    if(g.room[i]=='.') {circle(x+18,y+18,10,GOLD); circle(x+18,y+18,6,PANEL);}
    if(g.boxes[i]) {
      roundRect(x+3,y+3,30,30,5,g.room[i]=='.'?MINT:rgb(0xb57849));
      line(x+9,y+9,x+27,y+27,3,g.room[i]=='.'?BG:GOLD);
      line(x+27,y+9,x+9,y+27,3,g.room[i]=='.'?BG:GOLD);
    }
    if(g.player==i) {circle(x+18,y+18,14,BLUE); circle(x+13,y+15,3,BG); circle(x+23,y+15,3,BG);}
  }
  const int xs[]={74,160,246,332}; const int dirs[]={Left,Up,Down,Right};
  for(int k=0;k<4;++k) {
    roundRect(xs[k],419,74,54,14,PANEL); arrow(xs[k]+37,446,dirs[k],20,CORAL);
  }
}
static const Color CARD_COL[]={MINT,GOLD,BLUE,CORAL,VIOLET,rgb(0xff9874),rgb(0x5bcada),rgb(0xd4adff)};
static void drawMemory(const Games &g) {
  using namespace layout;
  for(int i=0;i<16;++i) {
    int x=CardX+(i%4)*(CardCell+CardGap),y=CardY+(i/4)*(CardCell+CardGap);
    bool face=g.matched[i]||g.firstCard==i||g.secondCard==i;
    if(face) {
      Color c=CARD_COL[g.cards[i]];
      roundRect(x,y,82,82,15,mix(PANEL,c,g.matched[i]?80:38));
      symbol(x+14,y+14,54,g.cards[i],c);
    } else {
      roundRect(x,y,82,82,15,EDGE); roundRect(x+2,y+2,78,78,14,PANEL);
      for(int r=0;r<2;++r) for(int c=0;c<2;++c) roundRect(x+29+c*13,y+29+r*13,9,9,3,EDGE);
    }
  }
}
static const Color NUM_COL[]={MUTED,BLUE,MINT,CORAL,VIOLET,GOLD,rgb(0xffa38c),rgb(0x83d3ea),TEXT};
static void drawMines(const Games &g) {
  using namespace layout;
  for(int i=0;i<81;++i) {
    int x=MineX+(i%9)*(MineCell+MineGap),y=MineY+(i/9)*(MineCell+MineGap);
    if(g.shown[i]) {
      roundRect(x,y,37,37,6,RAISED);
      if(g.mine[i]) {circle(x+18,y+18,10,CORAL); circle(x+15,y+15,3,TEXT);}
      else if(g.nearby[i]) {char s[5]; std::snprintf(s,sizeof(s),"%d",g.nearby[i]); center(x+18,y+18,s,24,NUM_COL[g.nearby[i]]);}
    } else {
      roundRect(x,y,37,37,7,EDGE); roundRect(x+1,y+1,35,34,6,PANEL);
      if(g.flag[i]) {line(x+14,y+9,x+14,y+28,2,TEXT); line(x+14,y+10,x+25,y+15,5,CORAL);}
    }
  }
  if(g.result==Result::Lost) for(int i=0;i<81;++i) if(g.mine[i]&&!g.flag[i]&&!g.shown[i]) {
    int x=MineX+(i%9)*39,y=MineY+(i/9)*39; circle(x+18,y+18,8,GOLD);
  }
}
static void drawTic(const Games &g) {
  using namespace layout;
  for(int i=0;i<9;++i) {
    int x=TicX+(i%3)*(TicCell+TicGap),y=TicY+(i/3)*(TicCell+TicGap);
    roundRect(x,y,106,106,18,PANEL);
    if(g.board[i]==1) {line(x+28,y+28,x+78,y+78,8,MINT); line(x+78,y+28,x+28,y+78,8,MINT);}
    if(g.board[i]==2) {circle(x+53,y+53,32,CORAL); circle(x+53,y+53,24,PANEL);}
  }
  if(g.winning[0]>=0) {
    int a=g.winning[0],b=g.winning[2];
    line(TicX+(a%3)*116+53,TicY+(a/3)*116+53,TicX+(b%3)*116+53,TicY+(b/3)*116+53,4,GOLD);
  }
}
static void drawBreakout(const Games &g) {
  roundRect(16,118,448,352,14,EDGE); roundRect(18,120,444,348,12,PANEL);
  for(int r=0;r<Games::BrickRows;++r) for(int c=0;c<Games::BrickCols;++c) if(g.bricks[r][c]) {
    const Color colors[]={CORAL,GOLD,MINT,BLUE,VIOLET};
    roundRect(25+c*54,136+r*25,50,21,5,colors[r]);
  }
  roundRect(int(g.paddleX)-48,439,96,12,6,MINT);
  circle(int(g.ballX),int(g.ballY),6,TEXT);
  if(!g.ballActive && g.result==Result::Playing) center(240,335,"轻触发球",24,MUTED);
}
static void drawMaze(const Games &g,bool imuReady) {
  using namespace layout;
  roundRect(81,115,318,318,12,EDGE);
  for(int y=0;y<Games::MazeN;++y) for(int x=0;x<Games::MazeN;++x) {
    int xx=MazeX+x*MazeCell,yy=MazeY+y*MazeCell;
    if(g.mazeWall[y*Games::MazeN+x]) {
      rect(xx,yy,28,28,EDGE); roundRect(xx+2,yy+2,24,23,4,rgb(0x40576e));
    } else rect(xx,yy,28,28,((x+y)&1)?PANEL:RAISED);
  }
  int goal=MazeX+(g.mazeGoal%Games::MazeN)*28+14,gy=MazeY+(g.mazeGoal/Games::MazeN)*28+14;
  circle(goal,gy,11,GOLD); circle(goal,gy,7,PANEL); circle(goal,gy,3,GOLD);
  int bx=MazeX+int(g.mazeX*28),by=MazeY+int(g.mazeY*28);
  circle(bx,by+2,9,BLACK); circle(bx,by,8,BLUE); circle(bx-3,by-3,3,TEXT);
  const int xs[]={74,160,246,332},dirs[]={Left,Up,Down,Right};
  for(int k=0;k<4;++k) {roundRect(xs[k],438,74,38,11,PANEL); arrow(xs[k]+37,457,dirs[k],16,BLUE);}
  (void)imuReady;
}
static void drawReaction(const Games &g) {
  Color bg=g.reactionState==2?MINT:g.reactionState==1?rgb(0x50343a):PANEL;
  roundRect(16,120,448,350,22,bg);
  const char *label=g.reactionState==0?"轻触开始":g.reactionState==1?"等待变绿":g.reactionState==2?"立即点击":"本轮成绩";
  center(240,265,label,40,g.reactionState==2?BG:TEXT);
  if(g.reactionState==3) {
    char s[40]; std::snprintf(s,sizeof(s),"%lu ms",(unsigned long)g.reactionLast);
    center(240,321,s,32,MINT); center(240,369,"轻触开始下一轮",20,MUTED);
  } else if(g.reactionState==0) center(240,324,"共 5 轮，变绿后立即点击",20,MUTED);
}
static void drawReversi(const Games &g) {
  using namespace layout;
  roundRect(75,117,330,330,12,EDGE);
  for(int i=0;i<64;++i) {
    int x=RevX+(i%8)*40,y=RevY+(i/8)*40;
    rect(x,y,39,39,((i/8+i%8)&1)?rgb(0x24614f):rgb(0x2b6b58));
    if(g.discs[i]) {
      circle(x+20,y+21,16,rgb(0x173a32));
      circle(x+20,y+19,15,g.discs[i]==1?rgb(0x17202b):rgb(0xe3e8ed));
      circle(x+15,y+14,3,g.discs[i]==1?rgb(0x465364):rgb(0xffffff));
    } else if(!g.aiPending && g.reversiLegal(i,1)) circle(x+20,y+20,5,MINT);
  }
  center(240,462,"点击亮点落子",20,MUTED);
}
static void drawPuzzle(const Games &g) {
  using namespace layout;
  for(int i=0;i<4;++i) {
    int x=PuzzleX+(i%2)*(PuzzleW+PuzzleGapX),y=PuzzleY+(i/2)*(PuzzleH+PuzzleGapY);
    bool selected=g.puzzleFirst==i,active=g.puzzle.active[i];
    roundRect(x,y,PuzzleW,PuzzleH,16,selected?GOLD:EDGE);
    roundRect(x+2,y+2,PuzzleW-4,PuzzleH-4,14,active?PANEL:BG);
    if(active) {
      char value[40]; auto v=g.puzzle.values[i];
      if(v.d==1) std::snprintf(value,sizeof(value),"%ld",(long)v.n);
      else std::snprintf(value,sizeof(value),"%ld/%ld",(long)v.n,(long)v.d);
      center(x+PuzzleW/2,y+35,value,32,selected?GOLD:TEXT);
      center(x+PuzzleW/2,y+74,g.puzzle.expr[i],20,MUTED);
    } else center(x+PuzzleW/2,y+48,"已使用",20,EDGE);
  }
  const char *ops[]={"+","-","*","/"};
  for(int i=0;i<4;++i) button(16+i*114,342,106,52,ops[i],GOLD,g.puzzleOperator==i);
  button(16,409,140,54,"撤销",GOLD); button(170,409,140,54,"换题",GOLD);
  button(324,409,140,54,"提示",GOLD,g.puzzleHintVisible);
}
static void drawRhythm(const Games &g) {
  using namespace layout;
  if(!g.rhythmRunning) {
    roundRect(16,120,448,350,22,PANEL); center(240,245,"跟随节拍点击",32,TEXT);
    center(240,288,"共 20 拍，点击收缩圆环对应的区域",20,MUTED);
    button(145,329,190,62,"开始节拍",VIOLET,true); return;
  }
  int32_t remain=int32_t(g.rhythmDue-g.rhythmNow);
  char s[48]; std::snprintf(s,sizeof(s),"第 %d / %d 拍",std::min(g.rhythmBeat+1,Games::RhythmBeats),Games::RhythmBeats);
  center(240,145,s,20,MUTED);
  for(int i=0;i<4;++i) {
    int x=PadX+(i%2)*(PadW+PadGapX),y=PadY+(i/2)*(PadH+PadGapY);
    bool target=g.rhythmBeat<Games::RhythmBeats && g.rhythmTargets[g.rhythmBeat]==i;
    roundRect(x,y,PadW,PadH,19,target?VIOLET:EDGE);
    Color base=target?mix(PANEL,VIOLET,55):PANEL;
    roundRect(x+2,y+2,PadW-4,PadH-4,17,base);
    int cx=x+PadW/2,cy=y+PadH/2;
    if(target) {
      int r=20+std::max(0,std::min(600,int(remain)))*27/600;
      circle(cx,cy,r,VIOLET); circle(cx,cy,r-3,base);
    }
    char num[4]; std::snprintf(num,sizeof(num),"%d",i+1); center(cx,cy,num,32,target?TEXT:MUTED);
  }
}
void drawGame(const Games &g,uint32_t best,bool imuReady) {
  gameHeader(g.id);
  char a[64],b[64];
  switch(g.id) {
    case GameId::Merge:
      numberText(a,sizeof(a),"得分",g.score); numberText(b,sizeof(b),"最高",best); stat(a,b,GOLD); drawMerge(g); break;
    case GameId::Snake:
      numberText(a,sizeof(a),"得分",g.score); numberText(b,sizeof(b),"最高",best); stat(a,b); drawSnake(g); break;
    case GameId::Tetris:
      numberText(a,sizeof(a),"得分",g.score); numberText(b,sizeof(b),"消行",g.lines); stat(a,b,VIOLET); drawTetris(g); break;
    case GameId::Sokoban:
      std::snprintf(a,sizeof(a),"关卡 %d / %d   步数 %lu",g.level+1,Games::Levels,(unsigned long)g.moves);
      stat(a,nullptr,CORAL); button(340,76,124,36,"撤销",CORAL); drawStore(g); break;
    case GameId::Memory:
      std::snprintf(a,sizeof(a),"配对 %lu / 8",(unsigned long)g.score); numberText(b,sizeof(b),"次数",g.moves); stat(a,b,BLUE); drawMemory(g); break;
    case GameId::Mines: {
      int f=0; for(bool v:g.flag) if(v) ++f;
      std::snprintf(a,sizeof(a),"剩余标记 %d",Games::MineCount-f); stat(a,nullptr,GOLD);
      button(340,76,124,36,g.flagMode?"标记模式":"翻开模式",GOLD,g.flagMode); drawMines(g); break;
    }
    case GameId::TicTacToe:
      stat("你执 X","对手 O",MINT); drawTic(g); break;
    case GameId::Breakout:
      numberText(a,sizeof(a),"得分",g.score); numberText(b,sizeof(b),"生命",g.lives); stat(a,b,CORAL); drawBreakout(g); break;
    case GameId::Maze:
      std::snprintf(a,sizeof(a),"关卡 %d / %d   时间 %.1f s",g.mazeLevel+1,Games::MazeLevels,g.moves/1000.0);
      stat(a,nullptr,BLUE);
      if(imuReady) button(340,76,124,36,"校准",BLUE); else text(356,94,"方向键模式",20,MUTED);
      drawMaze(g,imuReady); break;
    case GameId::Reaction:
      std::snprintf(a,sizeof(a),"轮次 %d / 5",std::min(5,g.reactionRound+1));
      if(g.reactionRound) std::snprintf(b,sizeof(b),"平均 %lu ms",(unsigned long)g.score); else std::snprintf(b,sizeof(b),"等待开始");
      stat(a,b,CORAL); drawReaction(g); break;
    case GameId::Reversi:
      std::snprintf(a,sizeof(a),"黑 %d   白 %d",g.revDark,g.revLight);
      stat(a,g.aiPending?(g.revPassed?"你跳过":"电脑思考中"):(g.revPassed?"电脑跳过":"你来落子"),MINT); drawReversi(g); break;
    case GameId::TwentyFour:
      if(g.puzzleHintVisible) {std::snprintf(a,sizeof(a),"原题解 %s",g.puzzleHint()); stat(a,nullptr,GOLD);}
      else stat(g.puzzleFinished?"结果不是 24，可撤销":"先选数字，再选运算符",nullptr,GOLD);
      drawPuzzle(g); break;
    case GameId::Rhythm:
      std::snprintf(a,sizeof(a),"命中 %d / %d",g.rhythmHits,Games::RhythmBeats);
      std::snprintf(b,sizeof(b),"连击 %d",g.rhythmCombo); stat(a,b,VIOLET); drawRhythm(g); break;
    default: break;
  }
}
void drawModal(const Games &g,Modal m,int levelPage) {
  Color *p=pixels(); if(p) for(int i=0;i<W*H;++i) p[i]=(p[i]>>1)&0x7bef;
  if(m==Modal::Intro && (g.id==GameId::Sokoban || g.id==GameId::Maze)) {
    int count=g.id==GameId::Sokoban?Games::Levels:Games::MazeLevels;
    int selected=g.id==GameId::Sokoban?g.level:g.mazeLevel;
    int pages=(count+LevelPageSize-1)/LevelPageSize;
    levelPage=std::max(0,std::min(levelPage,pages-1));
    roundRect(18,105,444,365,22,EDGE); roundRect(20,107,440,361,20,PANEL);
    center(240,135,"选择关卡",32,TEXT);
    center(240,165,g.id==GameId::Sokoban?"把所有箱子推到圆点上":"倾斜开发板或点击方向键",20,MUTED);
    for(int i=0;i<LevelPageSize;++i) {
      int level=levelPage*LevelPageSize+i;
      if(level>=count) break;
      char num[16]; std::snprintf(num,sizeof(num),"%d",level+1);
      button(41+(i%4)*102,188+(i/4)*55,90,46,num,g.id==GameId::Sokoban?CORAL:BLUE,level==selected);
    }
    roundRect(41,307,80,42,12,RAISED); arrow(81,328,Left,18,levelPage?MINT:EDGE);
    roundRect(359,307,80,42,12,RAISED); arrow(399,328,Right,18,levelPage+1<pages?MINT:EDGE);
    char page[24]; std::snprintf(page,sizeof(page),"%d / %d",levelPage+1,pages);
    center(240,328,page,24,MUTED);
    button(53,391,180,58,"回菜单",MINT); button(247,391,180,58,"开始游戏",MINT,true);
    return;
  }
  roundRect(33,140,414,206,22,EDGE); roundRect(35,142,410,202,20,PANEL);
  const char *title="已暂停",*detail="游戏已暂停",*left="回菜单",*right="继续";
  char b[80];
  if(m==Modal::Intro) {
    static const char *help1[]={"滑动棋盘，合并相同数字","滑动改变方向","左右滑动移动，上滑旋转","滑动或使用方向键推动箱子",
      "翻开两张牌，找到相同图案","轻触翻开，长按标记","点击空格落子，你执 X","左右拖动挡板，轻触发球",
      "倾斜开发板，让小球到达终点","变绿后立即点击屏幕","点击亮点落子，你执黑棋","先选数字，再选运算符","点击收缩圆环对应的区域"};
    static const char *help2[]={"合成 2048 后可继续挑战","吃到食物得分，避开墙壁和自己","使用右侧按钮也可操作","把所有箱子推到圆点上",
      "配对成功后牌会保留","也可切换标记模式","连成一线即可获胜","接住弹球，清除所有砖块",
      "可校准水平位置或点击方向键","共 5 轮，抢跑会结束本局","翻转更多棋子即可获胜","用四个数字计算出 24","共 20 拍，圆环收缩时点击"};
    center(240,166,"玩法说明",32,TEXT);
    center(240,209,help1[int(g.id)],20,MUTED);
    center(240,236,help2[int(g.id)],20,MUTED);
    button(53,263,180,58,"回菜单",MINT); button(247,263,180,58,"开始游戏",MINT,true);
    return;
  }
  if(m==Modal::Restart) {title="重新开始？"; detail="本局进度将重置"; left="取消"; right="重开";}
  if(m==Modal::Result) {
    bool won=g.result==Result::Won;
    title=won?"挑战成功":"本局结束"; detail=won?"做得好！":"再试一次吧"; left="回菜单"; right="再来一次";
    if(g.id==GameId::Merge && won) {title="达成 2048！"; detail="可以继续挑战更大的数字"; right="继续";}
    if(g.id==GameId::Sokoban && won && g.level<Games::Levels-1) {title="关卡完成"; detail="准备进入下一关"; right="下一关";}
    if(g.id==GameId::TicTacToe && g.winning[0]<0) {title="平局"; detail="双方势均力敌";}
    if(g.id==GameId::TicTacToe && g.result==Result::Lost && g.winning[0]>=0) {title="电脑获胜"; detail="再挑战一局";}
    if(g.id==GameId::Maze && won && g.mazeLevel<Games::MazeLevels-1) {title="迷宫完成"; detail="准备进入下一关"; right="下一关";}
    if(g.id==GameId::Reaction) {
      if(won) {title="挑战完成"; std::snprintf(b,sizeof(b),"平均反应 %lu ms",(unsigned long)g.score); detail=b;}
      else {title="抢跑了"; detail="等画面变绿后再点击";}
    }
    if(g.id==GameId::Reversi) {
      title=g.revDark==g.revLight?"平局":won?"黑棋获胜":"白棋获胜";
      std::snprintf(b,sizeof(b),"黑 %d  白 %d",g.revDark,g.revLight); detail=b;
    }
    if(g.id==GameId::TwentyFour && won) {title="计算正确"; detail="准备挑战下一题"; right="下一题";}
    if(g.id==GameId::Rhythm) {
      title=won?"节奏挑战成功":"节奏挑战结束";
      std::snprintf(b,sizeof(b),"命中 %d / %d，最高连击 %d",g.rhythmHits,Games::RhythmBeats,g.rhythmBest); detail=b;
    }
  }
  center(240,177,title,32,TEXT); center(240,224,detail,20,MUTED);
  button(53,263,180,58,left,MINT); button(247,263,180,58,right,MINT,true);
}
