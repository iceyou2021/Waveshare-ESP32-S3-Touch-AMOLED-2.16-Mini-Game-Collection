#include "arcade_network.h"
#include "ota_manifest.h"
#include "ota_retry.h"
#include "ui.h"
#include <cstdio>
using namespace ui;

void drawNetwork(const NetView &v) {
  clear(BG);
  if(v.stage==NetStage::Settings || v.stage==NetStage::Portal || v.stage==NetStage::Offer || v.stage==NetStage::Message)
    button(16,12,88,48,"返回",MUTED);
  center(240,36,"联网与升级",32,TEXT);
  rect(16,76,448,1,EDGE);
  char clock[6]; clockText(clock);
  char buf[64];
  switch(v.stage) {
    case NetStage::Settings:
      roundRect(16,90,448,94,16,PANEL);
      text(32,114,v.connected?"网络已连接":"网络未连接",24,v.connected?MINT:CORAL);
      center(401,115,clock,24,TEXT);
      text(32,151,v.hasManifest?"升级清单已设置":"升级清单未设置",20,MUTED);
      button(48,200,384,64,"联网设置",MINT,true);
      button(48,278,384,64,"检查更新",BLUE);
      snprintf(buf,sizeof(buf),"当前版本 v%lu",(unsigned long)ota::FirmwareVersion);
      center(240,386,buf,24,TEXT);
      center(240,432,"联网后可自动校时",20,MUTED);
      break;
    case NetStage::Portal:
      center(240,103,"手机连接以下热点",24,TEXT);
      roundRect(20,125,440,152,16,PANEL);
      center(240,151,v.apName,24,MINT);
      center(240,190,v.apPassword,32,TEXT);
      center(240,233,"浏览器打开 192.168.4.1",24,BLUE);
      center(240,312,"填写 Wi-Fi 和升级清单地址",20,MUTED);
      center(240,348,"热点将在 10 分钟后关闭",20,MUTED);
      button(48,404,384,60,"完成 / 返回",MINT);
      break;
    case NetStage::Checking:
      center(240,190,"正在检查更新",32,MINT);
      snprintf(buf,sizeof(buf),"%d / %d",v.checkAttempt,ota::ManifestAttempts);
      center(240,240,buf,24,TEXT);
      center(240,283,!v.connected?"正在连接 Wi-Fi":v.checkingTime?"正在网络校时":
             v.checkingMirror?"正在尝试备用地址":v.checkAttempt>1?"网络重试中，请稍候":"请保持网络连接",20,MUTED);
      break;
    case NetStage::Offer:
      snprintf(buf,sizeof(buf),"发现新版本 v%lu",(unsigned long)v.version);
      center(240,150,buf,32,MINT);
      snprintf(buf,sizeof(buf),"固件大小 %.1f MB",double(v.size)/(1024*1024));
      center(240,211,buf,24,TEXT);
      center(240,282,"升级期间请勿断电",24,GOLD);
      if(v.fromMirror) center(240,325,"备用清单可能较旧",20,MUTED);
      button(24,378,204,66,"取消",MUTED);
      button(252,378,204,66,"确认升级",MINT,true);
      break;
    case NetStage::Downloading:
      center(240,156,"正在下载并校验",32,MINT);
      roundRect(32,216,416,26,13,PANEL);
      if(v.progress>0) roundRect(32,216,416*v.progress/100,26,13,MINT);
      snprintf(buf,sizeof(buf),"%d%%",v.progress); center(240,282,buf,32,TEXT);
      center(240,344,v.retrying?"网络重试中，请稍候":"请勿断电",24,GOLD);
      break;
    case NetStage::Ready:
      center(240,180,"升级文件已校验",32,MINT);
      center(240,235,"重启后进入新版本",24,MUTED);
      button(48,404,384,60,"重启升级",MINT,true);
      break;
    case NetStage::Message:
      center(240,185,v.message,20,TEXT);
      button(48,404,384,60,"返回设置",MINT);
      break;
  }
}
