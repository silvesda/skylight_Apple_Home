#include <vector>
#include <cassert>
#include <cstdio>
#include <utility>
#include "day.h"
using namespace day;
struct Lamp{
  bool known=true,power=false,respond=true;
  unsigned count=0;
  std::vector<int> keys;
  bool linked(){return true;}
  uint32_t replies(){return count;}
  bool pending(){return false;}
  void discardAuto(){}
  void refresh(){if(respond)count++;}
  bool request(int k,bool=false){
    keys.push_back(k);
    if(respond){if(k<=6||k==10)power=true;if(k==9)power=false;}
    return true;
  }
};
static time_t when(int h,int m,int d=20,int mo=1){
  tm t{};t.tm_year=126;t.tm_mon=mo-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=m;t.tm_isdst=-1;
  return mktime(&t);
}
static void full(int minute,int date=20,int month=1,int energy=2){
  Program p;Lamp r;
  uint32_t start=when(minute/60,minute%60,date,month);
  p.configure(minute,true,energy);
  std::vector<int> modes,secs;
  int downs=0,ups=0,prior=0,phase=0;
  for(int k=-50;k<468250;k++){
    // Start just before a millis rollover.
    uint32_t ms=0xffff0000u+k*100,utc=start+(k+100)/10-10;
    size_t n=r.keys.size();
    if(k%200==0||k==468025)r.refresh();
    p.tick(r,utc,ms);
    if(k<0){assert(r.keys.empty());continue;}
    if(k==18000){assert(p.stage==RELAX_AM && ups>=12 && downs==STEPS);}
    if(k<46800*10){
      assert(p.stage==phaseAt(k/10,energy));
      assert(r.power);
    }else assert(!r.power);
    if(p.stage!=phase){phase=p.stage;printf(" %d@%d",phase,k/10);}
    if(n==r.keys.size())continue;
    int key=r.keys.back();
    if(key==8 && k<=18000)ups++;
    if(key==7 && k<=18000)downs++;
    if(key==7)assert(k<18000 || k>=450000);
    if(key==8)assert(k<450000);
    if(k<18000)assert(key==5||key==7||key==8);
    if(k>=450000)assert(key==5||key==7||key==9);
    if(key<=6||key==9){modes.push_back(key);secs.push_back(k/10);}
    if(k>0)assert(k-prior>=10);
    prior=k;
  }
  printf("\n");
  assert((modes==std::vector<int>{5,4,1,2,3,2,1,4,5,9}));
  assert((secs==std::vector<int>{0,1800,5400,9000,9000+energy*3600,37800-energy*3600,37800,41400,45000,46800}));
  assert(!p.running()&&p.s.enabled&&p.s.valid());
  p.tick(r,start+24*3600,1000);
  if(month==1)assert(p.stage==DAWN && r.power);
}
int main(){
  setenv("TZ",ZONE,1);tzset();
  full(390);full(390,20,1,1);full(390,20,1,3);full(1185);full(0);full(1410,28,3);full(1410,24,10);
  uint32_t start=when(6,30);
  { // Reboot mid-day picks up Focus. Old, completed runs cannot relight.
    Program p;Lamp r;p.configure(390,true);p.tick(r,start,0);
    Program q;q.restore(p.s);q.tick(r,0,4000);assert(r.keys.size()==1);
    q.tick(r,start+21000,5000);assert(r.keys.back()==3);
    assert(q.action(r,9,6000));assert(!r.power&&!q.running()&&q.s.enabled);
    Program after;after.restore(q.s);after.tick(r,start+21100,8000);assert(!r.power);
    Program off;off.restore(p.s);off.tick(r,start+20000,1000);assert(!off.running()&&!r.power);
    Program stale;stale.restore(p.s);stale.tick(r,start+17*3600,1010);assert(!stale.running());
  }
  { // Manual controls win over the ramp. Resume restarts the current stage only.
    Program p;Lamp r;p.tick(r,start,1000);
    assert(p.action(r,11,1000));p.tick(r,start,1100);p.action(r,7,2500);
    size_t n=r.keys.size();p.tick(r,start+300,301000);assert(r.keys.size()==n);
    p.tick(r,start+1800,1801000);assert(r.keys.back()==4);
    assert(p.action(r,6,1802000));p.tick(r,start+1805,1806000);
    assert(p.running()&&p.s.origin==start&&p.age==1805&&r.keys.back()==8);
  }
  { // Deliberate off with the original remote also inhibits future transitions.
    Program p;Lamp r;p.configure(390,true);p.tick(r,start,0);
    r.refresh();p.tick(r,start+5,5000);
    r.power=false;r.refresh();p.tick(r,start+45,45000);
    assert(!p.running() && p.s.enabled);
    p.tick(r,start+30600,30600000);assert(!r.power);
  }
  { // Bedtime never lights an already dark room, including on timeout.
    Program p;Lamp r;p.action(r,12,0);p.tick(r,start,1);assert(r.keys.empty());
    r.respond=false;p.action(r,12,100);p.tick(r,start+11,11100);assert(r.keys.empty()&&!p.running());
    r.respond=true;r.power=true;p.action(r,12,11200);
    p.tick(r,start+12,12000);p.tick(r,start+13,13000);assert(r.keys.back()==5);
    p.tick(r,start+912,912000);assert(r.keys.back()==7);
    p.tick(r,start+1812,1812000);assert(r.keys.back()==9&&!r.power);
  }
  { // No network time means no guessed schedule. Manual one-shots still run.
    Program p;Lamp r;p.configure(390,true);p.tick(r,0,19000000);assert(r.keys.empty());
    p.action(r,11,20000000);p.tick(r,0,20000000);assert(r.power&&p.stage==DAWN);
    p.tick(r,0,21800000);assert(p.stage==RELAX_AM);
    p.tick(r,start,21800001);assert(p.stage==RELAX_AM);
    p.configure(390,false);assert(!p.running()&&!p.s.enabled);
  }
  { // Saving a past time does not start the lamp.
    Program p;Lamp r;p.tick(r,start+3600,10);p.configure(390,true);
    p.tick(r,start+3601,1010);assert(r.keys.empty());
    p.tick(r,start+86400,2000);assert(p.stage==DAWN);
    Program q;q.restore(p.s);q.tick(r,start+86400+40,42000);assert(q.age==40);
  }
  { // Spring gap and repeated autumn hour, using the actual Zurich calendar.
    auto skip=slotToday(when(12,0,29,3),150);
    assert(minuteAt(skip)==210);
    auto first=slotToday(when(12,0,25,10),150);
    assert(minuteAt(first)==150 && minuteAt(first+3600)==150);
    Program p;Lamp r;p.configure(150,true);p.tick(r,first,100);
    assert(p.stage==DAWN);p.action(r,9,500);
    p.tick(r,first+3600,3600000);assert(!p.running()&&!r.power);
  }
  { // Update applies to tomorrow. A pending plan must never switch off
    // a lamp just turned on manually after an unanswered off.
    Program p;Lamp r;p.configure(390,true,2);p.tick(r,start,200);
    p.configure(390,true,1);p.tick(r,start+14000,14000200);
    assert(p.stage==ENERGY_AM && p.s.cycleEnergy==2 && p.s.energy==1);
    p.tick(r,start+46800,46800200);assert(p.stage==FINISH);
    p.action(r,10,46800800);p.tick(r,start+46811,46811800);
    assert(r.power&&!p.running());
  }
  {
    for(int minute:{390,1200})for(int age:{300,1800,5400,9000,16200,30600,37800,41400,41700,45000,45899}){
      Program p;Lamp r;uint32_t origin=when(minute/60,minute%60);
      p.configure(minute,true);p.tick(r,origin+age,100);
      assert(!p.running()&&r.keys.empty()&&p.canResume());
      assert(p.action(r,6,300));assert(p.s.origin==origin&&p.age==age);
      assert(r.keys.back()==scenes[phaseAt(age)]&&p.s.enabled);
      assert(p.action(r,2,600)&&p.s.hold);
      assert(p.action(r,6,1100)&&!p.s.hold&&r.keys.back()==scenes[phaseAt(age)]);
      assert(p.action(r,9,5000)&&!p.running());
      p.tick(r,origin+age+1,6000);assert(!r.power);
      assert(p.action(r,6,7000)&&r.power);
      for(int k:r.keys)assert(k!=6);
    }
    Program p;Lamp r;p.configure(390,true);p.tick(r,0,0);
    assert(!p.action(r,6,0));p.tick(r,start-60,500);assert(!p.action(r,6,500));
    p.tick(r,start+46800,1000);assert(!p.action(r,6,1000)&&r.keys.empty());
    p.configure(390,false);assert(!p.action(r,6,2000));
  }
  puts("Day plan, overrides, bedtime, backup clock, reboot, midnight, DST and wrap passed.");
}
