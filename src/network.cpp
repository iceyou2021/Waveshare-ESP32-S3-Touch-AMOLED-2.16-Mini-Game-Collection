#include "arcade_network.h"
#include "ota_manifest.h"
#include "ota_parts.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <SensorPCF85063.hpp>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_sntp.h>
#include <mbedtls/sha256.h>
#include <sys/time.h>
#include <atomic>
#include <algorithm>
#include <ctime>
#include <cstring>
#include <memory>
#include <strings.h>

namespace {
NetView view;
Preferences config;
WebServer portal(80);
SensorPCF85063 rtc;
String wifiName, wifiPassword, manifestUrl, portalToken;
bool rtcReady=false, configReady=false, portalActive=false, savePending=false, ntpStarted=false, networkActive=false;
uint32_t portalStarted=0, savedAt=0;
std::atomic<bool> timeSynced{false};
std::atomic<int> downloadProgress{0};
std::atomic<bool> downloadRetrying{false};
portMUX_TYPE jobLock=portMUX_INITIALIZER_UNLOCKED;
enum class Job { Check, Download };
struct JobResult { bool ok=false; ota::Manifest manifest; const char *message=""; };
JobResult jobResult;
bool jobDone=false;
Job jobType;
ota::Manifest offered;
String jobUrl;

bool validTime(time_t t) { return t >= 1704067200 && t < 4102444800LL; }
void onTimeSync(struct timeval *) { timeSynced.store(true); }
void restoreClock() {
  rtcReady=rtc.begin(Wire,15,14);
  if (!rtcReady || !rtc.isClockIntegrityGuaranteed()) return;
  RTC_DateTime d=rtc.getDateTime();
  if(d.getYear()<2024 || d.getYear()>2099 || d.getMonth()<1 || d.getMonth()>12 ||
     d.getDay()<1 || d.getDay()>31 || d.getHour()>23 || d.getMinute()>59 || d.getSecond()>59) return;
  tm t={}; t.tm_year=d.getYear()-1900; t.tm_mon=d.getMonth()-1; t.tm_mday=d.getDay();
  t.tm_hour=d.getHour(); t.tm_min=d.getMinute(); t.tm_sec=d.getSecond();
  // TZ is fixed to UTC+8; convert the RTC's UTC calendar to an epoch.
  time_t local=mktime(&t);
  time_t epoch=local+8*3600;
  if(local==time_t(-1) || !validTime(epoch) || t.tm_mon!=d.getMonth()-1 || t.tm_mday!=d.getDay()) return;
  timeval tv={epoch,0}; settimeofday(&tv,nullptr);
}
void storeClock() {
  time_t now=time(nullptr); tm utc={};
  if(!rtcReady || !validTime(now) || !gmtime_r(&now,&utc)) return;
  rtc.setDateTime(utc);
}
String randomHex(int bytes) {
  String s; char part[3];
  for(int i=0;i<bytes;i++) {snprintf(part,sizeof(part),"%02x",unsigned(esp_random() & 255)); s+=part;}
  return s;
}
void connectWifi() {
  ntpStarted=false;
  if(wifiName.length()) {
    WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
    WiFi.begin(wifiName.c_str(),wifiPassword.c_str());
  } else WiFi.mode(WIFI_OFF);
}
String escapeHtml(const String &s) {
  String out;
  for(size_t i=0;i<s.length();i++) switch(s[i]) {
    case '&': out+="&amp;"; break; case '"': out+="&quot;"; break;
    case '<': out+="&lt;"; break; case '>': out+="&gt;"; break;
    case '\'': out+="&#39;"; break; default: out+=s[i];
  }
  return out;
}
bool portalClient() {
  IPAddress ip=portal.client().remoteIP();
  return portalActive && ip[0]==192 && ip[1]==168 && ip[2]==4 && ip[3]!=0;
}
void serveForm() {
  if(!portalClient()) {portal.send(403,"text/plain","Forbidden"); return;}
  String html=R"HTML(<!doctype html><html lang="zh"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>掌上游乐场联网设置</title><style>body{font:16px system-ui;max-width:34rem;margin:2rem auto;padding:0 1rem;background:#10151e;color:#f1f5fa}label,input,button{display:block;width:100%;box-sizing:border-box}label{margin-top:1.1rem}input,button{font:inherit;padding:.8rem;border-radius:8px;border:1px solid #8294aa}button{margin-top:1.5rem;background:#4ee5bd;color:#10151e}small{color:#9cabbc}</style><h1>联网设置</h1><form method="post" action="/save"><input type="hidden" name="token" value=")HTML";
  html+=portalToken;
  html+=R"HTML("><label>Wi-Fi 名称<input name="ssid" maxlength="32" required value=")HTML";
  html+=escapeHtml(wifiName);
  html+=R"HTML("></label><label>Wi-Fi 密码<input name="pass" type="password" maxlength="63" autocomplete="new-password"><small>开放网络可留空，保存时需重新输入密码。</small></label><label>升级清单 HTTPS 地址<input name="url" type="url" maxlength="768" placeholder="https://raw.githubusercontent.com/.../manifest.txt" value=")HTML";
  html+=escapeHtml(manifestUrl);
  html+=R"HTML("><small>可先留空，之后再设置。</small></label><button>保存并连接</button></form></html>)HTML";
  portal.sendHeader("Cache-Control","no-store"); portal.send(200,"text/html; charset=utf-8",html);
}
void saveForm() {
  if(!portalClient() || portal.arg("token")!=portalToken || savePending) {portal.send(403,"text/plain","Forbidden"); return;}
  String ssid=portal.arg("ssid"), pass=portal.arg("pass"), url=portal.arg("url"); url.trim();
  if(!ssid.length() || ssid.length()>32 || (pass.length() && (pass.length()<8 || pass.length()>63)) ||
     (url.length() && !ota::httpsUrl(url.c_str()))) {
    portal.send(400,"text/plain; charset=utf-8","请检查 Wi-Fi 名称、密码长度和 HTTPS 地址。"); return;
  }
  if(!configReady) {portal.send(500,"text/plain; charset=utf-8","无法保存设置。"); return;}
  wifiName=ssid; wifiPassword=pass; manifestUrl=url;
  config.putString("ssid",wifiName); config.putString("pass",wifiPassword); config.putString("url",manifestUrl);
  portal.send(200,"text/html; charset=utf-8","<meta charset=utf-8><h2>设置已保存</h2><p>请返回开发板查看连接状态。</p>");
  savePending=true; savedAt=millis();
}
void stopPortal(bool reconnect=true) {
  if(!portalActive) return;
  portal.stop(); WiFi.softAPdisconnect(true); portalActive=false; savePending=false;
  memset(view.apPassword,0,sizeof(view.apPassword));
  if(reconnect) connectWifi();
}
bool startPortal() {
  char name[32]; snprintf(name,sizeof(name),"PocketArcade-%04X",unsigned(ESP.getEfuseMac() & 0xffff));
  String password=randomHex(6); portalToken=randomHex(16);
  WiFi.mode(WIFI_AP_STA);
  if(!WiFi.softAP(name,password.c_str())) {connectWifi(); return false;}
  strlcpy(view.apName,name,sizeof(view.apName)); strlcpy(view.apPassword,password.c_str(),sizeof(view.apPassword));
  portalActive=true; portalStarted=millis(); savePending=false;
  portal.begin(); return true;
}

