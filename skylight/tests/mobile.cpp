// Test the actual dispatch function independently of the ESP-IDF HTTP transport.
#include "Arduino.h"
#include "app_model.h"
#include "web_policy.h"
#include <iostream>
struct Lamp{
  sky::StatusTest test;
  bool readStatus(int k,int t){return connected&&test.begin(k,t,timer);}
  void simulate(){
    if(!test.active())return;
    int i=test.index;
    int raw=i==0?65535:53083;
    test.sample={1085+i,1,raw,raw,10400,10400,0,false};
    for(int j=0;j<5;j++)test.advance(true);
  }
  bool power=true,known=true,connected=true;
  int lastReplySeconds()const{return 8;}
  int mode=0,calls=0;
  unsigned count=0;
  bool pending()const{return false;}
  bool linked()const{return connected;}
  void discardAuto(){}
  bool request(int k,bool automatic=false){
    calls++;
    if(k<=6){mode=k;power=true;}
    if(k==9)power=false;
    if(k==10)power=true;
    return true;
  }
  void refresh(){count++;}
  uint32_t replies(){return count;}
};
using namespace mobile;
constexpr uint32_t start=1768887000; // 20 January 2026, 06:30 CET
static day::Program plan;
static Lamp lamp;
static int writes=0;
void init(){
  setenv("TZ",day::ZONE,1);tzset();
  assert(day::minuteAt(start)==390);
  screen.ready=screen.open=screen.enabled=true;
  screen.timeSource=2;screen.signal=-58;
  plan.configure(390,true);
  plan.tick(lamp,start,1000);
  plan.tick(lamp,start+41700,41701000);
  assert(plan.stage==day::RELAX_PM);
}
static Reply run(Op op,const char *cmd="",int elapsed=0){
  Request q;Reply r;
  q.op=op;q.started=timer-elapsed;
  assert(strlen(cmd)<sizeof q.command);
  strcpy(q.command,cmd);
  dispatch(q,r,lamp,plan,3,[](){writes++;return true;},timer);
  return r;
}
int main(int argc,char **argv){
  init();
  if(argc==2 && std::string(argv[1])=="--sim"){
    std::string row;
    while(std::getline(std::cin,row)){
      if(row=="revoke"){screen.enabled=false;std::cout<<"ok"<<std::endl;continue;}
      if(row=="override"){plan.configure(450,true,2);std::cout<<"ok"<<std::endl;continue;}
      if(row=="restart"){screen.enabled=true;std::cout<<"ok"<<std::endl;continue;}
      auto colon=row.find('|');assert(colon!=std::string::npos);
      if(row[0]=='S')lamp.simulate();
      auto r=run(row[0]=='C'?CONTROL:STATUS,row.substr(colon+1).c_str());
      std::cout<<r.status<<" "<<(r.status==200?r.json:"{}")<<std::endl;
    }
    return 0;
  }
  assert(run(STATUS).status==200);
  int n=lamp.calls;
  const char *host="skylight.local:8080",*address="192.0.2.3:8080";
  assert(localHost(host,address)&&localHost(address,address)&&!localHost("other.local:8080",address));
  assert(samePage(host,"http://skylight.local:8080","web"));
  assert(!samePage(host,"http://other.local:8080","web")&&!samePage(host,"",""));
  assert(!samePage(host,"null","web"));
  for(auto bad:{"","K","K 0","K 13","K 04a","K -1","D 1440 1 2 0390 1 2","D 0390 1 5 0390 1 2","D 0390 1 3 0390 1 9","D 0030 1 2","D 0390/0 1 0390 1 2"})
    assert(run(CONTROL,bad).status==400);
  assert(lamp.calls==n&&writes==0);
  auto s=run(STATUS);assert(s.status==200);
  assert(strstr(s.json,"\"stage\":8")&&strstr(s.json,"\"change\":1140")&&strstr(s.json,"\"clock\":1085"));

  assert(run(CONTROL,"READ 3").status==400);
  assert(run(CONTROL,"READ 0x").status==400);
  assert(run(CONTROL,"READ 2").status==429);
  assert(run(CONTROL,"READ 0").status==200);
  assert(run(CONTROL,"READ 0").status==429);
  assert(run(CONTROL,"CLEAR TEST").status==429);
  lamp.simulate();
  assert(run(CONTROL,"READ 0").status==200);lamp.simulate();
  assert(run(CONTROL,"READ 1").status==200);lamp.simulate();
  assert(run(CONTROL,"READ 2").status==200);lamp.simulate();
  assert(run(CONTROL,"READ 0").status==429);
  assert(strstr(run(STATUS).json,"[1087,1,53083,53083,10400,10400,0,0]"));
  assert(run(CONTROL,"CLEAR TEST").status==200&&lamp.test.done==0);
  assert(lamp.calls==n&&writes==0&&plan.stage==day::RELAX_PM&&plan.s.hold==0);
  assert(run(CONTROL,"K 4",2000).status==503);
  assert(run(CONTROL,"K 4").status==200 && plan.s.hold==8);
  assert(run(CONTROL,"K 6").status==200&&plan.s.hold==0&&lamp.mode==4&&plan.age==41700);
  assert(run(CONTROL,"D 0390 104000808 0390 104040808").status==400);
  assert(run(CONTROL,"D 0390 104049908 0390 104040808").status==400);
  assert(run(CONTROL,"D 0390 104040808 0390 104040807").status==409);
  assert(writes==0);
  assert(run(CONTROL,"D 0390 1 3 0390 1 2").status==200);
  assert(writes==1 && plan.s.energy==3 && plan.s.cycleEnergy==2);
  assert(run(CONTROL,"D 0390 1 1 0390 1 2").status==409 && writes==1);
  assert(run(CONTROL,"K 9").status==200 && !plan.running() && !lamp.power);
  auto t=run(STATUS);assert(strstr(t.json,"\"tomorrow\":1")&&strstr(t.json,"\"next\":390"));
  assert(run(CONTROL,"K 11").status==200 && plan.s.kind==2);
  assert(run(CONTROL,"K 12").status==200 && plan.pendingBed);
  assert(run(CONTROL,"D 0330 0 1 0390 1 3").status==200 && !plan.running());
  assert(!plan.s.enabled && plan.s.start==330 && writes==2);
  assert(run(CONTROL,"K 6").status==409);
  screen.enabled=false;assert(run(STATUS).status==503);
  puts("Local access, browser origin, timeouts, resume, control, status test and stale edit handling passed.");
}
