#pragma once
#include <esp_http_server.h>
#include <mdns.h>
#include <qrcode.h>
#include "web_policy.h"
#include "app_model.h"
#include "app_assets.h"

namespace mobile {
// Only the IDF HTTP task receives and sends data. Small bounded messages cross
// into loop(). Neither sockets nor slow clients block the schedule or BLE.
static httpd_handle_t service=nullptr;
static QueueHandle_t inbox=nullptr,outbox=nullptr;
static std::atomic<bool> accepting{false};
static void headers(httpd_req_t *req){
  httpd_resp_set_hdr(req,"Cache-Control","no-store");
  httpd_resp_set_hdr(req,"X-Frame-Options","DENY");
  httpd_resp_set_hdr(req,"Referrer-Policy","no-referrer");
  httpd_resp_set_hdr(req,"X-Content-Type-Options","nosniff");
}
static esp_err_t error(httpd_req_t *req,int status){
  const char *msg=status==401?"401 Unauthorized":status==403?"403 Forbidden":
    status==400?"400 Bad Request":status==409?"409 Conflict":status==429?"429 Too Many Requests":
    status==507?"507 Insufficient Storage":"503 Service Unavailable";
  httpd_resp_set_status(req,msg);
  httpd_resp_set_type(req,"application/json");
  httpd_resp_sendstr(req,"{}");
  return ESP_FAIL; // discard unread request bytes and close the socket
}
static bool localRequest(httpd_req_t *req,bool writing=false){
  char host[48]{},origin[60]{},type[8]{};
  if(httpd_req_get_hdr_value_str(req,"Host",host,sizeof host)!=ESP_OK)return false;
  const auto ip=WiFi.localIP();
  char local[22]{};
  snprintf(local,sizeof local,"%u.%u.%u.%u:%u",ip[0],ip[1],ip[2],ip[3],unsigned(PORT));
  if(!localHost(host,local))return false;
  if(!writing)return true;
  if(httpd_req_get_hdr_value_str(req,"X-Skylight",type,sizeof type)!=ESP_OK)return false;
  if(httpd_req_get_hdr_value_len(req,"Origin") &&
     httpd_req_get_hdr_value_str(req,"Origin",origin,sizeof origin)!=ESP_OK)return false;
  return samePage(host,origin,type);
}
static esp_err_t files(httpd_req_t *req){
  headers(req);
  if(!accepting.load() || req->content_len)return error(req,503);
  if(!localRequest(req))return error(req,403);
  const char *url=req->uri;
  if(!strcmp(url,"/")){
    httpd_resp_set_type(req,"text/html; charset=utf-8");
    httpd_resp_set_hdr(req,"Content-Encoding","gzip");
    httpd_resp_set_hdr(req,"Content-Security-Policy",
      "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src 'self' data:; "
      "connect-src 'self'; manifest-src 'self'; form-action 'none'; frame-ancestors 'none'; base-uri 'none'");
    return httpd_resp_send(req,(const char*)appGzip,sizeof appGzip);
  }
  if(!strcmp(url,"/manifest.webmanifest")){
    httpd_resp_set_type(req,"application/manifest+json");
    return httpd_resp_send(req,(const char*)manifest,sizeof manifest);
  }
  httpd_resp_set_type(req,"image/png");
  if(!strcmp(url,"/icon-512.png"))return httpd_resp_send(req,(const char*)bigPNG,sizeof bigPNG);
  return httpd_resp_send(req,(const char*)iconPNG,sizeof iconPNG);
}
static esp_err_t api(httpd_req_t *req){
  headers(req);
  if(!accepting.load())return error(req,503);
  static uint32_t sequence=0;
  Request q;
  q.op=!strcmp(req->uri,"/api/status")?STATUS:CONTROL;
  if(!localRequest(req,q.op==CONTROL))return error(req,403);
  if(q.op==CONTROL){
    if(!req->content_len || req->content_len>=sizeof q.command)return error(req,400);
    unsigned got=0;
    while(got<req->content_len){
      int n=httpd_req_recv(req,q.command+got,req->content_len-got);
      if(n<=0)return error(req,400);
      got+=n;
    }
    if(strlen(q.command)!=got)return error(req,400);
  }else if(req->content_len)return error(req,400);
  q.seq=++sequence;q.started=millis();
  if(!xQueueSend(inbox,&q,0))return error(req,503);
  Reply result;
  do{
    if(!xQueueReceive(outbox,&result,pdMS_TO_TICKS(2100)))return error(req,503);
  }while(q.seq!=result.seq);
  if(result.status!=200)return error(req,result.status);
  httpd_resp_set_type(req,"application/json; charset=utf-8");
  return httpd_resp_sendstr(req,result.json);
}
static bool route(const char *path,httpd_method_t method,esp_err_t (*handler)(httpd_req_t*)){
  httpd_uri_t uri{};
  uri.uri=path;uri.method=method;uri.handler=handler;
  return httpd_register_uri_handler(service,&uri)==ESP_OK;
}
static bool startServer(){
  if(service)return true;
  if(!inbox)inbox=xQueueCreate(1,sizeof(Request));
  if(!outbox)outbox=xQueueCreate(1,sizeof(Reply));
  if(!inbox||!outbox)return false;
  httpd_config_t c=HTTPD_DEFAULT_CONFIG();
  // Port 80 belongs to HomeSpan. Avoid a second mDNS responder.
  c.server_port=PORT;c.max_open_sockets=3;c.lru_purge_enable=true;
  c.recv_wait_timeout=3;c.send_wait_timeout=4;c.max_req_hdr_len=1792;
  c.stack_size=6400;c.task_priority=2;
  if(httpd_start(&service,&c)!=ESP_OK){service=nullptr;return false;}
  if(route("/",HTTP_GET,files) && route("/apple-touch-icon.png",HTTP_GET,files)
    && route("/icon-512.png",HTTP_GET,files) && route("/favicon.ico",HTTP_GET,files)
    && route("/manifest.webmanifest",HTTP_GET,files)
    && route("/api/status",HTTP_GET,api) && route("/api/control",HTTP_POST,api))return true;
  httpd_stop(service);service=nullptr;return false;
}
static void copyQR(esp_qrcode_handle_t qr){
  int n=esp_qrcode_get_size(qr);
  if(n>33 || n<=0)return;
  screen.side=n;
  for(int y=0;y<n;y++){
    screen.row[y]=0;
    for(int x=0;x<n;x++)if(esp_qrcode_get_module(qr,x,y))screen.row[y]|=uint64_t(1)<<x;
  }
}
static void qr(){
  const char *url="http://skylight.local:8080/";
  esp_qrcode_config_t qrConfig=ESP_QRCODE_CONFIG_DEFAULT();
  qrConfig.display_func=copyQR;qrConfig.max_qrcode_version=4;qrConfig.qrcode_ecc_level=ESP_QRCODE_ECC_MED;
  screen.side=0;esp_qrcode_generate(&qrConfig,url);
}
static bool enableWeb(bool enable){
  Preferences pref;
  if(!pref.begin("skylightweb",false))return false;
  bool ok=pref.putBool("open04",enable)==1;
  if(!enable&&pref.isKey("key"))pref.remove("key"); // revoke old 0.3 clients too
  pref.end();return ok;
}
static void restore(){
  Preferences pref;
  if(!pref.begin("skylightweb",true))return;
  if(pref.isKey("open04"))screen.enabled=pref.getBool("open04",false);
  else{
    // Preserve whether web access was enabled in the previous release.
    uint8_t legacy[16]{};
    if(pref.getBytesLength("key")==16 && pref.getBytes("key",legacy,16)==16)
      for(auto b:legacy)if(b)screen.enabled=true;
  }
  pref.end();
}
static std::atomic<bool> reopen{false},stopping{false};
static std::atomic<uint32_t> heartbeat{0};
static void connected(int count){if(count>1)reopen=true;}
static void alive(void*){heartbeat=millis();}
// Stopping HTTP can wait on a client. Keep the light and scheduler responsive.
static void stopWorker(void *arg){
  if(httpd_stop((httpd_handle_t)arg)==ESP_OK)service=nullptr;
  else reopen=true;
  stopping=false;
  vTaskDelete(nullptr);
}
static void recycle(){
  accepting=false;
  if(screen.ready){screen.ready=false;screen.address[0]=0;screen.revision++;}
  if(!service||stopping)return;
  stopping=true;
  if(xTaskCreate(stopWorker,"webStop",3072,service,2,nullptr)!=pdPASS){
    stopping=false;reopen=true;
  }
}
static void network(){
  auto &v=screen;
  if(v.disableRequested){
    v.disableRequested=false;v.enableRequested=false;
    if(enableWeb(false)){
      v.enabled=false;if(!stopping)recycle();
    }else{v.failed=v.open=true;v.since=millis();}
    v.revision++;return;
  }
  static uint32_t checked=0,lastProbe=0;
  if(stopping || (!v.enableRequested && millis()-checked<1200))return;
  checked=millis();
  if(v.enableRequested&&!v.enabled){
    if(!enableWeb(true)){v.enableRequested=false;v.failed=true;v.revision++;return;}
    v.enabled=true;
  }
  if(!v.enabled)return;
  if(WiFi.status()!=WL_CONNECTED || !uint32_t(WiFi.localIP())){
    v.enableRequested=false;recycle();return;
  }
  const auto ip=WiFi.localIP();
  char local[22]{};
  snprintf(local,sizeof local,"%u.%u.%u.%u:%u",ip[0],ip[1],ip[2],ip[3],unsigned(PORT));
  bool again=reopen.exchange(false);
  if(service&&(again||(v.ready&&strcmp(local,v.address)))){
    recycle();return;
  }
  if(!service){
    if(!startServer()){
      v.enableRequested=false;v.failed=true;v.ready=false;v.revision++;return;
    }
    heartbeat=millis();lastProbe=millis();
  }
  if(millis()-lastProbe>=15000){
    lastProbe=millis();
    uint32_t prev=heartbeat.load();
    if(millis()-prev>46000){recycle();return;}
    httpd_queue_work(service,alive,nullptr);
  }
  v.signal=WiFi.RSSI();
  v.timeSource=!day::synced.load()?0:day::ntpSynced.load()?2:1;
  bool changed=!v.ready||strcmp(local,v.address);
  if(changed){
    strcpy(v.address,local);
    v.ready=true;v.failed=false;accepting=true;v.revision++;
  }
  if(v.open && !v.confirm && (v.enableRequested || changed)){
    v.enableRequested=false;v.since=millis();qr();v.revision++;
  }
}
static void tick(sky::Radio &r,int home){
  if(!screen.enabled && !screen.open && !screen.disableRequested)return;
  screen.expire();
  network();
  Request q;
  if(inbox && xQueueReceive(inbox,&q,0)){
    Reply result;
    dispatch(q,result,r,day::plan,home,day::save,millis());
    xQueueOverwrite(outbox,&result);
  }
}
}
