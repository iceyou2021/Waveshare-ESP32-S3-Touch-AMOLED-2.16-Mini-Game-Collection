#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Arduino_GFX_Library.h>
#include <TouchDrvCSTXXX.hpp>
#include <SensorQMI8658.hpp>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <cstring>
#include "ui.h"
#include "games.h"
#include "views.h"
#include "menu_order.h"
#include "arcade_network.h"
#include "arcade_sound.h"

// Waveshare ESP32-S3-Touch-AMOLED-2.16, fixed portrait orientation.
static constexpr int LCD_CS=12, LCD_CLK=38, LCD_RST=39;
static constexpr int LCD_D0=4, LCD_D1=5, LCD_D2=6, LCD_D3=7;
static constexpr int I2C_SDA=15, I2C_SCL=14, TP_IRQ=11, TP_RST=40, KEY=18;
static Arduino_ESP32QSPI bus(LCD_CS,LCD_CLK,LCD_D0,LCD_D1,LCD_D2,LCD_D3);
static Arduino_CO5300 display(&bus,LCD_RST,0,480,480,0,0,0,0);
static TouchDrvCSTXXX touch;
static SensorQMI8658 imu;
static Preferences prefs;
static Games game;
static MenuOrder menuOrder, draftOrder;
static uint32_t best[GameCount]={};
static bool inGame=false, netOpen=false, editing=false, soundOpen=false, soundOn=true, editSaveFailed=false, dirty=true, touchReady=false, prefsReady=false, imuReady=false;
static int soundVolume=40;
static char menuClock[6]="--:--";
static uint32_t lastClockCheck=0;
static bool otaConfirmed=false;
static int page=0, editPage=0, levelPage=0;
static Modal modal=Modal::None;
static volatile bool irqPending=false;
static uint32_t lastTick=0,lastFrame=0,lastDynamic=0,lastRetry=0,pausedAt=0,lastImu=0;
static float rawX=0,rawY=0,zeroX=0,zeroY=0;

struct Gesture {
  bool down=false, repeated=false;
  int sx=0,sy=0,x=0,y=0,maxDist=0;
  uint32_t began=0,lastRepeat=0;
} finger;

