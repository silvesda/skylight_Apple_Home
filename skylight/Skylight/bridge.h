#pragma once
#include <esp_random.h>
#include <nvs.h>
#include "day_clock.h"
#include "app_server.h"

namespace bridge {
static sky::Radio radio;
static bool useHome=false;
static char pinCode[9]={};
static uint8_t homeState(){
  if(!useHome)return 0;
  auto s=homeSpan.getStatus().first;
  if(s==HS_CONNECTED||s==HS_PAIRED)return 3;
  if(s==HS_PAIRING_NEEDED)return 2;
  return 1;
}
static void info(const char *name){
  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new Characteristic::Name(name);
}
struct Bulb:Service::LightBulb{
  SpanCharacteristic *value;
  uint32_t changed=0;
  Bulb(){value=new Characteristic::On(radio.known&&radio.power);}
  boolean update() override{
    uint8_t key=value->getNewVal<bool>()?10:9;
    if(!day::plan.action(radio,key,millis()))return false;
    changed=millis();panel::feedback(key);return true;
  }
  void loop() override{
    if(radio.known && millis()-changed>=3000 && value->getVal<bool>()!=radio.power)
      value->setVal(radio.power);
  }
};
struct Key:Service::Switch{
  SpanCharacteristic *value=new Characteristic::On(false);
  uint8_t key;
  explicit Key(int k):key(k){}
  boolean update() override{
    if(!value->getNewVal<bool>())return true;
    if(!day::plan.action(radio,key,millis()))return false;
    if(key<=10)panel::feedback(key);
    return true;
  }
  void loop() override{
    if(value->getVal<bool>()&&value->timeVal()>450)value->setVal(false);
  }
};
struct Daily:Service::Switch{
  SpanCharacteristic *value=new Characteristic::On(day::plan.s.enabled!=0);
  boolean update() override{
    bool on=value->getNewVal<bool>();
    if(!on)radio.discardAuto();
    day::plan.configure(day::plan.s.start,on);
    return day::save();
  }
  void loop() override{
    bool enabled=day::plan.s.enabled;
    if(value->getVal<bool>()!=enabled)value->setVal(enabled);
  }
};
static void enableHome(){
  // The setup code is generated on board, never compiled in or printed in log output.
  uint32_t n;
  do {n=10000000+esp_random()%90000000;} while(n%11111111==0||n==12345678||n==87654321);
  snprintf(pinCode,sizeof(pinCode),"%08lu",(unsigned long)n);
  homeSpan.setLogLevel(-1).setSerialInputDisable(true);
  homeSpan.setPairingCode(pinCode);
  nvs_handle_t srp;size_t len=0;
  if(nvs_open("SRP",NVS_READONLY,&srp)!=ESP_OK)return;
  bool valid=nvs_get_blob(srp,"VERIFYDATA",nullptr,&len)==ESP_OK&&len>0;
  nvs_close(srp);
  if(!valid)return;
  homeSpan.setHostNameSuffix("").setConnectionTimes(5,30,5);
  homeSpan.setConnectionCallback(mobile::connected);
  homeSpan.begin(Category::Bridges,"Skylight C6","skylight","Waveshare C6");
  info("Skylight C6");
  info("Skylight");new Bulb();
  const char *names[]={"Refresh","Energize","Focus","Relax","Rest","Tagesplan fortsetzen","Dunkler","Heller"};
  for(int i=0;i<8;i++){info(names[i]);new Key(i+1);}
  // The original accessory order and IDs stay unchanged on upgrade.
  info("Aufstehen");new Key(11);
  info("Zu Bett gehen");new Key(12);
  info("Tagesplan");new Daily();
  useHome=true;
}
static void report(){
  Serial.printf("SKY1 APP %s\n",mobile::screen.ready?mobile::screen.address:"-");
  Serial.printf("SKY1 S %u %d %u %u %u %lu %u\n",unsigned(radio.phase),radio.known?int(radio.power):-1,
     unsigned(radio.mode),unsigned(panel::touchTested?2:panel::touchAlive?1:0),unsigned(homeState()),
     (unsigned long)ESP.getFreeHeap()/1024,unsigned(radio.sent()));
  Serial.printf("SKY1 DAY %u %u %d %u %u %u %u\n",unsigned(day::plan.s.start),
     unsigned(day::plan.s.enabled),day::plan.localMinute,unsigned(day::plan.stage),
     unsigned(day::plan.storageOK),unsigned(day::plan.s.kind),unsigned(day::plan.s.energy));

}
static int nibble(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static bool decode(char *out,size_t maxLen,const char *s){
  size_t n=strlen(s);
  if((n%2)||n>2*maxLen)return false;
  for(size_t i=0;i<n;i+=2){
    int a=nibble(s[i]),b=nibble(s[i+1]);
    if(a<0||b<0||a*16+b==0)return false;
    out[i/2]=a*16+b;
  }
  out[n/2]=0;return true;
}
static void credentials(char *data){
  if(radio.phase!=sky::LINKED){Serial.println("SKY1 ERROR");return;}
  char *sep=strchr(data,' ');
  if(!sep){Serial.println("SKY1 ERROR");return;}
  *sep=0;
  char name[33]{},pass[64]{};
  if(!decode(name,32,data)||!*name||!decode(pass,63,sep+1)||strlen(pass)<8){
    Serial.println("SKY1 ERROR");return;
  }
  homeSpan.setWifiCredentials(name,pass);
  memset(pass,0,sizeof(pass));
  Preferences p;
  if(!p.begin("skyc6",false)||p.putBool("wifi",true)!=1){Serial.println("SKY1 ERROR");return;}
  p.end();
  Serial.println("SKY1 RESTART");Serial.flush();delay(300);ESP.restart();
}
static void command(char *line){
  if(strncmp(line,"SKY1 ",5))return;
  line+=5;
  if(!strcmp(line,"STAT")){report();return;}
  if(!strcmp(line,"CODE")&&homeState()==2){Serial.printf("SKY1 CODE %s\n",pinCode);return;}
  if(!strncmp(line,"WIFI ",5)){credentials(line+5);return;}
  bool ok=false;
  if(!strcmp(line,"PAIR"))ok=radio.pair();
  else if(!strcmp(line,"BLINK"))ok=radio.confirm();
  else if(!strcmp(line,"CANCEL"))ok=radio.cancel();
  else if(!strcmp(line,"REFRESH")){radio.refresh();ok=true;}
  else if(radio.linked() && !strncmp(line,"TIME ",5))ok=day::setFromUsb(line+5);
  else if(radio.linked() && !strncmp(line,"DAY ",4)){
    char *val=line+4;
    if(strlen(val)==8 && val[6]==' ' && val[7]>='1' && val[7]<='3' &&
       strspn(val,"0123456789")==4 && val[4]==' ' &&
       (val[5]=='0'||val[5]=='1') && atoi(val)<1440){
      if(val[5]=='0' && day::plan.s.enabled)radio.discardAuto();
      day::plan.configure(atoi(val),val[5]=='1',val[7]-'0');
      ok=day::save();
    }
  }else if(!strncmp(line,"KEY ",4)){
    int key=atoi(line+4);
    if(key>=1&&key<=12&&day::plan.action(radio,key,millis())){
      ok=true;if(key<=10)panel::feedback(key);
    }
  }
  if(!ok)Serial.println("SKY1 ERROR");
  else panel::wake();
  report();
}
static void readUsb(){
  static char input[224];
  static size_t used=0;
  static bool bad=false;
  static uint32_t prev=0;
  if(used&&millis()-prev>2500){memset(input,0,sizeof(input));used=0;bad=false;}
  for(int i=0;i<220&&Serial.available();i++){
    int c=Serial.read();
    if(c<0)break;
    prev=millis();
    if(c=='\n'){
      if(!bad){input[used]=0;command(input);}
      memset(input,0,sizeof(input));used=0;bad=false;
    }else if(c!='\r'){
      if(c<32||c>126||used+1>=sizeof(input))bad=true;
      else input[used++]=char(c);
    }
  }
}
static void setup(){
  Serial.setRxBufferSize(512);Serial.begin(115200);
  panel::begin();panel::draw(radio,0);
  radio.begin();day::init();mobile::restore();
  Preferences cfg;
  if(cfg.begin("skyc6",true)){
    const bool wifi=cfg.getBool("wifi",false);
    cfg.end();
    if(wifi&&radio.phase==sky::LINKED)enableHome();
  }
  panel::wake();report();
}
static void tick(){
  readUsb();
  radio.tick();
  if(useHome)homeSpan.poll();
  panel::check(radio);
  day::update(radio,useHome);
  mobile::tick(radio,homeState());
  panel::draw(radio,homeState());
  delay(4);
}
}