// Redirects are followed only after validating the new URL. The certificate
// bundle and hostname verification remain enabled for every HTTPS connection.
class Https {
  esp_http_client_handle_t client=nullptr;
  std::string current, location;
  static esp_err_t event(esp_http_client_event_t *e) {
    if(e->event_id==HTTP_EVENT_ON_HEADER && e->header_key && e->header_value && !strcasecmp(e->header_key,"Location")) {
      auto *self=static_cast<Https*>(e->user_data);
      if(strlen(e->header_value)<=768) self->location=e->header_value;
    }
    return ESP_OK;
  }
public:
  int64_t length=-1;
  int status=0;
  ~Https() { close(); }
  void close() {if(client) {esp_http_client_close(client); esp_http_client_cleanup(client); client=nullptr;}}
  bool open(const std::string &url) {
    current=url; status=0;
    for(int redirects=0;redirects<=5;redirects++) {
      if(!ota::httpsUrl(current)) return false;
      location.clear();
      esp_http_client_config_t cfg={}; cfg.url=current.c_str(); cfg.timeout_ms=15000;
      cfg.disable_auto_redirect=true; cfg.event_handler=event; cfg.user_data=this;
      cfg.crt_bundle_attach=esp_crt_bundle_attach; cfg.buffer_size=4096;
      client=esp_http_client_init(&cfg);
      if(!client || esp_http_client_open(client,0)!=ESP_OK) {close(); return false;}
      length=esp_http_client_fetch_headers(client);
      status=esp_http_client_get_status_code(client);
      if(length<0) {close(); return false;}
      if(status==200) return true;
      bool redirect=status==301 || status==302 || status==303 || status==307 || status==308;
      close();
      if(!redirect || !ota::httpsUrl(location)) return false;
      current=location;
    }
    return false;
  }
  int read(char *buf,int n) {return esp_http_client_read(client,buf,n);}
  bool complete() {return esp_http_client_is_complete_data_received(client);}
};
bool fetchManifest(const std::string &url,ota::Manifest &manifest) {
  Https h; if(!h.open(url) || h.length>2048) return false;
  std::string body; char buf[256];
  while(body.size()<=2048) {
    int n=h.read(buf,sizeof(buf));
    if(n<0) return false;
    if(n==0) return h.complete() && ota::parseManifest(body,manifest);
    body.append(buf,n);
  }
  return false;
}
const char *downloadSingleImage(const ota::Manifest &m) {
  const esp_partition_t *part=esp_ota_get_next_update_partition(nullptr);
  if(!part || m.size>part->size) return "升级分区不可用";
  Https h; if(!h.open(m.url) || (h.length>0 && uint64_t(h.length)!=m.size)) return "网络下载失败，请重试";
  esp_ota_handle_t handle;
  if(esp_ota_begin(part,m.size,&handle)!=ESP_OK) return "无法写入升级分区";
  mbedtls_sha256_context hash; mbedtls_sha256_init(&hash);
  bool ok=mbedtls_sha256_starts(&hash,0)==0;
  uint32_t total=0; char buf[4096];
  while(ok && total<m.size) {
    int n=h.read(buf,sizeof(buf));
    if(n<=0 || uint32_t(n)>m.size-total) {ok=false; break;}
    ok=mbedtls_sha256_update(&hash,(unsigned char*)buf,n)==0 && esp_ota_write(handle,buf,n)==ESP_OK;
    total+=n; downloadProgress.store(int(uint64_t(total)*100/m.size));
  }
  unsigned char digest[32];
  if(ok) ok=mbedtls_sha256_finish(&hash,digest)==0;
  mbedtls_sha256_free(&hash);
  const char hex[]="0123456789abcdef";
  if(ok) for(int i=0;i<32;i++) if(m.sha256[2*i]!=hex[digest[i]>>4] || m.sha256[2*i+1]!=hex[digest[i]&15]) {ok=false; break;}
  if(!ok) {esp_ota_abort(handle); return "下载或校验失败，请重试";}
  if(esp_ota_end(handle)!=ESP_OK) return "固件校验失败";
  return esp_ota_set_boot_partition(part)==ESP_OK?nullptr:"无法设置启动分区";
}

