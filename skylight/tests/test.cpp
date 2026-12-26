// No real radios or packets involved. Simulates button presses, timers and replies.
#include "Arduino.h"
#include "panel.h"
struct Trace{int target; uint8_t category;uint32_t serial;};
static std::vector<Trace> sent;
namespace esphome::skylight_mesh{
bool crypto_selftest(){return true;}
size_t build_network_pdu(uint8_t,uint32_t n,uint16_t,uint16_t dst,const uint8_t*p,size_t,uint8_t*){
 sent.push_back({dst,p[0],n});return 22;
}
bool parse_network_pdu(const uint8_t* data,size_t,ParsedPdu* p){
 p->access_ok=true;p->access_len=3;p->src=data[0];p->dst=0x100c;
 p->access[0]=0x82;p->access[1]=4;p->access[2]=data[1];return true;
}
}
void answer(int src,bool on){
 assert(scanning);
 uint8_t data[16]={15,0x2a,uint8_t(src),uint8_t(on)};
 ble_gap_event e{BLE_GAP_EVENT_DISC,{16,{{uint8_t(src)}},data}};
 cb(&e,arg);
}
void run(sky::Radio&r,int ms){for(int i=0;i<ms;i+=10){timer+=10;r.tick();}}
void paint(sky::Radio&r){
 for(int i=0;i<4;i++){
   panel::draw(r,i);
   assert(SPI.pixels.size()==172*320);
 }
}
void hit(sky::Radio&r,int x,int y){
 run(r,420);Wire.x=x;Wire.y=y;panel::tap();panel::check(r);paint(r);run(r,420);
}
static void screenCopy(const char *path){
  if(!getenv("CAPTURE"))return;
  FILE *file=fopen(path,"wb");assert(file);
  fprintf(file,"P6\n172 320\n255\n");
  for(auto p:SPI.pixels){
    fputc((p>>11)*255/31,file);
    fputc(((p>>5)&63)*255/63,file);
    fputc((p&31)*255/31,file);
  }
  fclose(file);
}
static void planTouch(sky::Radio &r){
  day::plan.localMinute=380;
  panel::wake();paint(r);screenCopy("controls.ppm");
  hit(r,142,15);assert(mobile::screen.open && mobile::screen.enableRequested);
  auto &v=mobile::screen;
  v.enabled=v.ready=true;
  strcpy(v.address,"192.0.2.128:8080");
  // Test-only display fixture. The real URL is constructed on the ESP32.
  if(auto file=getenv("TEST_QR")){
    FILE *f=fopen(file,"r");assert(f);v.side=33;
    for(int i=0;i<33;i++){unsigned long long row;assert(fscanf(f,"%llu",&row)==1);v.row[i]=row;}
    fclose(f);
  }
  v.revision++;
  panel::wake();paint(r);screenCopy("app.ppm");
  hit(r,85,289);assert(v.confirm);
  hit(r,88,290);assert(!v.confirm && v.open && !v.disableRequested);
  hit(r,85,289);hit(r,90,224);assert(!v.open && v.disableRequested);
  v.disableRequested=false;v.enabled=false;
  hit(r,145,15);assert(v.open);hit(r,30,15);assert(!v.open);
  hit(r,145,15);run(r,91000);paint(r);assert(!v.open);
  hit(r,85,299);assert(panel::screen==1&&panel::draftStart==390);
  hit(r,31,76);assert(panel::draftStart==450);
  hit(r,131,76);assert(panel::draftStart==455);
  hit(r,45,148);hit(r,129,148);assert(panel::draftStart==390);
  hit(r,120,237);assert(panel::draftDaily&&!day::plan.s.enabled);
  screenCopy("edit.ppm");
  hit(r,34,290);assert(panel::screen==2);screenCopy("preview.ppm");
  hit(r,119,15);assert(panel::screen==3);screenCopy("middle.ppm");
  hit(r,140,192);assert(panel::chosenProfile.q[2]==9);
  hit(r,28,192);assert(panel::chosenProfile.q[2]==8);
  hit(r,140,60);assert(panel::chosenProfile.total()==25);hit(r,28,60);
  hit(r,91,280);assert(panel::screen==2 && panel::draftProfile==day::Profile{});
  hit(r,33,16);hit(r,122,285);assert(!panel::screen&&day::plan.s.enabled);
  hit(r,111,298);hit(r,20,148);hit(r,30,16);assert(day::plan.s.start==390);
  hit(r,86,295);hit(r,20,288);hit(r,80,243);
  assert(day::plan.s.kind==2&&!panel::screen);
  hit(r,86,295);hit(r,20,288);hit(r,80,287);
  assert(day::plan.pendingBed&&!panel::screen);
  day::plan.stop();
}
int main(){
 setenv("TZ",day::ZONE,1);tzset();panel::begin();
 sky::Radio r;r.begin();paint(r);
 run(r,12000);assert(sent.empty()&&!r.request(10)&&!r.confirm());
 hit(r,45,250);assert(panel::touchTested&&sent.empty());
 assert(r.pair());run(r,27000);paint(r);assert(r.phase==sky::CONFIRM_BLINK&&sent.size()==53);
 assert(r.confirm());run(r,9000);assert(r.phase==sky::NO_REPLY&&!r.request(1));paint(r);
 assert(r.confirm());run(r,660);answer(34,true);answer(56,true);
 run(r,9000);assert(r.phase==sky::MULTIPLE&&!r.request(2));paint(r);
 assert(r.confirm());run(r,660);answer(34,true);run(r,9000);paint(r);
 assert(r.phase==sky::LINKED&&r.power&&r.known);
 planTouch(r);
 size_t first=sent.size();
 for(int i=1;i<=10;i++){if(i==6){assert(!r.request(6));continue;}assert(r.request(i));run(r,420);assert(r.lastKey==i);}
 for(int i=0;i<5;i++){hit(r,40+80*(i%2),120+47*(i/2));assert(r.lastKey==i+1);}
 day::plan.configure(390,true);
 day::plan.tick(r,1768887000+41700,millis());
 hit(r,124,200);assert(r.lastKey==4&&day::plan.stage==day::RELAX_PM);
 day::plan.stop();
 hit(r,40,260);assert(r.lastKey==7);hit(r,120,260);assert(r.lastKey==8);
 hit(r,80,62);assert(r.lastKey==9);
 run(r,3000);answer(34,false);run(r,100);assert(!r.power);
 sky::Radio next;next.begin();assert(next.phase==sky::LINKED);
 run(next,1800);answer(51,true);run(next,100);assert(!next.known);
 answer(34,true);run(next,100);assert(next.known&&next.power);
 run(next,75000);assert(!next.known);
 for(size_t i=first;i<sent.size();i++)assert(sent[i].target==34);
 for(size_t i=1;i<sent.size();i++)assert(sent[i].serial>sent[i-1].serial);
 printf("Passed idle, pairing, timeout, ambiguity, binding, targeted controls, power updates, reboot, touch and full screen checks (%zu messages).\n",sent.size());
}
