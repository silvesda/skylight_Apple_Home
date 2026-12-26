#pragma once
#include <Wire.h>
#include <SPI.h>
#include "radio.h"
#include "day.h"
#include "labels.h"
#include "app_model.h"

// Hardware register values and rotation 0 from Waveshare's example for the
// 1.47" TOUCH model, JD9853 (offset 34), AXS5106L with mirrored raw X.
namespace panel {
constexpr int DC=15,CS=14,RST=22,BL=23,TP_RST=20,TP_IRQ=21,W=172,H=320;
constexpr int STRIP=8;
static uint16_t buf[W*STRIP];
static int lineY;
static volatile bool pressed=false;
static bool touchAlive=false, touchTested=false, blank=false;
static uint32_t activity,previousTouch,painted=0xffffffff;
static int8_t pulse=0;
static uint32_t pulseAt=0;
static void ARDUINO_ISR_ATTR tap(){pressed=true;}
static void command(uint8_t op,const uint8_t *data=nullptr,uint8_t size=0){
  digitalWrite(DC,LOW);SPI.write(op);digitalWrite(DC,HIGH);
  if(size)SPI.writeBytes(data,size);
}
static void begin(){
  pinMode(4,OUTPUT);digitalWrite(4,HIGH); // SD chip select
  pinMode(BL,OUTPUT);digitalWrite(BL,LOW);pinMode(DC,OUTPUT);pinMode(CS,OUTPUT);digitalWrite(CS,HIGH);
  pinMode(RST,OUTPUT);digitalWrite(RST,LOW);delay(30);digitalWrite(RST,HIGH);delay(140);
  SPI.begin(1,-1,2,-1);
  SPI.beginTransaction(SPISettings(20000000,MSBFIRST,SPI_MODE0));
  digitalWrite(CS,LOW);
  command(0x11);delay(120);
  static const uint8_t seq[]={
    0xdf,2,0x98,0x53,0xb2,1,0x23,0xb7,4,0,0x47,0,0x6f,
    0xbb,6,0x1c,0x1a,0x55,0x73,0x63,0xf0,0xc0,2,0x44,0xa4,0xc1,1,0x16,
    0xc3,8,0x7d,7,0x14,6,0xcf,0x71,0x72,0x77,
    0xc4,12,0,0,0xa0,0x79,0x0b,0x0a,0x16,0x79,0x0b,0x0a,0x16,0x82,
    0xc8,32,0x3f,0x32,0x29,0x29,0x27,0x2b,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0d,4,0,
    0x3f,0x32,0x29,0x29,0x27,0x2b,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0d,4,0,
    0xd0,5,4,6,0x6b,0x0f,0,0xd7,2,0,0x30,0xe6,1,0x14,0xde,1,1,0xb7,5,3,0x13,0xef,0x35,0x35,
    0xc1,3,0x14,0x15,0xc0,0xc2,2,6,0x3a,0xc4,2,0x72,0x12,0xbe,1,0,0xde,1,2,
    0xe5,3,0,2,0,0xe5,3,1,2,0,0xde,1,0,0x35,1,0,0x3a,1,5,
    0x2a,4,0,0x22,0,0xcd,0x2b,4,0,0,1,0x3f,0xde,1,2,0xe5,3,0,2,0,
    0xde,1,0,0x36,1,0,0x21,0};
  for(size_t i=0;i<sizeof(seq);){uint8_t size=seq[i+1];command(seq[i],seq+i+2,size);i+=size+2;}
  delay(10);command(0x29);digitalWrite(CS,HIGH);SPI.endTransaction();
  Wire.begin(18,19,400000); Wire.setTimeOut(30);
  pinMode(TP_RST,OUTPUT);digitalWrite(TP_RST,LOW);delay(200);digitalWrite(TP_RST,HIGH);delay(300);
  pinMode(TP_IRQ,INPUT_PULLUP);attachInterrupt(TP_IRQ,tap,FALLING);
  Wire.beginTransmission(0x63);Wire.write(8);touchAlive=Wire.endTransmission()==0;
  activity=millis();
}
static inline uint16_t mix(uint16_t a,uint16_t b,int v){
  if(v==15)return b;
  return (((((a>>11)*(15-v)+(b>>11)*v)/15)<<11) |
          (((((a>>5)&63)*(15-v)+((b>>5)&63)*v)/15)<<5) |
          (((a&31)*(15-v)+(b&31)*v)/15));
}
static void roundBox(int x,int y,int w,int h,int r,uint16_t color){
  for(int yp=max(y,lineY);yp<min(lineY+STRIP,y+h);yp++){
    int d=max(0,r-1-min(yp-y,y+h-1-yp)),in=0;
    while(in<r && (r-1-in)*(r-1-in)+d*d>r*r)in++;
    uint16_t *p=buf+(yp-lineY)*W+x+in;
    std::fill_n(p,w-2*in,color);
  }
}
static void label(int cx,int cy,const Label& text,uint16_t color=0xffff){
  int x=cx-text.w/2,y=cy-text.h/2;
  for(int yp=max(y,lineY);yp<min(lineY+STRIP,y+text.h);yp++){
    int pos=(yp-y)*text.w;
    for(int i=0;i<text.w;i++,pos++){
      uint8_t v=text.gray[pos>>1];v=pos%2?v&15:v>>4;
      if(v&&x+i>=0&&x+i<W){auto &p=buf[(yp-lineY)*W+x+i];p=mix(p,color,v);}
    }
  }
}
constexpr uint16_t BG=0x0905,INK=0x08e4,CARD=0x19c8,MINT=0x67d6,MUTED=0x9d77;
static void wake(){blank=false;activity=millis();painted=0xffffffff;}
static void feedback(uint8_t key){pulse=key;pulseAt=millis();wake();}
#include "schedule_ui.h"
#include "app_display.h"
static void draw(const sky::Radio &r,uint8_t hs){
  mobile::screen.expire();
  if(millis()-activity>120000 && !blank){blank=true;digitalWrite(BL,LOW);}
  if(blank)return;
  if(millis()-pulseAt>(pulse==13?1800u:300u))pulse=0;
  uint32_t code=r.phase|(r.known<<4)|(r.power<<5)|(r.mode<<6)|(hs<<10)|(touchTested<<13)|(pulse<<14)|(r.sent()/3<<20);
  uint32_t view=uint32_t(day::plan.localMinute+1) | (screen<<11) | (day::plan.stage<<13) |
    (day::plan.s.enabled<<17) | (uint32_t(day::plan.storageOK)<<18) | (uint32_t(day::plan.s.hold)<<19);
  uint32_t draft=draftStart|(draftDaily<<11);
  static uint32_t appView=0;
  if(code==painted && view==viewCode && draft==draftCode && appView==mobile::screen.revision)return;
  appView=mobile::screen.revision;
  viewCode=view;draftCode=draft;
  painted=code;
  SPI.beginTransaction(SPISettings(32000000,MSBFIRST,SPI_MODE0));digitalWrite(CS,LOW);
  const uint8_t xbounds[]={0,34,0,205},ybounds[]={0,0,1,63};
  command(0x2a,xbounds,4);command(0x2b,ybounds,4);command(0x2c);
  for(lineY=0;lineY<H;lineY+=STRIP){
    std::fill_n(buf,W*STRIP,BG);
    if(mobile::screen.open){drawApp();SPI.writePixels(buf,sizeof(buf));continue;}
    if(screen && r.phase==sky::LINKED){drawPlan();SPI.writePixels(buf,sizeof(buf));continue;}
    if(r.phase==sky::LINKED){
      label(38,21,Brand);
      roundBox(72,18,6,6,3,hs>=2?MINT:hs==1?0xfe08:MUTED);
      if(day::plan.localMinute>=0)showTime(102,21,day::plan.localMinute,MUTED);
      roundBox(127,4,39,32,9,CARD);label(146,20,App,MINT);
    }else label(86,22,Title);
    if(r.phase==sky::LINKED){
      bool on=r.known&&r.power;
      roundBox(8,41,156,46,14,(pulse==9||pulse==10)?0xffff:on?MINT:CARD);
      label(86,64,r.known?(on?On:Off):Toggle,(on||(pulse==9||pulse==10))?INK:0xffff);
      const Label* names[]={&Scene1,&Scene2,&Scene3,&Scene4,&Scene5,&Scene6};
      const uint16_t dots[]={0x2edf,0x9f9f,0xff06,0xfcd3,0xfaeb,0x9ebf};
      for(int i=0;i<6;i++){
        int x=(i%2)*81+8,y=(i/2)*46+93;
        bool active=i==5 ? (day::plan.stage&&!day::plan.s.hold) : (r.mode==i+1&&(!r.known||on));
        roundBox(x,y,75,41,10,pulse==i+1?0xffff:active?dots[i]:CARD);
        roundBox(x+32,y+6,11,3,1,(active||pulse==i+1)?INK:dots[i]);
        label(x+37,y+24,*names[i],(active||pulse==i+1)?INK:0xffff);
      }
      for(int i=0;i<2;i++){
        int x=8+i*81;
        roundBox(x,231,75,40,12,pulse==7+i?MINT:CARD);
        label(x+37,251,i?Up:Dn,pulse==7+i?INK:MINT);
      }
      roundBox(8,277,156,38,10,CARD);
      uint8_t st=day::plan.stage;
      roundBox(19,292,8,8,4,st?colors[st]:day::plan.s.enabled?MINT:MUTED);
      label(86,296,!day::plan.storageOK?ErrSave:pulse==13?Outside:day::plan.s.hold?Manual:PlanTitle,day::plan.s.enabled||st?MINT:0xffff);
      label(146,295,Arrow,MUTED);
    }else{
      bool pairing=r.phase==sky::PAIRING||r.phase==sky::CONFIRM_BLINK;
      roundBox(10,50,152,162,17,CARD);
      label(86,74,Info,MINT);
      label(86,109,r.phase==sky::START?Starting:r.phase==sky::READY?Ready:pairing?Pairing:r.phase==sky::IDENTIFY?Wait:Ready2);
      label(86,143,r.phase<=sky::READY?Usb:pairing?Blink:r.phase==sky::IDENTIFY?Wait2:Err,MUTED);
      label(86,164,r.phase<=sky::READY?Help:pairing?Blink2:r.phase==sky::IDENTIFY?Wait3:Err2,MUTED);
      if(pairing){roundBox(24,189,124,4,2,BG);roundBox(24,189,max(4,124*int(r.sent())/53),4,2,MINT);}
      roundBox(10,233,152,54,15,touchTested?MINT:CARD);
      label(86,260,touchTested?Good:Touch,touchTested?INK:MINT);
    }
    SPI.writePixels(buf,sizeof(buf));
  }
  digitalWrite(CS,HIGH);SPI.endTransaction();digitalWrite(BL,HIGH);
}
static void check(sky::Radio &r){
  if(!pressed)return;
  pressed=false;
  Wire.beginTransmission(0x63);Wire.write(1);
  if(Wire.endTransmission()!=0||Wire.requestFrom(uint8_t(0x63),size_t(14))!=14)return;
  uint8_t d[14];Wire.readBytes(d,14);
  int x=171-(((d[2]&15)<<8)|d[3]),y=((d[4]&15)<<8)|d[5];
  if(d[1]!=1||x<0||x>=172||y>=320)return;
  touchAlive=true;
  uint32_t now=millis(),elapsed=now-previousTouch;
  previousTouch=now;
  if(elapsed<270)return;
  if(blank){wake();return;}
  activity=now;
  if(r.phase!=sky::LINKED){if(y>216)touchTested=true;return;}
  if(mobile::screen.open){mobile::screen.tap(x,y);wake();return;}
  if(!screen && x>=125 && y<39){mobile::screen.enter();wake();return;}
  if(screen || y>=276){planTap(r,x,y);return;}
  uint8_t key=0;
  if(y>=40&&y<=88)key=(r.power?9:10);
  if(y>=92&&y<=226)key=1+2*((y-92)/46)+(x>=86);
  if(y>=230&&y<=272)key=(x>=86?8:7);
  if(key&&day::plan.action(r,key,millis()))feedback(key);
  else if(key==6)feedback(13);
  if(y<40)r.refresh();
}
}