// Each part is an ordinary HTTPS file. Retry the current part on a broken
// connection, without relying on the server supporting HTTP Range requests.
bool fetchPart(const std::string &url,uint32_t expected,uint8_t *buffer,bool &missing) {
  missing=false;
  if(url.empty() || !expected) return false;
  for(int attempt=0;attempt<5;attempt++) {
    if(WiFi.status()!=WL_CONNECTED) {
      downloadRetrying.store(true);
      WiFi.reconnect();
      for(int wait=0;wait<30 && WiFi.status()!=WL_CONNECTED;wait++) vTaskDelay(pdMS_TO_TICKS(500));
    }
    if(WiFi.status()==WL_CONNECTED) {
      Https h;
      if(h.open(url)) {
        if(h.length<=0 || uint64_t(h.length)==expected) {
          uint32_t received=0;
          while(received<expected) {
            int n=h.read((char*)buffer+received, std::min<uint32_t>(4096,expected-received));
            if(n<=0) break;
            received+=n;
          }
          if(received==expected) {
            char extra;
            if(h.complete() || (h.read(&extra,1)==0 && h.complete())) {
              downloadRetrying.store(false); return true;
            }
          }
          Serial.printf("OTA part read incomplete: %lu/%lu, attempt %d\n",(unsigned long)received,(unsigned long)expected,attempt+1);
        }
      } else if(h.status==404) {
        missing=true; downloadRetrying.store(false); return false;
      }
      Serial.printf("OTA part attempt %d failed, HTTP %d\n",attempt+1,h.status);
    }
    if(attempt<4) {
      downloadRetrying.store(true);
      vTaskDelay(pdMS_TO_TICKS(1000U<<attempt));
    }
  }
  downloadRetrying.store(false);
  return false;
}
const char *downloadImage(const ota::Manifest &m) {
  const esp_partition_t *part=esp_ota_get_next_update_partition(nullptr);
  if(!part || m.size>part->size) return "升级分区不可用";
  auto freeBuffer=[](uint8_t *p){heap_caps_free(p);};
  std::unique_ptr<uint8_t,decltype(freeBuffer)> buffer(
    (uint8_t*)heap_caps_malloc(ota::PartSize,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT),freeBuffer);
  if(!buffer) buffer.reset((uint8_t*)heap_caps_malloc(ota::PartSize,MALLOC_CAP_8BIT));
  if(!buffer) return "内存不足，无法升级";
  bool missing=false;
  uint32_t length=ota::partLength(m.size,0);
  if(!fetchPart(ota::partUrl(m.url,0),length,buffer.get(),missing)) {
    // Existing manifests may point to a single image without part files.
    if(missing) {buffer.reset(); return downloadSingleImage(m);}
    return "网络下载失败，请重试";
  }
  esp_ota_handle_t handle;
  if(esp_ota_begin(part,m.size,&handle)!=ESP_OK) return "无法写入升级分区";
  mbedtls_sha256_context hash; mbedtls_sha256_init(&hash);
  const char *error=mbedtls_sha256_starts(&hash,0)==0?nullptr:"固件校验失败";
  uint32_t total=0;
  for(uint32_t index=0;!error && total<m.size;index++) {
    length=ota::partLength(m.size,index);
    if(index && !fetchPart(ota::partUrl(m.url,index),length,buffer.get(),missing)) {
      error="网络下载失败，请重试"; break;
    }
    if(esp_ota_write(handle,buffer.get(),length)!=ESP_OK) error="固件写入失败";
    else if(mbedtls_sha256_update(&hash,buffer.get(),length)!=0) error="固件校验失败";
    else {total+=length; downloadProgress.store(int(uint64_t(total)*100/m.size));}
  }
  unsigned char digest[32];
  if(!error && mbedtls_sha256_finish(&hash,digest)!=0) error="固件校验失败";
  mbedtls_sha256_free(&hash);
  const char hex[]="0123456789abcdef";
  if(!error) for(int i=0;i<32;i++) if(m.sha256[2*i]!=hex[digest[i]>>4] || m.sha256[2*i+1]!=hex[digest[i]&15]) {
    error="固件校验失败"; break;
  }
  if(error) {esp_ota_abort(handle); return error;}
  if(esp_ota_end(handle)!=ESP_OK) return "固件校验失败";
  return esp_ota_set_boot_partition(part)==ESP_OK?nullptr:"无法设置启动分区";
}
void worker(void *) {
  JobResult result;
  if(jobType==Job::Check) {
    result.ok=fetchManifest(jobUrl.c_str(),result.manifest);
    result.message=result.ok?"":"无法读取或校验升级清单";
  } else {
    const char *error=downloadImage(offered);
    result.ok=!error;
    result.message=error?error:"";
  }
  // Publish the result before setting the flag under the cross-core lock.
  jobResult=result;
  portENTER_CRITICAL(&jobLock); jobDone=true; portEXIT_CRITICAL(&jobLock);
  vTaskDelete(nullptr);
}
void message(const char *s) {view.stage=NetStage::Message; strlcpy(view.message,s,sizeof(view.message));}
void startJob(Job type) {
  jobType=type; jobUrl=manifestUrl; downloadProgress.store(0); downloadRetrying.store(false);
  view.progress=0; view.retrying=false;
  jobResult=JobResult{};
  portENTER_CRITICAL(&jobLock); jobDone=false; portEXIT_CRITICAL(&jobLock);
  view.stage=type==Job::Check?NetStage::Checking:NetStage::Downloading;
  if(xTaskCreate(worker,"arcade-ota",16384,nullptr,1,nullptr)!=pdPASS) message("内存不足，无法启动升级任务");
}
}  // namespace

