constexpr int BLE_GAP_EVENT_DISC=1,BLE_OWN_ADDR_PUBLIC=0,BLE_HS_FOREVER=999999,BLE_GAP_CONN_MODE_NON=0,BLE_GAP_DISC_MODE_NON=0;
struct ble_gap_event{int type;struct {uint8_t length_data;struct {uint8_t val[6];}addr;const uint8_t*data;}disc;};
struct ble_gap_disc_params{int itvl,window,passive,filter_duplicates;};
struct ble_gap_adv_params{int conn_mode,disc_mode,itvl_min,itvl_max,channel_map;};
using Evt=int(*)(ble_gap_event*,void*);
static Evt cb;static void*arg;static bool scanning=false;
inline bool ble_gap_disc_active(){return scanning;}
inline void ble_gap_disc_cancel(){scanning=false;}
inline int ble_gap_disc(int,int,const ble_gap_disc_params*,Evt f,void*a){cb=f;arg=a;scanning=true;return 0;}
inline int ble_gap_adv_set_data(uint8_t*,size_t){return 0;}
inline bool ble_gap_adv_active(){return false;}
inline int ble_gap_adv_start(int,void*,int,ble_gap_adv_params*,Evt,void*){return 0;}
