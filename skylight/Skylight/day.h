#pragma once
#include <stdint.h>
#include <time.h>
#include <stdlib.h>
#include <initializer_list>

// A local clock chooses the start. Offsets within a running cycle use elapsed
// seconds, even on the two dates on which Zurich changes clocks.
namespace day {
constexpr char ZONE[]="CET-1CEST,M3.5.0/2,M10.5.0/3";
constexpr int DAWN_SEC=1800, BRIGHT_SEC=12*3600, DUSK_SEC=1800;
constexpr int EVENING_SEC=DAWN_SEC+BRIGHT_SEC, END_SEC=EVENING_SEC+DUSK_SEC;
enum Stage:uint8_t { IDLE, DAWN, RELAX_AM, REFRESH_AM, ENERGY_AM, FOCUS,
                     ENERGY_PM, REFRESH_PM, RELAX_PM, DUSK, FINISH };
constexpr int scenes[]={0,5,4,1,2,3,2,1,4,5,9};
constexpr int STEPS=12;   // bounded relative key presses, never a measured percentage
constexpr int INTERVAL=1150;
// Durations are in quarter hours for one half of the day. Focus has two halves.
// The mirrored profile keeps both ramps outside the bright period.
struct Profile {
  uint8_t q[4]={4,4,8,8};
  constexpr int total()const{return q[0]+q[1]+q[2]+q[3];}
  constexpr int evening()const{return DAWN_SEC+total()*1800;}
  constexpr int end()const{return evening()+DUSK_SEC;}
  bool valid()const{return q[0]&&q[1]&&q[2]&&q[3]&&total()<=44;}
  bool operator==(const Profile &b)const{
    for(int i=0;i<4;i++)if(q[i]!=b.q[i])return false;
    return true;
  }
  static constexpr Profile preset(int e){
    return {{4,4,uint8_t(4*e),uint8_t(16-4*e)}};
  }
  // Resize the centre first. If necessary, shorten the longest remaining pair.
  bool adjust(int index,int delta){
    if(index<0){
      if(total()+delta<4||total()+delta>44)return false;
      int j=3;
      if(delta<0&&q[j]==1)for(int i=2;i>=0;i--)if(q[i]>q[j])j=i;
      q[j]+=delta;return true;
    }
    if(index>3||q[index]+delta<1)return false;
    // Alternate left/right for consecutive changes. Walk outwards at a limit.
    const int first=((q[index]-(delta<0))%2)?1:-1;
    for(int d=1;d<=3;d++)for(int side:{first,-first}){
      int j=index+d*side;
      if(j>=0&&j<4&&q[j]-delta>=1){q[index]+=delta;q[j]-=delta;return true;}
    }
    return false;
  }
};
constexpr int offset(int st,const Profile &p){
  if(st<=DAWN)return 0;
  if(st>=DUSK)return st==DUSK?p.evening():p.end();
  const int n=st<=FOCUS?st-RELAX_AM:RELAX_PM-st+1;
  int seconds=0;
  for(int i=0;i<n;i++)seconds+=p.q[i]*900;
  return st<=FOCUS?DAWN_SEC+seconds:p.evening()-seconds;
}
constexpr int offset(int st,int energy=2){return offset(st,Profile::preset(energy));}
static_assert(offset(DUSK)==EVENING_SEC && offset(FINISH)==END_SEC);
inline Stage phaseAt(int age,const Profile &p){
  for(int i=FINISH;i>DAWN;i--)if(age>=offset(i,p))return Stage(i);
  return DAWN;
}
inline Stage phaseAt(int age,int energy=2){return phaseAt(age,Profile::preset(energy));}
inline int minuteAt(time_t when){
  tm t{};localtime_r(&when,&t);return t.tm_hour*60+t.tm_min;
}
inline time_t slotToday(time_t now,int start){
  tm t{};localtime_r(&now,&t);
  t.tm_hour=start/60;t.tm_min=start%60;t.tm_sec=0;
  // Choose the first occurrence in October. A missing March hour moves
  // forward by one hour. Explicitly select the zone for each candidate.
  t.tm_isdst=1;
  tm normal=t;normal.tm_isdst=0;
  time_t summer=mktime(&t);
  return minuteAt(summer)==start?summer:mktime(&normal);
}
struct LegacySettings{
  uint32_t version=0x534b5902, lastSlot=0, origin=0;
  uint16_t start=390;         // 06:30 begins the 30-minute dawn
  uint8_t enabled=0, kind=0; // 1: daily, 2: wake once, 3: bedtime
  uint8_t hold=0, energy=2, cycleEnergy=2, spare=0;
  bool valid()const{return version==0x534b5902 && start<1440 && enabled<=1 &&
    energy>=1 && energy<=3 && cycleEnergy>=1 && cycleEnergy<=3 &&
    kind<=3 && hold<=DUSK && ((kind==0)==(origin==0));}
};
static_assert(sizeof(LegacySettings)==20);
struct Settings:LegacySettings{
  Profile profile, active;
  bool valid()const{return LegacySettings::valid()&&profile.valid()&&active.valid();}
  void migrate(const LegacySettings &old){
    static_cast<LegacySettings&>(*this)=old;
    profile=Profile::preset(energy);active=Profile::preset(cycleEnergy);
  }
};
struct Program {
  Settings s;
  Stage stage=IDLE;
  int localMinute=-1;
  bool storageOK=true, dirty=false;
  uint32_t now=0;
  // Pin an absolute start on first clock sync. Until then an explicit
  // one-shot works from uptime alone, without guessing the time of day.
  uint32_t baseMs=0, lastDateCheck=0, pendingAt=0, issuedAt=0, stepAt=0;
  int age=0,step=0;
  bool waiting=false, pendingBed=false, sentMode=false, seenOn=false;
  uint32_t observed=0;
  void restore(const Settings &p){
    if(p.valid()){s=p;waiting=s.kind!=0;}
    else storageOK=false;
  }
  bool running()const{return s.kind||pendingBed;}
  void stop(){
    if(s.kind||s.origin||s.hold)dirty=true;
    s.kind=s.hold=0;s.origin=0;
    stage=IDLE;pendingBed=waiting=sentMode=seenOn=false;age=step=0;
  }
  void configure(uint16_t start,bool enabled,int energy=0){
    if(energy==0){configure(start,enabled,s.profile);return;}
    if(start>=1440 || energy<1 || energy>3)return;
    configure(start,enabled,Profile::preset(energy));
  }
  void configure(uint16_t start,bool enabled,Profile profile){
    if(start>=1440||!profile.valid())return;
    if(!(s.profile==profile)){
      s.profile=profile;dirty=true;
      for(int e=1;e<=3;e++)if(profile==Profile::preset(e))s.energy=e;
    }
    if(s.start==start && s.enabled==enabled)return;
    if(!enabled && s.enabled)stop();
    s.start=start;s.enabled=enabled;
    // Enabling or editing a timer arms the next occurrence. Never switch
    // the lamp on simply because the new time was earlier today.
    s.lastSlot=0;
    if(enabled&&now){
      time_t slot=slotToday(now,start);
      if(slot+60<=now)s.lastSlot=slot;
    }
    dirty=true;lastDateCheck=0;
  }
  void begin(uint8_t kind,uint32_t ms,uint32_t epoch){
    stop();s.active=s.profile;s.cycleEnergy=s.energy;s.kind=kind;s.origin=epoch;baseMs=ms;
    stage=IDLE;dirty=true;
  }
  // Explicit resume is the only way to rejoin a previously stopped day.
  // A night spanning midnight belongs to yesterday's local start.
  uint32_t currentSlot()const{
    if(!now||!s.enabled)return 0;
    time_t slot=slotToday(now,s.start);
    if(slot>now){
      tm noon{};time_t t=now;localtime_r(&t,&noon);
      noon.tm_hour=12;noon.tm_mday--;noon.tm_isdst=-1;
      slot=slotToday(mktime(&noon),s.start);
    }
    return slot<=now && now-slot<s.profile.end()?uint32_t(slot):0;
  }
  bool canResume()const{
    if(pendingBed)return false;
    if(!s.kind)return currentSlot()!=0;
    if(s.origin)return now>=s.origin && now-s.origin<uint32_t(s.kind==3?DUSK_SEC:s.active.end());
    return age<s.active.end() && stage!=FINISH;
  }
  template<class Radio> bool action(Radio &r,int k,uint32_t ms){
    if(!r.linked())return false;
    if(k==6){
      if(!canResume())return false;
      r.discardAuto();
      if(!s.kind){
        uint32_t slot=currentSlot();
        begin(1,ms,slot);s.lastSlot=slot;
      }
      // Keep the original clock and energy split of any running cycle.
      s.hold=0;waiting=seenOn=false;sentMode=false;dirty=true;
      observed=r.replies();stage=IDLE;step=0;stepAt=ms;
      tick(r,now,ms);
      return true;
    }
    if(k==11){ // Aufstehen, independent of the repeat switch
      r.discardAuto();begin(2,ms,now);return true;
    }
    if(k==12){ // Never wake a dark room to put it to bed.
      r.discardAuto();stop();pendingBed=true;pendingAt=ms;
      observed=r.replies();r.refresh();return true;
    }
    if(k<1||k>10)return false;
    if(pendingBed || stage==FINISH)stop();
    r.discardAuto();
    if(!r.request(k))return false;
    if(k==9)stop();
    else if(s.kind){ // Keep manual brightness or scene until the next phase.
      if(stage==IDLE)stop();
      else {s.hold=stage;dirty=true;}
    }
    return true;
  }
  void clock(uint32_t utc,uint32_t ms){
    now=utc;
    if(!now){localMinute=-1;return;}
    if(s.kind && !s.origin){
      s.origin=now-(ms-baseMs)/1000;dirty=true;
    }
    if(lastDateCheck==now)return;
    bool newMinute=!lastDateCheck || lastDateCheck/60!=now/60;
    lastDateCheck=now;
    if(!newMinute)return;
    localMinute=minuteAt(now);
    if(!s.enabled)return;
    const uint32_t slot=slotToday(now,s.start);
    if(now<slot || slot<=s.lastSlot)return;
    s.lastSlot=slot;dirty=true;
    // Only a small grace for Wi-Fi reconnection, no surprise late starts.
    // Do not repeat the dawn when someone already got up early.
    if(now-slot<300 && !pendingBed &&
       !(s.kind && s.origin && now>=s.origin && now-s.origin<uint32_t(s.kind==3?DUSK_SEC:s.active.end()))){
      begin(1,ms,slot);
    }
  }
  template<class Radio> void tick(Radio &r,uint32_t utc,uint32_t ms){
    if(!r.linked())return;
    clock(utc,ms);
    if(pendingBed){
      if(r.replies()!=observed && r.known){
        pendingBed=false;if(r.power)begin(3,ms,now);
      }else if(ms-pendingAt>10000)pendingBed=false;
      return;
    }
    if(!s.kind)return;
    if(s.origin && !now)return;
    if(s.origin && now<s.origin){if(s.origin-now>120)stop();return;}
    uint32_t elapsed=s.origin?now-s.origin:(ms-baseMs)/1000;
    // A restart after the old day has ended must not affect a new day.
    if(elapsed>uint32_t((s.kind==3?DUSK_SEC:s.active.end())+120)){stop();return;}
    age=int(elapsed)+(s.kind==3?s.active.evening():0);
    Stage next=phaseAt(age,s.active);
    if(waiting){ // After a reboot honour a lamp that was switched off meanwhile.
      if(!r.known)return;
      waiting=false;
      if(!r.power){stop();return;}
      seenOn=true;
    }
    if(stage!=IDLE && r.replies()!=observed && r.known){
      observed=r.replies();
      if(r.power)seenOn=true;
      else if(seenOn || ms-issuedAt>5000 || stage==FINISH){
        r.discardAuto();stop();return;
      }
    }
    if(stage!=next){
      r.discardAuto();stage=next;step=0;sentMode=false;stepAt=ms;
      if(s.hold && s.hold!=stage){s.hold=0;dirty=true;}
    }
    if(s.hold==stage && stage!=FINISH)return;
    if(int32_t(ms-stepAt)<0 || r.pending())return;
    int seconds=age-offset(stage,s.active);
    if(stage==FINISH){
      if(step>=3 || seconds>=90){stop();return;}
      // Explicit off (never toggle). Retry only if power still reads on,
      // or no reply has arrived. The radio polls after each transmission.
      if(r.request(9,true)){
        observed=r.replies();issuedAt=ms;stepAt=ms+10000;step++;
      }
      return;
    }
    if(!sentMode){
      if(!r.request(scenes[stage],true))return;
      observed=r.replies();issuedAt=ms;sentMode=true;stepAt=ms+INTERVAL;
      return;
    }
    int key=0;
    if(stage==DAWN){
      // Remain in Rest for the full 30 min. Approach the lower limit,
      // then spread the brighter presses across the rest of the dawn.
      if(step<STEPS)key=7;
      else if(step<2*STEPS && seconds>=(step-STEPS+1)*(DAWN_SEC-3)/STEPS)key=8;
    }else if(stage<=RELAX_PM){
      // Each native scene resets the panel's own brightness, so repeat
      // the upper-limit request once per scene within the bright window.
      if(step<STEPS)key=8;
    }else if(stage==DUSK){
      // Never send a brighter key during the 30-minute sunset.
      if(step<STEPS && seconds>=(step+1)*DUSK_SEC/(STEPS+1))key=7;
    }
    if(key && r.request(key,true)){step++;stepAt=ms+INTERVAL;}
  }
};
static Program plan;
}
