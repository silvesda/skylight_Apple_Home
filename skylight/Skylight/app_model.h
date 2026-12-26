#pragma once
#include <cstdio>
#include <cstring>
#include "day.h"
#include "status_test.h"

// These functions and the display state run exclusively on the Arduino loop.
namespace mobile {
constexpr uint32_t SCREEN_MS=90000;
constexpr int PORT=8080;
enum Op : uint8_t { STATUS, CONTROL };
struct Request {
  uint32_t seq=0, started=0;
  Op op=STATUS;
  char command[32]={};
};
struct Reply {
  uint32_t seq=0;
  int status=200;
  char json[960]={};
};
struct Screen {
  bool open=false,confirm=false,ready=false,failed=false,enabled=false;
  bool enableRequested=false,disableRequested=false;
  char address[22]={};
  int side=0,signal=0,timeSource=0;
  uint64_t row[33]={};
  uint32_t since=0;
  uint32_t revision=0;
  void enter(){
    open=true;confirm=false;since=millis();enableRequested=true;revision++;
  }
  void leave(){open=confirm=enableRequested=false;revision++;}
  void tap(int x,int y){
    if(y<40 && x<84){leave();return;}
    if(confirm){
      if(y>=205&&y<256){disableRequested=true;leave();}
      else if(y>=264){confirm=false;revision++;}
    }else if(y>=270){if(!enabled){leave();return;}confirm=true;revision++;}
  }
  void expire(){
    if(open && millis()-since>=SCREEN_MS)leave();
  }
};
static Screen screen;
static bool parseSettings(const char *raw,day::Settings &out){
  if(strlen(raw)==14 && strspn(raw,"0123456789")==4 && raw[4]==' ' && strspn(raw+5,"0123456789")==9){
    out.start=atoi(raw);out.enabled=raw[5]-'0';
    for(int i=0;i<4;i++)out.profile.q[i]=(raw[6+2*i]-'0')*10+raw[7+2*i]-'0';
    return out.valid();
  }
  if(strlen(raw)!=8 || strspn(raw,"0123456789")!=4 || raw[4]!=' ' ||
     (raw[5]!='0' && raw[5]!='1') ||raw[6]!=' '||raw[7]<'1'||raw[7]>'3')return false;
  out.start=atoi(raw);out.enabled=raw[5]-'0';out.energy=raw[7]-'0';
  out.profile=day::Profile::preset(out.energy);return out.start<1440;
}
static int nextChange(const day::Program &p){
  if(!p.now || !p.stage || p.stage>=day::FINISH || !p.s.origin)return -1;
  return day::minuteAt(p.s.origin+day::offset(p.stage+1,p.s.active)-
    (p.s.kind==3?p.s.active.evening():0));
}
template<class Radio> static void state(const Radio &r, const day::Program &p,int home,Reply &out){
  int next=-1,tomorrow=0;
  if(!p.running() && p.s.enabled && p.now){
    time_t slot=day::slotToday(p.now,p.s.start);
    if(slot<=p.s.lastSlot || slot+300<=p.now){
      tm noon{};time_t t=p.now; localtime_r(&t,&noon);
      noon.tm_hour=12;noon.tm_mday++;noon.tm_isdst=-1;
      slot=day::slotToday(mktime(&noon),p.s.start);tomorrow=1;
    }
    next=day::minuteAt(slot);
  }
  const auto &v=p.s.profile.q,&a=p.s.active.q;
  int n=snprintf(out.json,sizeof out.json,
    "{\"release\":5,\"resume\":%d,\"signal\":%d,\"last\":%d,\"sync\":%d,"
    "\"power\":%d,\"mode\":%d,\"linked\":%d,\"home\":%d,\"clock\":%d,"
    "\"start\":%d,\"enabled\":%d,\"energy\":%d,\"storage\":%d,\"kind\":%d,"
    "\"stage\":%d,\"hold\":%d,\"age\":%d,\"cycle\":%d,\"bed\":%d,"
    "\"profile\":[%d,%d,%d,%d],\"active\":[%d,%d,%d,%d],"
    "\"next\":%d,\"tomorrow\":%d,\"change\":%d,\"pending\":%d",
    int(p.canResume()),screen.signal,r.lastReplySeconds(),screen.timeSource,
    r.known?int(r.power):-1,int(r.mode),int(r.linked()),home,p.localMinute,
    int(p.s.start),int(p.s.enabled),int(p.s.energy),int(p.storageOK),int(p.s.kind),
    int(p.stage),int(p.s.hold),p.age,int(p.s.cycleEnergy),int(p.pendingBed),
    v[0],v[1],v[2],v[3],a[0],a[1],a[2],a[3],
    next,tomorrow,nextChange(p),int(r.pending()));
  if(n<0||n>=int(sizeof out.json)||r.test.json(out.json+n,sizeof out.json-n)<0)out.status=500;
}
template<class Radio, class Save>
static void dispatch(const Request &q, Reply &out,Radio &r,day::Program &p,int home,Save save,uint32_t ms){
  out.seq=q.seq;
  if(ms-q.started>1800 || !screen.ready || !screen.enabled){out.status=503;return;}
  if(q.op==CONTROL){
    if(!r.linked()){out.status=503;return;}
    const char *c=q.command;
    if(!strncmp(c,"READ ",5)&&strlen(c)==6&&c[5]>='0'&&c[5]<='2'){
      if(p.pendingBed||!r.readStatus(c[5]-'0',p.localMinute)){out.status=429;return;}
    }else if(!strcmp(c,"CLEAR TEST")){
      if(r.test.active()){out.status=429;return;}
      r.test=sky::StatusTest{};
    }else if(c[0]=='K' && c[1]==' ' && strlen(c+2)<=2 && strspn(c+2,"0123456789")==strlen(c+2)){
      int k=atoi(c+2);
      if(k<1||k>12){out.status=400;return;}
      if(k==6&&!p.canResume()){out.status=409;return;}
      if(!p.action(r,k,ms)){out.status=429;return;}
    }else if(c[0]=='D' && c[1]==' ' && (strlen(c)==19||strlen(c)==31)){
      day::Settings next,before;char a[15]={};
      int width=(strlen(c)-3)/2;
      if(c[2+width]!=' '){out.status=400;return;}
      memcpy(a,c+2,width);
      if(!parseSettings(a,next)||!parseSettings(c+3+width,before)){out.status=400;return;}
      if(before.start!=p.s.start||before.enabled!=p.s.enabled||!(before.profile==p.s.profile)){
        out.status=409;return;
      }
      if(!p.storageOK){out.status=507;return;}
      if(!next.enabled&&p.s.enabled)r.discardAuto();
      p.configure(next.start,next.enabled,next.profile);
      if(!save()){out.status=507;return;}
    }else{out.status=400;return;}
  }
  state(r,p,home,out);
}
}
