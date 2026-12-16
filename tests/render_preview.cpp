#include "ui.h"
#include "views.h"
#include "games.h"
#include <cstdio>
#include <cstdint>

// Render the same framebuffer used by the device into portable PPM files.
static uint16_t fb[ui::W*ui::H];
static void save(const char *dir,const char *name) {
  char path[1024]; std::snprintf(path,sizeof(path),"%s/%s.ppm",dir,name);
  FILE *f=std::fopen(path,"wb"); if(!f) return;
  std::fprintf(f,"P6\n480 480\n255\n");
  for(uint16_t p:fb) {
    unsigned char rgb[3]={uint8_t(((p>>11)&31)*255/31),uint8_t(((p>>5)&63)*255/63),uint8_t((p&31)*255/31)};
    std::fwrite(rgb,1,3,f);
  }
  std::fclose(f);
}
int main(int argc,char **argv) {
  if(argc<2) return 1;
  ui::bind(fb);
  for(int page=0;page<MenuPages;++page) {
    char name[16]; std::snprintf(name,sizeof(name),"menu-%d",page+1);
    drawMenu(page,"12:34",true); save(argv[1],name);
  }
  MenuOrder order; order.reset();
  drawOrderEditor(order,0); save(argv[1],"editor");
  drawSoundSettings(true,40,true); save(argv[1],"sound-settings");
  Games levels; levels.start(GameId::Sokoban,11);
  drawGame(levels,0); drawModal(levels,Modal::Intro,1); save(argv[1],"sokoban-levels");
  levels.start(GameId::Maze,9);
  drawGame(levels,0); drawModal(levels,Modal::Intro,1); save(argv[1],"maze-levels");
  const char *names[]={"2048","snake","tetris","sokoban","memory","mines","tic-tac-toe","breakout",
                       "maze","reaction","reversi","twenty-four","rhythm"};
  for(int i=0;i<GameCount;++i) {
    Games g; g.seed(102+i); g.start(GameId(i),i==3?2:0);
    if(i==0) {g.mergeMove(Left); g.mergeMove(Up); g.mergeMove(Right);}
    if(i==2) {g.tetrisAction(4); g.tetrisAction(0); g.tetrisAction(4); g.tetrisAction(2);}
    if(i==4) {g.memoryTap(0); g.memoryTap(1);}
    if(i==5) {g.mineTap(40,false); g.mineTap(12,true);}
    if(i==6) {g.ticTap(0); for(int j=0;j<3;++j) g.advance(100);}
    if(i==7) {g.launch(); for(int j=0;j<8;++j) g.advance(40);}
    if(i==9) {g.reactionTap(0); while(g.reactionState==1) g.advance(100); g.reactionCueShown(100);}
    if(i==10) {g.reversiTap(19); for(int j=0;j<4;++j) g.advance(100);}
    if(i==11) {g.puzzleTap(0); g.puzzleOp(2);}
    if(i==12) {g.rhythmTap(-1,1000); g.rhythmTick(2400);}
    drawGame(g,0); save(argv[1],names[i]);
    if(i==1) {drawModal(g,Modal::Intro); save(argv[1],"instructions");}
  }
}
