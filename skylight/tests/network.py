"""Exercise actual lifecycle code with a fake network, timer and HTTP task."""
from pathlib import Path
import tempfile,subprocess
src=Path(__file__).resolve().parents[1]
text=(src/'Skylight/app_server.h').read_text()
code=r'''
#include "Arduino.h"
#include <atomic>
#include "app_model.h"
namespace day {static std::atomic<bool> synced{true},ntpSynced{true};}
struct Address{
  int last=8;
  operator uint32_t()const{return last;}
  unsigned operator[](int i)const{int ip[]={192,0,2,last};return ip[i];}
};
constexpr int WL_CONNECTED=1,ESP_OK=0,pdPASS=1;
struct WifiMock{
  int state=1;
  Address ip{};
  int status(){return state;}
  Address localIP(){return ip;}
  int RSSI(){return -50;}
} WiFi;
namespace mobile{
  using httpd_handle_t=void*;
  static httpd_handle_t service=nullptr;
  static std::atomic<bool> accepting{false};
  static int starts=0,stops=0;
  static bool aliveTask=true,canStart=true,persisted=false;
  bool enableWeb(bool enable){persisted=enable;return true;}
  void qr(){}
  void vTaskDelete(void*){}
  int xTaskCreate(void (*task)(void*),const char*,int,void* arg,int,void*){task(arg);return pdPASS;}
  bool startServer(){if(!canStart)return false;service=&starts;starts++;return true;}
  int httpd_stop(void* server){assert(server==service);stops++;return ESP_OK;}
  void httpd_queue_work(void*,void (*fn)(void*),void*){if(aliveTask)fn(nullptr);}
'''
code+=text[text.index('static std::atomic<bool> reopen'):text.index('static void tick(sky::Radio')]
code+=r'''
}
using namespace mobile;
static void turn(uint32_t wait=1250){timer+=wait;network();}
int main(){
  turn();assert(!service&&!accepting);
  screen.enter();turn();assert(screen.ready&&accepting&&persisted&&starts==1);
  screen.leave();WiFi.state=0;turn();assert(!service&&!accepting&&!screen.ready&&stops==1);
  WiFi.state=1;connected(2);turn();assert(accepting&&starts==2);
  WiFi.ip.last=77;turn();assert(!accepting);turn();
  assert(screen.ready&&starts==3&&!strcmp(screen.address,"192.0.2.77:8080"));
  connected(3);turn();turn();assert(accepting&&starts==4);
  for(int i=0;i<6;i++)turn(15010);
  assert(starts==4&&accepting);
  aliveTask=false;for(int i=0;i<4;i++)turn(15010);
  assert(!service&&!accepting);
  canStart=false;turn();assert(screen.failed&&!accepting);
  canStart=aliveTask=true;turn();assert(screen.ready&&accepting&&starts==5);
  screen.disableRequested=true;turn();assert(!accepting&&!service&&!persisted);
  connected(4);turn();assert(!service&&!accepting);
  puts("Network loss, IP change, callback, idle heartbeat, stalled task, failed start, physical disable passed.");
}
'''
with tempfile.TemporaryDirectory() as folder:
    exe=Path(folder)/'test'
    subprocess.run(['g++','-std=c++17','-I'+str(src/'tests/mock'),'-I'+str(src/'Skylight'),'-x','c++','-','-o',str(exe)],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