void networkBegin() {
  setenv("TZ","CST-8",1); tzset(); restoreClock();
  sntp_set_time_sync_notification_cb(onTimeSync);
  configReady=config.begin("arcade-net",false);
  manifestUrl=ota::DefaultManifestUrl;
  if(configReady) {wifiName=config.getString("ssid",""); wifiPassword=config.getString("pass",""); manifestUrl=config.getString("url",ota::DefaultManifestUrl);}
  WiFi.persistent(false);
  portal.on("/",HTTP_GET,serveForm); portal.on("/save",HTTP_POST,saveForm);
  portal.onNotFound([](){portal.send(404,"text/plain","Not found");});
  WiFi.mode(WIFI_OFF);
}
bool networkTick() {
  bool changed=false; uint32_t now=millis();
  if(timeSynced.exchange(false)) {storeClock(); changed=true;}
  if(!networkActive) return changed;
  if(portalActive) {
    portal.handleClient();
    now=millis();
    if(savePending && now-savedAt>1200) {stopPortal(); message("设置已保存，请等待连接"); changed=true;}
    else if(now-portalStarted>600000) {stopPortal(); message("设置时间已结束"); changed=true;}
  }
  bool connected=WiFi.status()==WL_CONNECTED;
  bool configured=wifiName.length()>0, hasUrl=manifestUrl.length()>0;
  if(connected!=view.connected || configured!=view.configured || hasUrl!=view.hasManifest || wifiName!=view.ssid) {
    view.connected=connected; view.configured=configured; view.hasManifest=hasUrl;
    strlcpy(view.ssid,wifiName.c_str(),sizeof(view.ssid)); changed=true;
  }
  if(connected && !ntpStarted) {configTzTime("CST-8","ntp.aliyun.com","pool.ntp.org","time.google.com"); ntpStarted=true;}
  if(view.stage==NetStage::Checking || view.stage==NetStage::Downloading) {
    portENTER_CRITICAL(&jobLock); bool done=jobDone; portEXIT_CRITICAL(&jobLock);
    if(done) {
      if(!jobResult.ok) message(jobResult.message);
      else if(view.stage==NetStage::Checking) {
        if(jobResult.manifest.version<=ota::FirmwareVersion) message("当前已是最新版本或清单版本较旧");
        else {offered=jobResult.manifest; view.version=offered.version; view.size=offered.size; view.stage=NetStage::Offer;}
      } else {view.progress=100; view.stage=NetStage::Ready;}
      changed=true;
    } else if(view.stage==NetStage::Downloading) {
      int progress=downloadProgress.load(); bool retrying=downloadRetrying.load();
      if(view.progress!=progress || view.retrying!=retrying) {
        view.progress=progress; view.retrying=retrying; changed=true;
      }
    }
  }
  return changed;
}
void networkOpen() {
  view.stage=NetStage::Settings; view.progress=0;
  networkActive=true; connectWifi();
}
bool networkCanSuspend() {
  return view.stage!=NetStage::Checking && view.stage!=NetStage::Downloading && view.stage!=NetStage::Ready;
}
void networkSuspend() {
  if(!networkActive) return;
  if(portalActive) {stopPortal(false); view.stage=NetStage::Settings;}
  if(ntpStarted) {esp_sntp_stop(); ntpStarted=false;}
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false,false);
  WiFi.mode(WIFI_OFF);
  view.connected=false; networkActive=false; view.stage=NetStage::Settings;
}
const NetView &networkView() {return view;}
void clockText(char out[6]) {
  time_t now=time(nullptr); tm local={};
  if(!validTime(now) || !localtime_r(&now,&local)) {strcpy(out,"--:--"); return;}
  snprintf(out,6,"%02d:%02d",local.tm_hour,local.tm_min);
}
bool networkTap(int x,int y) {
  bool back=x>=16 && x<104 && y>=12 && y<60;
  if(view.stage==NetStage::Settings) {
    if(back) return true;
    if(x>=48 && x<432 && y>=200 && y<264) {
      if(!configReady) message("无法打开设置存储");
      else if(startPortal()) view.stage=NetStage::Portal;
      else message("无法启动设置热点");
    }
    if(x>=48 && x<432 && y>=278 && y<342) {
      if(!view.connected) message("请先完成联网设置");
      else if(!ota::httpsUrl(manifestUrl.c_str())) message("请先设置升级清单地址");
      else if(!validTime(time(nullptr))) message("请等待网络校时后再试");
      else startJob(Job::Check);
    }
  } else if(view.stage==NetStage::Portal) {
    if(back || (x>=48 && x<432 && y>=404 && y<464)) {stopPortal(); view.stage=NetStage::Settings;}
  } else if(view.stage==NetStage::Offer) {
    if(back || (x>=24 && x<228 && y>=378 && y<444)) view.stage=NetStage::Settings;
    else if(x>=252 && x<456 && y>=378 && y<444) {
      if(!view.connected) message("网络已断开，请重新连接");
      else startJob(Job::Download);
    }
  } else if(view.stage==NetStage::Message) {
    if(back || (x>=48 && x<432 && y>=404 && y<464)) view.stage=NetStage::Settings;
  } else if(view.stage==NetStage::Ready && x>=48 && x<432 && y>=404 && y<464) {
    ESP.restart();
  }
  return false;
}
