#include "arcade_sound.h"
#include "sound_level.h"
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>
#include <es8311.h>
#include <driver/i2s_std.h>
#include <atomic>
#include <algorithm>

namespace {
// Pin assignment from the Waveshare 2.16 Arduino ES8311 example.
constexpr int Bclk=9, Ws=45, Dout=8, Mclk=42, Amp=46, Rate=16000;
I2SClass bus;
QueueHandle_t queue=nullptr;
SemaphoreHandle_t busLock=nullptr;
std::atomic<bool> ready{false}, enabled{true}, paused{false};
std::atomic<int> volume{40};
bool busRunning=false;
struct Request { GameId game; SoundEvent event; };

bool startBus() {
  if(busRunning) return true;
  bus.setPins(Bclk,Ws,Dout,-1,Mclk);
  busRunning=bus.begin(I2S_MODE_STD,Rate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO,I2S_STD_SLOT_BOTH);
  return busRunning;
}
void stopBus() {
  digitalWrite(Amp,LOW);
  if(busRunning) {bus.end(); busRunning=false;}
}
bool writeFrames(const int16_t *pcm,size_t bytes) {
  size_t written=0;
  return i2s_channel_write(bus.txChan(),pcm,bytes,&written,50)==ESP_OK && written==bytes;
}
// A triangle wave with short attack and release avoids abrupt clicks.
void playPattern(const SoundPattern &pattern,int level) {
  int16_t pcm[128*2]={};
  if(!writeFrames(pcm,sizeof(pcm))) return;
  digitalWrite(Amp,HIGH); delay(4);
  bool ok=true;
  for(int note=0;note<pattern.count && ok;++note) {
    uint32_t phase=0, step=uint32_t((uint64_t(pattern.notes[note].hz)<<32)/Rate);
    int frames=pattern.notes[note].ms*Rate/1000;
    for(int pos=0;pos<frames && ok;) {
      if(paused.load() || !enabled.load() || volume.load()==0) break;
      int n=std::min(128,frames-pos);
      for(int i=0;i<n;++i) {
        int t=pos+i, p=int(phase>>16);
        int wave=p<32768?2*p-32768:98303-2*p;
        int envelope=std::min(256,std::min(t*256/64,(frames-1-t)*256/240));
        int sample=(wave*envelope/256)*soundPeak(level)/32768;
        pcm[2*i]=pcm[2*i+1]=int16_t(sample); phase+=step;
      }
      ok=writeFrames(pcm,n*2*sizeof(int16_t)); pos+=n;
    }
    if(paused.load() || !enabled.load() || volume.load()==0) break;
  }
  std::fill_n(pcm,128*2,0);
  if(ok) {writeFrames(pcm,sizeof(pcm)); delay(35);}
  digitalWrite(Amp,LOW);
}
void soundWorker(void *) {
  Request request;
  for(;;) {
    bool received=xQueueReceive(queue,&request,pdMS_TO_TICKS(250))==pdTRUE;
    xSemaphoreTake(busLock,portMAX_DELAY);
    if(received && !paused.load() && enabled.load() && volume.load()>0) {
      if(startBus()) playPattern(soundPattern(request.game,request.event),volume.load());
      else {ready.store(false); stopBus();}
    } else if(!received || paused.load() || !enabled.load()) stopBus();
    xSemaphoreGive(busLock);
  }
}
void silence() {
  if(queue) xQueueReset(queue);
  if(busLock) {xSemaphoreTake(busLock,portMAX_DELAY); stopBus(); xSemaphoreGive(busLock);}
}
}  // namespace

void soundBegin() {
  pinMode(Amp,OUTPUT); digitalWrite(Amp,LOW);
  Wire.beginTransmission(ES8311_ADDRESS_0);
  if(Wire.endTransmission()!=0 || !startBus()) {stopBus(); return;}
  es8311_handle_t codec=es8311_create(0,ES8311_ADDRESS_0);
  es8311_clock_config_t clock={};
  clock.mclk_from_mclk_pin=true; clock.mclk_frequency=Rate*256; clock.sample_frequency=Rate;
  bool ok=codec && es8311_init(codec,&clock,ES8311_RESOLUTION_16,ES8311_RESOLUTION_16)==ESP_OK &&
          es8311_voice_volume_set(codec,CodecUnityVolume,nullptr)==ESP_OK;
  if(codec) es8311_delete(codec);
  stopBus();
  if(!ok) {Serial.println("Sound: ES8311 initialization failed"); return;}
  queue=xQueueCreate(6,sizeof(Request)); busLock=xSemaphoreCreateMutex();
  if(!queue || !busLock || xTaskCreate(soundWorker,"arcade-sound",4096,nullptr,1,nullptr)!=pdPASS) {
    if(queue) vQueueDelete(queue);
    if(busLock) vSemaphoreDelete(busLock);
    queue=nullptr; busLock=nullptr; return;
  }
  ready.store(true);
}
bool soundAvailable() {return ready.load();}
void soundConfigure(bool on,int level) {
  enabled.store(on); volume.store(std::max(0,std::min(100,level)));
  if(!on || level<=0) silence();
}
void soundPlay(GameId game,SoundEvent event) {
  if(!ready.load() || !enabled.load() || !volume.load() || paused.load() || event==SoundEvent::None) return;
  // Limit repetitive movement sounds while allowing important results through.
  static uint32_t lastMove=0;
  uint32_t now=millis();
  if(event==SoundEvent::Move || event==SoundEvent::Hit) {
    if(now-lastMove<65) return;
    lastMove=now;
  }
  if(event==SoundEvent::Win || event==SoundEvent::Lose || event==SoundEvent::Cue) xQueueReset(queue);
  Request request={game,event}; xQueueSend(queue,&request,0);
}
void soundSuspend() {paused.store(true); silence();}
void soundResume() {paused.store(false);}
