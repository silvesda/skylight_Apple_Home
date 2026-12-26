// Fake transport only. The controller's production parser interface is unchanged.
#include "Arduino.h"
#include "radio.h"
#include <initializer_list>
using Message=std::initializer_list<uint8_t>;
static std::vector<int> sent;
static esphome::skylight_mesh::ParsedPdu fake;
namespace esphome::skylight_mesh {
 bool crypto_selftest(){return true;}
 size_t build_network_pdu(uint8_t,uint32_t,uint16_t,uint16_t dst,const uint8_t *op,size_t n,uint8_t*){
   assert(dst==34);
   if(n==2){
     assert(op[0]==0x82);
     assert(op[1]==1||op[1]==0x4b||op[1]==0x5d||op[1]==0x61||op[1]==0x41);
     sent.push_back(op[1]);
   }else{assert(n==8&&op[0]==0xc9);sent.push_back(-1);}
   return 22;
 }
 bool parse_network_pdu(const uint8_t*,size_t,ParsedPdu *out){*out=fake;return true;}
}
void reply(sky::Radio&r,Message m,int mac=34,int src=34,int dst=0x100c,bool valid=true){
 assert(scanning && m.size()<=11);
 fake={};fake.access_ok=valid;fake.src=src;fake.dst=dst;fake.access_len=m.size();
 std::copy(m.begin(),m.end(),fake.access);
 uint8_t data[16]={15,0x2a};
 ble_gap_event e{BLE_GAP_EVENT_DISC,{16,{{uint8_t(mac)}},data}};
 cb(&e,arg);r.tick();
}
void run(sky::Radio&r,int ms){for(int i=0;i<ms;i+=10){timer+=10;r.tick();}}
int main(){
 sky::Readings v;
 auto take=[&](int k,Message m){return v.take(k,m.begin(),m.size());};
 assert(!take(0,{0x82,4,2})&&!take(0,{0x82,4,0,1}));
 assert(take(0,{0x82,4,1,0,1})&&v.power==1&&v.changing);
 assert(!take(1,{0x82,0x4e,0})&&take(1,{0x82,0x4e,0x34,0x12,0,0,1})&&v.light==0x1234);
 assert(take(2,{0x82,0x60,17,0,0xa0,0x28,0,0,0,0,1})&&v.kelvin==10400&&v.ctl==17);
 assert(!take(2,{0x82,0x60,17,0,0,0})&&!take(3,{0x82,0x66,255,255,0,0}));
 assert(take(3,{0x82,0x66,0xa0,0x28,0,0})&&v.temperature==10400);
 assert(!take(4,{0x5e,1,3,0})&&!take(4,{0x5e,0,1}));
 assert(take(4,{0x5e,0,0x23,0x01,2,3,1})&&v.scene==291);
 sky::Radio empty;empty.begin();assert(!empty.readStatus(0,1)&&sent.empty());
 Preferences::s[0]=Preferences::s[2]=34;
 sky::Radio r;r.begin();
 assert(r.linked());run(r,1700);assert(sent==std::vector<int>{1});
 reply(r,{0x82,4,1});assert(r.known&&r.power);
 run(r,500);
 assert(r.readStatus(0,725));assert(!r.readStatus(0,725));
 r.tick();assert(sent.back()==1);
 reply(r,{0x82,4,0},35);reply(r,{0x82,4,0},34,33);
 reply(r,{0x82,4,0},34,34,77);reply(r,{0x82,4,0},34,34,0x100c,false);
 reply(r,{0x5e,0,5,0});assert(r.test.waiting&&r.test.field==0);
 reply(r,{0x82,4,1});run(r,410);assert(sent.back()==0x4b);
 reply(r,{0x82,4,0});reply(r,{0x82,0x4e,255,255});run(r,410);
 reply(r,{0x82,0x60,255,255,0xa0,0x28});run(r,410);
 reply(r,{0x82,0x66,0xa0,0x28,0,0,0xa0,0x28,0,0,1});run(r,410);
 reply(r,{0x5e,0,0,0});assert(!scanning&&!r.test.active());
 assert((sent==std::vector<int>{1,1,0x4b,0x5d,0x61,0x41}));
 const auto &a=r.test.saved[0];
 assert(a.minute==725&&a.power==1&&a.light==65535&&a.ctl==65535&&a.kelvin==10400&&a.temperature==10400&&a.scene==0&&a.changing);
 assert(r.replies()==1&&r.power&&r.known&&!r.mode&&!r.lastKey);
 run(r,500);assert(r.readStatus(1,726));r.tick();
 // Timeout on every Get. An expired packet must not update any field.
 timer+=2200;reply(r,{0x82,4,0});
 for(int i=0;i<2700&&r.test.active();i++){
    run(r,10);
    if(scanning&&!r.test.waiting){assert(sent.back()==1);reply(r,{0x82,4,1});}
 }
 assert(!r.test.active()&&r.test.done==2);
 assert(r.test.saved[1].power==-1&&r.test.saved[1].light==-1&&r.test.saved[1].scene==-1);
 assert(r.replies()==2&&r.known&&r.power&&!r.mode&&!r.lastKey);
 // A real command always wins and discards an incomplete trial.
 assert(r.readStatus(2,727));r.tick();run(r,200);
 assert(r.request(4)&&!r.test.active()&&r.test.interrupted&&r.test.done==2);
 run(r,500);assert(sent.back()==-1&&r.mode==4);
 assert(r.readStatus(2,727));r.tick();r.refresh();
 assert(!r.test.active());run(r,500);assert(sent.back()==1);
 reply(r,{0x82,4,0});assert(!r.power&&r.replies()==3);
 assert(r.readStatus(2,727));run(r,510);timer+=28000;r.tick();
 assert(!r.test.active()&&r.test.interrupted);
 puts("GET allowlist, source/response filtering, timing, decoding, isolation, interruption and retry tests passed.");
}