void IRAM_ATTR touchInterrupt() { irqPending=true; }
// Defer Arduino's automatic OTA confirmation until the display and touch work.
extern "C" bool verifyRollbackLater() { return true; }
static bool takeInterrupt() {
  noInterrupts(); bool p=irqPending; irqPending=false; interrupts(); return p;
}
static bool inside(int x,int y,int l,int t,int w,int h) {
  return x>=l && x<l+w && y>=t && y<t+h;
}
static void saveBest() {
  if(!inGame || int(game.id)>=8) return;
  int i=int(game.id);
  if(game.score>best[i]) {
    best[i]=game.score;
    if(prefsReady) {char key[8]; snprintf(key,sizeof(key),"b%d",i); prefs.putUInt(key,best[i]);}
  }
}
static void enterGame(GameId id,int level=0,bool intro=false) {
  game.start(id,level); inGame=true;
  levelPage=level/LevelPageSize;
  int pos=menuOrder.position(id); if(pos>=0) page=pos/4;
  modal=intro?Modal::Intro:Modal::None;
  if(!intro) soundPlay(id,SoundEvent::Start);
  lastTick=lastDynamic=millis(); dirty=true;
}
static void menu() {
  saveBest(); inGame=false; modal=Modal::None; dirty=true;
}
static void syncResult() {
  if(inGame && modal==Modal::None && game.result!=Result::Playing) {
    saveBest(); modal=Modal::Result; dirty=true;
  }
}
static void openModal(Modal m) {modal=m; pausedAt=millis(); dirty=true;}
static void resumeGame() {
  uint32_t now=millis();
  if(modal==Modal::Intro) soundPlay(game.id,SoundEvent::Start);
  if(modal==Modal::Pause || modal==Modal::Restart) game.shiftClock(now-pausedAt);
  modal=Modal::None; lastTick=now; dirty=true;
}
// Light sleep retains game state. Wi-Fi is stopped during standby and restored
// on wake; an active OTA operation must finish before entering standby.
static void enterStandby() {
  if(!networkCanSuspend()) return;
  if(inGame && modal==Modal::None) openModal(Modal::Pause);
  soundSuspend();
  display.displayOff();
  networkSuspend();
  netOpen=false;
  while(digitalRead(KEY)==LOW) delay(10);
  delay(35);
  bool wakeReady=gpio_wakeup_enable(GPIO_NUM_18,GPIO_INTR_LOW_LEVEL)==ESP_OK &&
                 esp_sleep_enable_gpio_wakeup()==ESP_OK;
  if(wakeReady) {
    while(true) {
      esp_err_t result=esp_light_sleep_start();
      if(result!=ESP_OK) {wakeReady=false; break;}
      if(esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_GPIO) break;
    }
  }
  // Keep the screen off and wait for KEY if the sleep API is unavailable.
  if(!wakeReady) while(digitalRead(KEY)!=LOW) delay(20);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  gpio_wakeup_disable(GPIO_NUM_18);
  while(digitalRead(KEY)==LOW) delay(10);
  delay(35);
  display.displayOn(); display.setBrightness(145);
  soundResume();
  finger=Gesture{}; takeInterrupt();
  lastTick=lastDynamic=millis(); dirty=true;
}
static void editorTap(int x,int y) {
  if(inside(x,y,16,12,88,48)) {editing=false; dirty=true; return;}
  if(inside(x,y,376,12,88,48)) {draftOrder.reset(); editPage=0; editSaveFailed=false; dirty=true; return;}
  for(int row=0;row<4;row++) {
    int pos=editPage*4+row, yy=90+row*72;
    if(pos>=GameCount) continue;
    int dir=inside(x,y,346,yy+7,50,50)?-1:inside(x,y,404,yy+7,50,50)?1:0;
    if(dir && draftOrder.move(pos,dir)) {editPage=(pos+dir)/4; editSaveFailed=false; dirty=true; return;}
  }
  if(inside(x,y,16,382,62,38)) {editPage=std::max(0,editPage-1); dirty=true;}
  if(inside(x,y,402,382,62,38)) {editPage=std::min(MenuPages-1,editPage+1); dirty=true;}
  if(inside(x,y,92,430,296,46)) {
    if(prefsReady && prefs.putBytes("menuorder",draftOrder.ids,sizeof(draftOrder.ids))==sizeof(draftOrder.ids)) {
      menuOrder=draftOrder; editing=false; page=0;
    } else editSaveFailed=true;
    dirty=true;
  }
}
static void calibrate() {zeroX=rawX; zeroY=rawY; game.mazeTilt(0,0); dirty=true;}
static int gameLevel() {return game.id==GameId::Maze?game.mazeLevel:game.id==GameId::Sokoban?game.level:0;}
static void restartGame() {
  if(game.id==GameId::TwentyFour) {game.puzzleReset(); modal=Modal::None; lastTick=millis(); dirty=true;}
  else {saveBest(); enterGame(game.id,gameLevel());}
}
static int gestureDir(int dx,int dy) {
  return abs(dx)>abs(dy) ? (dx>0?Right:Left) : (dy>0?Down:Up);
}
static int gridHit(int x,int y,int ox,int oy,int cell,int gap,int cols,int rows) {
  if(x<ox||y<oy) return -1;
  int xx=x-ox, yy=y-oy, step=cell+gap;
  int col=xx/step,row=yy/step;
  if(col>=cols||row>=rows||xx%step>=cell||yy%step>=cell) return -1;
  return row*cols+col;
}
static int tetrisButton(int x,int y) {
  if(inside(x,y,204,276,84,64)) return 0;
  if(inside(x,y,292,276,84,64)) return 1;
  if(inside(x,y,380,276,84,64)) return 2;
  if(inside(x,y,204,352,124,64)) return 3;
  if(inside(x,y,340,352,124,64)) return 4;
  return -1;
}
static void setSoundSettings(bool on,int volume) {
  soundOn=on; soundVolume=std::max(0,std::min(100,volume));
  soundConfigure(soundOn,soundVolume);
  if(prefsReady) {prefs.putBool("soundOn",soundOn); prefs.putUChar("soundVol",soundVolume);}
  dirty=true;
}
static void soundSlider(int x) {
  int volume=std::max(0,std::min(10,(x-48+19)/38))*10;
  setSoundSettings(soundOn,volume); soundPlay(GameId::Count,SoundEvent::Select);
}
static void soundSettingsTap(int x,int y) {
  if(inside(x,y,16,12,88,48)) {soundOpen=false; dirty=true;}
  else if(inside(x,y,326,105,112,50)) {
    setSoundSettings(!soundOn,soundVolume); soundPlay(GameId::Count,SoundEvent::Select);
  } else if(inside(x,y,32,208,416,46)) soundSlider(x);
  else if(inside(x,y,48,259,88,46)) {setSoundSettings(soundOn,soundVolume-10); soundPlay(GameId::Count,SoundEvent::Select);}
  else if(inside(x,y,344,259,88,46)) {setSoundSettings(soundOn,soundVolume+10); soundPlay(GameId::Count,SoundEvent::Select);}
  else if(inside(x,y,138,324,204,58)) soundPlay(GameId::Count,SoundEvent::Start);
}
static void modalTap(int x,int y) {
  if(modal==Modal::Intro && (game.id==GameId::Sokoban || game.id==GameId::Maze)) {
    int count=game.id==GameId::Sokoban?Games::Levels:Games::MazeLevels;
    for(int i=0;i<LevelPageSize;++i) if(inside(x,y,41+(i%4)*102,188+(i/4)*55,90,46)) {
      int level=levelPage*LevelPageSize+i;
      if(level<count) {game.start(game.id,level); dirty=true;}
      return;
    }
    int pages=(count+LevelPageSize-1)/LevelPageSize;
    if(inside(x,y,41,307,80,42)) {levelPage=std::max(0,levelPage-1); dirty=true;}
    else if(inside(x,y,359,307,80,42)) {levelPage=std::min(pages-1,levelPage+1); dirty=true;}
    else if(inside(x,y,53,391,180,58)) menu();
    else if(inside(x,y,247,391,180,58)) {if(game.id==GameId::Maze) calibrate(); resumeGame();}
    return;
  }
  bool left=inside(x,y,53,263,180,58),right=inside(x,y,247,263,180,58);
  if(!left&&!right) return;
  if(modal==Modal::Intro) {
    if(left) menu(); else {if(game.id==GameId::Maze) calibrate(); resumeGame();}
  } else if(modal==Modal::Pause) {
    if(left) menu(); else resumeGame();
  } else if(modal==Modal::Restart) {
    if(left) resumeGame(); else restartGame();
  } else if(modal==Modal::Result) {
    if(left) {menu(); return;}
    if(game.id==GameId::Merge && game.result==Result::Won) {
      game.continueMerge(); modal=Modal::None; lastTick=millis(); dirty=true;
    } else if(game.id==GameId::Sokoban && game.result==Result::Won && game.level<Games::Levels-1) {
      enterGame(game.id,game.level+1);
    } else if(game.id==GameId::Maze && game.result==Result::Won && game.mazeLevel<Games::MazeLevels-1) {
      enterGame(game.id,game.mazeLevel+1);
    } else if(game.id==GameId::TwentyFour && game.result==Result::Won) {
      game.puzzleNew(); resumeGame();
    } else {saveBest(); enterGame(game.id,gameLevel());}
  }
}
static void tap(int x,int y,bool longPress) {
  if(soundOpen) {soundSettingsTap(x,y); return;}
  if(editing) {editorTap(x,y); return;}
  if(netOpen) {if(networkTap(x,y)) {networkSuspend(); netOpen=false;} dirty=true; return;}
  if(!inGame) {
    if(inside(x,y,332,8,134,58)) {networkOpen(); netOpen=true; dirty=true; return;}
    for(int k=0;k<4;++k) {
      int slot=page*4+k;
      if(slot<=GameCount+1 && inside(x,y,16+(k%2)*232,90+(k/2)*173,216,161)) {
        soundPlay(GameId::Count,SoundEvent::Select);
        if(slot==GameCount) {draftOrder=menuOrder; editPage=0; editSaveFailed=false; editing=true; dirty=true;}
        else if(slot==GameCount+1) {soundOpen=true; dirty=true;}
        else enterGame(GameId(menuOrder.ids[slot]),0,true);
        return;
      }
    }
    if(inside(x,y,16,434,70,46)) {page=std::max(0,page-1); dirty=true;}
    if(inside(x,y,394,434,70,46)) {page=std::min(MenuPages-1,page+1); dirty=true;}
    return;
  }
  if(modal!=Modal::None) {modalTap(x,y); return;}
  if(inside(x,y,14,12,82,48)) {openModal(Modal::Pause); return;}
  if(inside(x,y,384,12,82,48)) {openModal(Modal::Restart); return;}
  switch(game.id) {
    case GameId::Tetris: {
      int a=tetrisButton(x,y);
      if(a>=0) game.tetrisAction(a);
      else if(inside(x,y,26,128,160,320)) game.tetrisAction(1);
      break;
    }
    case GameId::Sokoban:
      if(inside(x,y,340,76,124,36)) game.warehouseUndo();
      else if(y>=419 && y<473) {
        const int xs[]={74,160,246,332}, dirs[]={Left,Up,Down,Right};
        for(int i=0;i<4;++i) if(x>=xs[i]&&x<xs[i]+74) game.warehouseMove(dirs[i]);
      } break;
    case GameId::Memory: {
      int i=gridHit(x,y,layout::CardX,layout::CardY,layout::CardCell,layout::CardGap,4,4);
      game.memoryTap(i); break;
    }
    case GameId::Mines: {
      if(inside(x,y,340,76,124,36)) game.flagMode=!game.flagMode;
      else {
        int i=gridHit(x,y,layout::MineX,layout::MineY,layout::MineCell,layout::MineGap,9,9);
        game.mineTap(i,longPress || game.flagMode);
      } break;
    }
    case GameId::TicTacToe: {
      int i=gridHit(x,y,layout::TicX,layout::TicY,layout::TicCell,layout::TicGap,3,3);
      game.ticTap(i); break;
    }
    case GameId::Breakout:
      if(y>=118) {game.paddle(x); game.launch();} break;
    case GameId::Maze: {
      if(inside(x,y,340,76,124,36) && imuReady) calibrate();
      else if(y>=438 && y<476) {
        const int xs[]={74,160,246,332},dirs[]={Left,Up,Down,Right};
        for(int i=0;i<4;++i) if(x>=xs[i] && x<xs[i]+74) {game.mazeNudge(dirs[i]); soundPlay(game.id,SoundEvent::Move);}
      } break;
    }
    case GameId::Reversi:
      game.reversiTap(gridHit(x,y,layout::RevX,layout::RevY,40,0,8,8)); break;
    case GameId::TwentyFour: {
      for(int i=0;i<4;++i) if(inside(x,y,layout::PuzzleX+(i%2)*(layout::PuzzleW+layout::PuzzleGapX),
          layout::PuzzleY+(i/2)*(layout::PuzzleH+layout::PuzzleGapY),layout::PuzzleW,layout::PuzzleH)) game.puzzleTap(i);
      for(int i=0;i<4;++i) if(inside(x,y,16+i*114,342,106,52)) game.puzzleOp(i);
      if(inside(x,y,16,409,140,54)) game.puzzleUndo();
      if(inside(x,y,170,409,140,54)) game.puzzleNew();
      if(inside(x,y,324,409,140,54)) game.puzzleHintVisible=!game.puzzleHintVisible;
      break;
    }
    default: break;
  }
  dirty=true; syncResult();
}
static void swipe(int dx,int dy,int sx,int sy) {
  if(soundOpen) {if(sy>=205 && sy<255) soundSlider(sx+dx); return;}
  if(editing) {
    if(abs(dx)>abs(dy)) {editPage=std::max(0,std::min(MenuPages-1,editPage+(dx<0?1:-1))); dirty=true;}
    return;
  }
  if(netOpen) return;
  if(!inGame) {if(abs(dx)>abs(dy)) {page=std::max(0,std::min(MenuPages-1,page+(dx<0?1:-1))); dirty=true;} return;}
  if(modal!=Modal::None || sy<118) return;
  int d=gestureDir(dx,dy);
  switch(game.id) {
    case GameId::Merge: game.mergeMove(d); break;
    case GameId::Snake: game.snakeTurn(d); break;
    case GameId::Sokoban: game.warehouseMove(d); break;
    case GameId::Maze: game.mazeNudge(d); soundPlay(game.id,SoundEvent::Move); break;
    case GameId::Tetris: {
      int n=std::max(1,std::min(4,(abs(dx)>abs(dy)?abs(dx):abs(dy))/30));
      if(d==Up) game.tetrisAction(1);
      else if(d==Down) {for(int i=0;i<n;++i) {if(!game.tetrisAction(3)) break;}}
      else {for(int i=0;i<n;++i) game.tetrisAction(d==Left?0:2);}
      break;
    }
    default: break;
  }
  dirty=true; syncResult();
}
static void touchSample(int x,int y,bool pressed) {
  uint32_t now=millis();
  if(pressed) {
    if(!finger.down) {
      finger.down=true; finger.repeated=false; finger.sx=finger.x=x; finger.sy=finger.y=y;
      finger.maxDist=0; finger.began=finger.lastRepeat=now;
      // Time-sensitive games judge the initial contact.
      if(inGame && modal==Modal::None && y>=118 && game.id==GameId::Reaction) {
        game.reactionTap(now); finger.repeated=true; dirty=true; syncResult();
      } else if(inGame && modal==Modal::None && game.id==GameId::Rhythm && y>=118) {
        if(!game.rhythmRunning) {
          if(inside(x,y,145,329,190,62)) {game.rhythmTap(-1,now); finger.repeated=true; dirty=true;}
        } else {
          for(int i=0;i<4;++i) if(inside(x,y,layout::PadX+(i%2)*(layout::PadW+layout::PadGapX),
            layout::PadY+(i/2)*(layout::PadH+layout::PadGapY),layout::PadW,layout::PadH)) {
            game.rhythmTick(now); game.rhythmTap(i,now); finger.repeated=true; dirty=true; syncResult(); break;
          }
        }
      }
    } else {finger.x=x; finger.y=y;}
    finger.maxDist=std::max(finger.maxDist,std::max(abs(x-finger.sx),abs(y-finger.sy)));
    if(inGame && modal==Modal::None && game.id==GameId::Breakout && finger.sy>=118) {
      game.paddle(x); dirty=true;
    }
  } else if(finger.down) {
    finger.down=false;
    if(finger.repeated) return;
    int dx=finger.x-finger.sx,dy=finger.y-finger.sy;
    if(finger.maxDist>=27 && (abs(dx)>=27||abs(dy)>=27)) swipe(dx,dy,finger.sx,finger.sy);
    else if(finger.maxDist<27) tap(finger.sx,finger.sy,now-finger.began>=550);
  }
}
static bool initTouch() {
  touch.setPins(TP_RST,TP_IRQ);
  if(!touch.begin(Wire,CST92XX_SLAVE_ADDRESS,I2C_SDA,I2C_SCL)) return false;
  touch.setMaxCoordinates(480,480); touch.setSwapXY(true); touch.setMirrorXY(true,false);
  pinMode(TP_IRQ,INPUT_PULLUP); attachInterrupt(digitalPinToInterrupt(TP_IRQ),touchInterrupt,FALLING);
  Serial.printf("Touch: %s\n",touch.getModelName()); return true;
}
static void readImu(uint32_t now) {
  if(!imuReady || now-lastImu<12) return;
  lastImu=now; float x,y,z;
  if(imu.getDataReady() && imu.getAccelerometer(x,y,z)) {
    // QMI8658 axes in the fixed display orientation, converted to downhill motion.
    rawX=rawX*0.65f-x*0.35f; rawY=rawY*0.65f+y*0.35f;
    if(inGame && game.id==GameId::Maze) game.mazeTilt((rawX-zeroX)*1.8f,(rawY-zeroY)*1.8f);
  }
}
void setup() {
  Serial.begin(115200); pinMode(KEY,INPUT_PULLUP);
  Wire.begin(I2C_SDA,I2C_SCL);
  if(!display.begin()) {Serial.println("Display init failed"); while(true) delay(1000);}
  bus.writeC8D8(0x36,0xA0); display.setBrightness(145);
  auto *fb=(ui::Color*)heap_caps_malloc(ui::W*ui::H*sizeof(ui::Color),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!fb) {
    display.fillScreen(0); display.setTextColor(0xffff); display.setCursor(20,30);
    display.println("PSRAM required"); Serial.println("PSRAM allocation failed"); while(true) delay(1000);
  }
  ui::bind(fb);
  touchReady=initTouch();
  imuReady=imu.begin(Wire,QMI8658_L_SLAVE_ADDRESS,I2C_SDA,I2C_SCL);
  if(imuReady) {
    int configured=imu.configAccelerometer(SensorQMI8658::ACC_RANGE_4G,SensorQMI8658::ACC_ODR_125Hz,SensorQMI8658::LPF_MODE_2);
    imuReady=configured==0 && imu.enableAccelerometer();
  }
  Serial.printf("IMU: %s\n",imuReady?"QMI8658 ready":"unavailable");
  prefsReady=prefs.begin("pocketarcade",false);
  menuOrder.reset();
  if(prefsReady && prefs.getBytesLength("menuorder")==sizeof(menuOrder.ids)) {
    MenuOrder stored;
    if(prefs.getBytes("menuorder",stored.ids,sizeof(stored.ids))==sizeof(stored.ids) && stored.valid()) menuOrder=stored;
  }
  if(prefsReady) for(int i=0;i<8;++i) {char key[8]; snprintf(key,sizeof(key),"b%d",i); best[i]=prefs.getUInt(key,0);}
  if(prefsReady) {soundOn=prefs.getBool("soundOn",true); soundVolume=std::min(100,int(prefs.getUChar("soundVol",40)));}
  networkBegin(); clockText(menuClock);
  soundBegin(); soundConfigure(soundOn,soundVolume);
  game.seed(esp_random()); lastTick=lastDynamic=millis();
}
void loop() {
  bool trackSound=inGame && modal==Modal::None;
  SoundSnapshot before;
  if(trackSound) before=soundSnapshot(game);
  uint32_t now=millis(), dt=now-lastTick; lastTick=now;
  if(networkTick() && !inGame) dirty=true;
  if(now-lastClockCheck>=500) {
    lastClockCheck=now; char current[6]; clockText(current);
    if(strcmp(current,menuClock)!=0) {strcpy(menuClock,current); if(!inGame) dirty=true;}
  }
  if(!touchReady) {
    if(now-lastRetry>3000) {lastRetry=now; touchReady=initTouch(); dirty=true;}
    if(dirty) {
      ui::clear(ui::BG); ui::center(240,200,"触摸初始化失败",32,ui::CORAL);
      ui::center(240,250,"正在重试",24,ui::MUTED);
      display.draw16bitRGBBitmap(0,0,ui::pixels(),480,480); dirty=false;
    }
    delay(20); return;
  }
  if(inGame && game.id==GameId::Maze) readImu(now);
  if(takeInterrupt()) {
    int16_t x[2]={},y[2]={};
    bool pressed=touch.getPoint(x,y,2)>0;
    if(pressed && (x[0]<0||x[0]>=480||y[0]<0||y[0]>=480)) pressed=false;
    touchSample(x[0],y[0],pressed);
  }
  // Repeat the movement buttons while held in Tetris.
  if(finger.down && inGame && modal==Modal::None && game.id==GameId::Tetris && finger.maxDist<20) {
    int a=tetrisButton(finger.sx,finger.sy);
    if((a==0||a==2||a==3) && now-finger.began>=380 && now-finger.lastRepeat>=115) {
      game.tetrisAction(a); finger.repeated=true; finger.lastRepeat=now; dirty=true;
    }
  }
  // Key3 enters standby. Press Key3 again to wake.
  static bool rawKey=false,stableKey=false; static uint32_t keyChanged=0;
  bool keyDown=digitalRead(KEY)==LOW;
  if(keyDown!=rawKey) {rawKey=keyDown; keyChanged=now;}
  if(rawKey!=stableKey && now-keyChanged>=35) {
    stableKey=rawKey;
    if(stableKey) {enterStandby(); return;}
  }
  if(inGame && modal==Modal::None) {
    int oldHead=game.snake[0],oldY=game.py,oldPiece=game.piece,oldLines=game.lines;
    int oldCard=game.secondCard,oldReaction=game.reactionState,oldDark=game.revDark;
    bool oldAi=game.aiPending; float oldX=game.mazeX,oldYPos=game.mazeY;
    game.advance(dt);
    if(game.id==GameId::Rhythm) game.rhythmTick(now);
    syncResult();
    if((game.id==GameId::Snake && oldHead!=game.snake[0]) ||
       (game.id==GameId::Tetris && (oldY!=game.py || oldPiece!=game.piece || oldLines!=game.lines)) ||
       (game.id==GameId::Memory && oldCard!=game.secondCard) ||
       (game.id==GameId::TicTacToe && oldAi!=game.aiPending) ||
       (game.id==GameId::Reversi && (oldAi!=game.aiPending || oldDark!=game.revDark)) ||
       (game.id==GameId::Reaction && oldReaction!=game.reactionState) ||
       (game.id==GameId::Maze && (abs(oldX-game.mazeX)>0.0001f || abs(oldYPos-game.mazeY)>0.0001f))) dirty=true;
    if(game.id==GameId::Breakout && game.ballActive && now-lastDynamic>=33) {
      dirty=true; lastDynamic=now;
    }
    if(game.id==GameId::Rhythm && game.rhythmRunning && now-lastDynamic>=33) {dirty=true; lastDynamic=now;}
    if(game.id==GameId::Maze && now-lastDynamic>=250) {dirty=true; lastDynamic=now;}
  }
  if(trackSound && inGame && before.id==game.id) soundPlay(game.id,soundChange(before,soundSnapshot(game)));
  if(dirty && now-lastFrame>=25) {
    if(inGame) {drawGame(game,best[int(game.id)],imuReady); if(modal!=Modal::None) drawModal(game,modal,levelPage);}
    else if(editing) drawOrderEditor(draftOrder,editPage,editSaveFailed);
    else if(soundOpen) drawSoundSettings(soundOn,soundVolume,soundAvailable());
    else if(netOpen) drawNetwork(networkView());
    else drawMenu(page,menuClock,networkView().connected,&menuOrder);
    display.draw16bitRGBBitmap(0,0,ui::pixels(),480,480);
    if(!otaConfirmed && touchReady) {
      esp_ota_img_states_t state;
      const esp_partition_t *running=esp_ota_get_running_partition();
      if(!running || esp_ota_get_state_partition(running,&state)!=ESP_OK || state!=ESP_OTA_IMG_PENDING_VERIFY ||
         esp_ota_mark_app_valid_cancel_rollback()==ESP_OK) otaConfirmed=true;
    }
    if(inGame && modal==Modal::None) game.reactionCueShown(millis());
    dirty=false; lastFrame=millis();
  }
  delay(3);
}
