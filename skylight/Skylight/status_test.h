#pragma once
#include <cstdint>
#include <cstdio>

namespace sky {
// Mesh Model 1.1: Generic OnOff, Light Lightness, Light CTL,
// Light CTL Temperature and Scene. Use present fields, never target values.
// Values from the SIG models may be unrelated to the actual LEDs on a Skylight.
struct Readings {
  int minute=-1,power=-1,light=-1,ctl=-1,kelvin=-1,temperature=-1,scene=-1;
  bool changing=false;

  static int le(const uint8_t *p){return p[0]+256*p[1];}
  static bool validTemp(int k){return k>=800&&k<=20000;}
  bool take(int field,const uint8_t* a,unsigned size){
    if(size<3||size>11||(field!=4&&a[0]!=0x82))return false;
    unsigned longSize=0;
    switch(field){
      case 0:
        if(a[1]!=0x04||(size!=3&&size!=5)||a[2]>1||(size==5&&a[3]>1))return false;
        power=a[2];longSize=5;break;
      case 1:
        if(a[1]!=0x4e||(size!=4&&size!=7))return false;
        light=le(a+2);longSize=7;break;
      case 2:
        if(a[1]!=0x60||(size!=6&&size!=11)||!validTemp(le(a+4)))return false;
        ctl=le(a+2);kelvin=le(a+4);longSize=11;break;
      case 3:
        if(a[1]!=0x66||(size!=6&&size!=11)||!validTemp(le(a+2)))return false;
        temperature=le(a+2);longSize=11;break;
      case 4:
        if(a[0]!=0x5e||(size!=4&&size!=7)||a[1]!=0)return false;
        scene=le(a+2);longSize=7;break; // 0 means no standard scene is active.
      default:return false;
    }
    if(size==longSize&&(a[size-1]&63))changing=true;
    return true;
  }
};

struct StatusTest {
  static constexpr uint8_t N=5, TRIALS=3;
  static constexpr uint32_t LIMIT=27000;
  Readings saved[TRIALS],sample;
  uint32_t started=0;
  int index=-1,done=0;
  uint8_t field=0,attempt=0;
  bool waiting=false,interrupted=false;
  bool active()const{return index>=0;}
  bool begin(int trial,int minute,uint32_t now){
    if(active()||trial<0||trial>=TRIALS||trial>done||trial<done-1)return false;
    sample=Readings{};sample.minute=minute;
    index=trial;field=attempt=0;waiting=interrupted=false;started=now;
    return true;
  }
  void abort(){
    index=-1;waiting=false;interrupted=true;
  }
  uint8_t op()const{
    static constexpr uint8_t get[N]={0x01,0x4b,0x5d,0x61,0x41};
    return active()&&field<N?get[field]:0;
  }
  void advance(bool got){
    waiting=false;
    if(!got&&attempt++==0)return; // a single retry on timeout
    attempt=0;
    if(++field==N){
      saved[index]=sample;done=index+1;index=-1;
    }
  }
  // Compact, bounded RAM-only history. No network addresses or pairing data.
  int json(char *out,size_t cap)const{
    int n=snprintf(out,cap,",\"test\":{\"index\":%d,\"step\":%d,\"interrupted\":%d,\"rows\":[",
      index,active()?field+1:0,int(interrupted));
    for(int i=0;i<done;i++){
      if(n<0||size_t(n)>=cap)return -1;
      const auto &v=saved[i];
      int z=snprintf(out+n,cap-n,"%s[%d,%d,%d,%d,%d,%d,%d,%d]",i?",":"",
        v.minute,v.power,v.light,v.ctl,v.kelvin,v.temperature,v.scene,int(v.changing));
      if(z<0)return -1;
      n+=z;
    }
    if(n<0||size_t(n)+4>cap)return -1;
    snprintf(out+n,cap-n,"]}}");
    return n+3;
  }
};
}
