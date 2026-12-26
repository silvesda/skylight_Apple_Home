#include <cassert>
#include <cstdio>
#include "day.h"
using namespace day;
struct Lamp {
  bool power=true,known=true;
  int last=0;
  bool linked(){return true;}
  uint32_t replies(){return 0;}
  bool pending(){return false;}
  void discardAuto(){}
  void refresh(){}
  bool request(int k,bool=false){last=k;power=k!=9;return true;}
};
static void check(Profile p){
  assert(p.valid());
  assert(offset(DAWN,p)==0 && offset(RELAX_AM,p)==1800);
  assert(offset(DUSK,p)==p.end()-1800);
  assert(offset(FINISH,p)==p.total()*1800+3600);
  for(int i=DAWN;i<FINISH;i++){
    int start=offset(i,p),end=offset(i+1,p);
    assert(end-start>=900);
    assert(start+offset(FINISH+1-i,p)==p.end());
    assert(phaseAt(start,p)==i && phaseAt(end-1,p)==i && phaseAt(end,p)==i+1);
  }
  for(int i=-1;i<=3;i++)for(int d:{-1,1}){
    Profile changed=p;
    bool ok=changed.adjust(i,d);
    assert(changed.valid());
    if(!ok){assert(changed==p);continue;}
    assert(changed.total()==p.total()+(i<0?d:0));
    if(i>=0)assert(changed.q[i]==p.q[i]+d);
  }
}
int main(){
  setenv("TZ",ZONE,1);tzset();
  for(int e=1;e<=3;e++){
    LegacySettings old;old.energy=e;old.cycleEnergy=4-e;
    Settings migrated;migrated.migrate(old);
    assert(migrated.valid()&&migrated.profile==Profile::preset(e)&&migrated.active==Profile::preset(4-e));
  }
  int count=0;
  for(int a=1;a<=41;a++)for(int b=1;b<=42-a;b++)
   for(int c=1;c<=43-a-b;c++)for(int d=1;d<=44-a-b-c;d++){
     check(Profile{{uint8_t(a),uint8_t(b),uint8_t(c),uint8_t(d)}});count++;
   }
  Profile p;
  for(int i=0;i<4;i++)assert(p.adjust(2,-1));
  const Profile expected{{4,6,4,10}};
  assert(p==expected);
  assert(p.adjust(-1,-1)&&p.adjust(-1,-1));
  assert(p.end()==12*3600);
  for(int seconds:{2*3600,11*3600,22*3600}){
    Profile span=p;
    while(span.end()!=seconds+3600)assert(span.adjust(-1,span.end()>seconds+3600?-1:1));
    Lamp lamp;Program plan;
    uint32_t night=1768887000+14*3600;
    plan.configure(1230,true,span);
    plan.tick(lamp,night,0);assert(plan.stage==DAWN);
    plan.configure(1230,true,Profile{});
    Program restored;restored.restore(plan.s);
    restored.tick(lamp,night+span.evening(),3000);
    assert(restored.stage==DUSK && restored.canResume() && lamp.last==5);
    assert(restored.s.active==span && restored.s.profile==Profile{});
    restored.tick(lamp,night+span.end(),1803000);
    assert(restored.stage==FINISH && lamp.last==9 && !restored.canResume());
    Program stopped;stopped.configure(1230,true,span);
    stopped.clock(night+span.end()-1,0);
    assert(stopped.currentSlot()==night);
    stopped.clock(night+span.end(),1);
    assert(!stopped.currentSlot());
  }
  printf("%d mirrored profiles, phase edges, legacy settings, midnight, reboot and resume passed.\n",count);
}
