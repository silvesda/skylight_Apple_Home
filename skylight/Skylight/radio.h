#pragma once
// Arduino/NimBLE adaptation of the Renzzauw Philips Skylight integration.
// Only the user's physical pairing procedure enables control. A reply to
// discovery must be unique, then both the address and radio source are pinned.
#include <Arduino.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include "host/ble_gap.h"
#include "mesh_crypto.h"
#include "status_test.h"
#include <atomic>

namespace sky {
using namespace esphome::skylight_mesh;
enum Phase:uint8_t { START, READY, PAIRING, CONFIRM_BLINK, IDENTIFY, LINKED,
                      NO_REPLY, MULTIPLE, STORAGE, RADIO, TIMED_OUT };
struct Answer {uint8_t raw[29],size,mac[6];};
struct Tx {uint8_t op;bool automatic;};
static inline bool due(uint32_t now,uint32_t deadline){return int32_t(now-deadline)>=0;}
class Radio {
  Preferences cfg;
  QueueHandle_t received=nullptr;
  uint16_t source=0,destination=0,candidate=0;
  uint8_t lampMac[6]={},candidateMac[6]={};
  uint32_t replyCount=0,sequence=0,endSequence=0,lastStatus=0,sendAt=0,pollAt=0,until=0,acceptUntil=0;
  uint8_t tid=0,pulses=0,asked=0,head=0,used=0,errors=0,missed=0;
  Tx queue[12]{};
  std::atomic<bool> receiving{false};
  bool ambiguous=false,candidatePower=false;
  static int event(ble_gap_event *e,void *context) {
    if(e->type!=BLE_GAP_EVENT_DISC) return 0;
    auto &r=*static_cast<Radio*>(context);
    if(!r.receiving.load())return 0;
    auto &d=e->disc;
    for(size_t i=0;i+1<d.length_data;){
      unsigned len=d.data[i];
      if(!len || i+len+1>d.length_data) break;
      if(d.data[i+1]==0x2a && len>=15 && len<=30){
        Answer a{};
        a.size=len-1;
        memcpy(a.raw,d.data+i+2,a.size);
        memcpy(a.mac,d.addr.val,6);
        xQueueSend(r.received,&a,0);
      }
      i+=1+len;
    }
    return 0;
  }
  void listen(bool enabled){
    if(!enabled){
      receiving=false;
      if(ble_gap_disc_active())ble_gap_disc_cancel();
      return;
    }
    if(!ble_gap_disc_active()){
      ble_gap_disc_params scan{};
      scan.passive=1;scan.itvl=128;scan.window=110;scan.filter_duplicates=0;
      if(ble_gap_disc(BLE_OWN_ADDR_PUBLIC,BLE_HS_FOREVER,&scan,event,this)!=0)return;
    }
    receiving=true;
  }
  void processAnswer(const Answer &a,uint32_t now){
    if(!receiving || due(now,acceptUntil) || (phase!=IDENTIFY && phase!=LINKED))return;
    if(phase==LINKED && memcmp(a.mac,lampMac,6)!=0)return;
    ParsedPdu p{};
    if(!parse_network_pdu(a.raw,a.size,&p)||!p.access_ok||p.dst!=source||p.src==0||p.src>=0x8000||p.src==source)return;
    if(test.waiting){
      if(phase==LINKED && p.src==destination && test.sample.take(test.field,p.access,p.access_len)){
        listen(false);
        test.advance(true);
      }
      return;
    }
    // Only a regular power poll updates the controller and the schedule.
    Readings state;
    if(!state.take(0,p.access,p.access_len))return;
    if(phase==IDENTIFY){
      if(candidate&&(p.src!=candidate||memcmp(a.mac,candidateMac,6)!=0))ambiguous=true;
      candidate=p.src;candidatePower=p.access[2];memcpy(candidateMac,a.mac,6);
    } else if(p.src==destination) {
      power=p.access[2];replyCount++;known=seenReply=true;lastStatus=now;missed=0;
      listen(false);
      if(due(pollAt,now+3500))pollAt=now+20000;
    }
  }
  bool transmit(uint16_t dst,const uint8_t* data,size_t n,uint32_t now){
    if(!dst||source==dst)return false;
    if(sequence>=endSequence){
      if(sequence>0xffffff-256 || cfg.putUInt("next",sequence+256)!=4){phase=STORAGE;return false;}
      endSequence=sequence+256;
    }
    uint8_t packet[31]={0,0x2a};
    auto len=build_network_pdu(5,sequence++,source,dst,data,n,packet+2);
    if(!len||len>29){phase=RADIO;return false;}
    packet[0]=len+1;
    ble_gap_adv_params adv{};
    adv.conn_mode=BLE_GAP_CONN_MODE_NON;adv.disc_mode=BLE_GAP_DISC_MODE_NON;
    adv.itvl_min=0x20;adv.itvl_max=0x20;adv.channel_map=7;
    sendAt=now+400;
    if(ble_gap_adv_set_data(packet,len+2)!=0||
       ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC,nullptr,300,&adv,event,this)!=0){
      if(++errors>=4)phase=RADIO;
      return false;
    }
    errors=0;return true;
  }
  bool query(uint16_t target,uint32_t now){
    listen(true);
    if(!receiving){sendAt=now+500;if(++errors>=4)phase=RADIO;return false;}
    const uint8_t get[]={0x82,0x01};
    acceptUntil=now+2200;
    return transmit(target,get,sizeof(get),now);
  }
  void stopTest(){
    if(!test.active())return;
    if(test.waiting)listen(false);
    test.abort();
  }
  void readField(uint32_t now){
    if(!test.active()||!linked()||!destination||destination>=0x8000)return;
    const uint8_t get[]={0x82,test.op()};
    if(!get[1]){stopTest();return;}
    listen(true);
    if(!receiving){stopTest();return;}
    test.waiting=true;acceptUntil=now+2200;
    if(!transmit(destination,get,sizeof(get),now))stopTest();
  }
  // Mode numbers 1-5 match the upstream API, 7/8 dim down/up, 9/10 off/on.
  bool sendKey(uint8_t key,uint32_t now){
    if(phase!=LINKED||!destination||destination>=0x8000||key<1||key==6||key>10)return false;
    uint8_t op[8]={0xc9,0x11,0x02,tid++,0x04,0xff,key,0x41};
    size_t n=8;
    if(key>=9){
      op[0]=0x82;op[1]=0x02;op[2]=(key==10?0:1);n=4;
    }else if(key>=7){
      op[0]=0xc8;op[4]=1;op[5]=(key==8);op[6]=0x14;
    }
    if(!transmit(destination,op,n,now))return false;
    lastKey=key;
    if(key<=5)mode=key;
    pollAt=now+2050;
    return true;
  }
  void stopDiscovery(){
    listen(false);
    if(ambiguous){phase=MULTIPLE;return;}
    if(!candidate){phase=NO_REPLY;return;}
    uint8_t binding[8]={uint8_t(candidate),uint8_t(candidate>>8)};
    memcpy(binding+2,candidateMac,6);
    if(cfg.putBytes("lamp",binding,8)!=8){phase=STORAGE;return;}
    destination=candidate;memcpy(lampMac,candidateMac,6);
    phase=LINKED;power=candidatePower;known=seenReply=true;lastStatus=millis();pollAt=millis()+5000;
  }
public:
  StatusTest test;
  bool readStatus(int trial,int minute){
    return linked()&&!pending()&&test.begin(trial,minute,millis());
  }
  Phase phase=START;
  bool power=false,known=false,seenReply=false;
  uint8_t mode=0,lastKey=0;
  uint8_t sent()const{return pulses;}
  void begin(){
    if(!cfg.begin("skyc6",false)){phase=STORAGE;return;}
    source=cfg.getUShort("origin",0);
    if(!source){
      source=esp_random()%0x6fff+0x1000;
      if(cfg.putUShort("origin",source)!=2){phase=STORAGE;return;}
    }
    sequence=endSequence=cfg.getUInt("next",1);
    tid=uint8_t(esp_random());
    received=xQueueCreate(16,sizeof(Answer));
    if(!received||!crypto_selftest()||!BLEDevice::init("Skylight C6")){phase=RADIO;return;}
    uint8_t binding[8]{};
    if(cfg.getBytesLength("lamp")==sizeof(binding)&&cfg.getBytes("lamp",binding,8)==8){
      destination=binding[0]|(binding[1]<<8);
      if(!destination||destination>=0x8000||destination==source){phase=STORAGE;return;}
      memcpy(lampMac,binding+2,6);phase=LINKED;pollAt=millis()+1700;
    }else phase=READY;
  }
  bool pair(){
    if(phase!=READY&&phase!=TIMED_OUT)return false;
    pulses=0;phase=PAIRING;sendAt=millis();until=millis()+31000;return true;
  }
  bool cancel(){
    if(phase!=PAIRING&&phase!=CONFIRM_BLINK&&phase!=IDENTIFY&&phase!=NO_REPLY&&phase!=MULTIPLE)return false;
    listen(false);phase=READY;return true;
  }
  bool confirm(){
    if(phase!=CONFIRM_BLINK&&phase!=NO_REPLY&&phase!=MULTIPLE&&!(phase==PAIRING&&pulses>=1))return false;
    candidate=0;ambiguous=false;asked=0;pollAt=millis();phase=IDENTIFY;
    sendAt=millis()+600;until=millis()+8000;return true;
  }
  bool linked()const{return phase==LINKED;}
  bool pending()const{return used!=0;}
  int lastReplySeconds()const{
    return seenReply ? int((millis()-lastStatus)/1000) : -1;
  }
  uint32_t replies()const{return replyCount;}
  // Only one automatic packet may wait behind an advertisement. Manual
  // commands take priority and can drop it before it reaches the air.
  void discardAuto(){if(used && queue[head].automatic){head=(head+1)%12;used--;}}
  bool request(uint8_t key,bool automatic=false){
    if(phase!=LINKED||key<1||key==6||key>10||used>=12)return false;
    if(automatic && used)return false;
    stopTest();
    queue[(head+used)%12]={key,automatic};used++;return true;
  }
  void refresh(){if(phase==LINKED){stopTest();pollAt=millis();}}
  void tick(){
    if(test.active()&&(!linked()||millis()-test.started>=StatusTest::LIMIT))stopTest();
    if(phase==RADIO||phase==STORAGE||phase==START)return;
    uint32_t now=millis();
    Answer a;
    for(int i=0;i<16&&xQueueReceive(received,&a,0)==pdTRUE;i++)processAnswer(a,now);
    if(receiving&&due(now,acceptUntil)){
      listen(false);
      if(test.waiting)test.advance(false);
      else if(phase==LINKED){
        missed++;
        if(missed<3)pollAt=now+800;
        else{known=false;pollAt=now+15000;missed=0;}
      }
    }
    if(known&&now-lastStatus>60000)known=false;
    if(phase==PAIRING&&due(now,until)){phase=pulses?CONFIRM_BLINK:TIMED_OUT;until=now+120000;}
    if(phase==CONFIRM_BLINK&&due(now,until))phase=TIMED_OUT;
    if(phase==IDENTIFY&&due(now,until)){stopDiscovery();return;}
    if(!due(now,sendAt)||ble_gap_adv_active())return;
    if(phase==PAIRING){
      // The manufacturer's remote enrolment command is sent only on explicit user action.
      const uint8_t pairRequest[]={0xcf,0x11,0x02,tid++,0x01,0x11,0x11,0x11,0x11,0x11,0x11};
      if(transmit(0xffff,pairRequest,sizeof(pairRequest),now)){
        sendAt=now+500;
        if(++pulses>=53){phase=CONFIRM_BLINK;until=now+120000;}
      }
    }else if(phase==IDENTIFY&&asked<3&&due(now,pollAt)){
      // A read-only state request after the owner has confirmed the physical blink.
      if(query(0xffff,now)){asked++;pollAt=now+2400;}
    }else if(phase==LINKED){
      if(used){
        if(sendKey(queue[head].op,now)){head=(head+1)%12;used--;}
      }else if(due(now,pollAt)&&!receiving){
        if(query(destination,now))pollAt=now+20000;
      }else if(test.active()&&!receiving){
        // Do not occupy the receive window needed by an upcoming normal poll.
        if(int32_t(pollAt-now)>2200)readField(now);
      }
    }
  }
};
}
