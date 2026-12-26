#pragma once
#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include "day.h"

namespace day {
static Preferences prefs;
static bool opened=false, ntpStarted=false;
static std::atomic<bool> synced{false};
static std::atomic<bool> ntpSynced{false};
static void fromNetwork(timeval *){synced=true;ntpSynced=true;}
static void init(){
  setenv("TZ",ZONE,1);tzset();
  opened=prefs.begin("skylightday",false);
  if(!opened){plan.storageOK=false;return;}
  size_t sz=prefs.getBytesLength("day3");
  if(sz){
    Settings state;
    if(sz==sizeof(state) && prefs.getBytes("day3",&state,sz)==sz)plan.restore(state);
    else plan.storageOK=false;
  }else if(prefs.getBytesLength("day2")){
    LegacySettings old;
    if(prefs.getBytes("day2",&old,sizeof old)!=sizeof old||!old.valid()){plan.storageOK=false;return;}
    Settings state;state.migrate(old);plan.restore(state);
  }
}
static bool save(){
  if(!plan.dirty)return plan.storageOK;
  if(!opened || !plan.storageOK)return false;
  // The one-shot can run without a wall clock. Persist only its settings
  // until the absolute start becomes known.
  Settings saved=plan.s;
  if(!saved.origin){saved.kind=0;saved.hold=0;}
  plan.storageOK=prefs.putBytes("day3",&saved,sizeof(saved))==sizeof(saved);
  plan.dirty=false;
  return plan.storageOK;
}
static uint32_t utc(){
  time_t t=time(nullptr);
  return synced.load() && t>=1704067200 && t<4102444800LL?uint32_t(t):0;
}
static bool setFromUsb(const char* raw){
  if(strlen(raw)!=10 || strspn(raw,"0123456789")!=10)return false;
  uint32_t t=strtoul(raw,nullptr,10);
  if(t<1704067200U||t>=4102444800U)return false;
  timeval tv{time_t(t),0};
  if(settimeofday(&tv,nullptr))return false;
  ntpSynced=false;synced=true;return true;
}
static void update(sky::Radio &r,bool wifi){
  if(!ntpStarted && wifi && WiFi.status()==WL_CONNECTED){
    esp_sntp_set_time_sync_notification_cb(fromNetwork);
    configTzTime(ZONE,"time.cloudflare.com","pool.ntp.org");
    ntpStarted=true;
  }
  static uint32_t prev=0;
  uint32_t ms=millis();
  if((ms-prev)>=100){
    prev=ms;plan.tick(r,utc(),ms);
  }
  save();
}
}
