#include "cast.h"
#if SW_CAST
#include "radio.h"
#include <Arduino.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <mdns.h>
#include <atomic>

struct Found { char id[40], name[32]; IPAddress ip; uint16_t port; };
static Found found[CAST_LIST]; static int foundN; static std::atomic<bool> quit,running;
struct Shared { uint8_t state; char list[CAST_LIST][32]; uint8_t count; char dev[32]; CastInfo info; };
static Shared sh; static bool shNew; static SemaphoreHandle_t lock_; static QueueHandle_t keys;   // sh en shNew alleen met lock_
static constexpr uint8_t PICK=0x80;

template<class F> static void share(F f){ xSemaphoreTake(lock_,portMAX_DELAY); f(sh); shNew=true; xSemaphoreGive(lock_); }
static void state(uint8_t s){ share([&](Shared& q){ q.state=s; }); }

// ---- Zoeken (mDNS) -------------------------------------------------------------
static const char* txt(const mdns_result_t* r,const char* k){ for(size_t i=0;i<r->txt_count;i++) if(r->txt[i].key&&r->txt[i].value&&!strcmp(r->txt[i].key,k)) return r->txt[i].value; return ""; }
static void search(uint32_t ms){
  mdns_result_t* all=nullptr; if(mdns_query_ptr("_googlecast","_tcp",ms,CAST_LIST,&all)!=ESP_OK) return;
  for(auto* r=all;r;r=r->next){ const mdns_ip_addr_t* a=r->addr; while(a&&a->addr.type!=ESP_IPADDR_TYPE_V4) a=a->next; if(!a||!r->port||!r->instance_name) continue;
    Found d; const char *id=txt(r,"id"),*fn=txt(r,"fn"); strlcpy(d.id,id[0]?id:r->instance_name,sizeof d.id); castFold(d.name,sizeof d.name,fn[0]?fn:r->instance_name); d.ip=IPAddress(a->addr.u_addr.ip4.addr); d.port=r->port;
    int i=0; while(i<foundN&&strcmp(found[i].id,d.id)) i++; if(i<CAST_LIST){ found[i]=d; if(i==foundN) foundN++; } }
  mdns_query_results_free(all); }

static bool take(uint8_t& k,uint32_t ms){ return xQueueReceive(keys,&k,pdMS_TO_TICKS(ms))==pdTRUE; }
// Geeft het gekozen apparaat, of -1. last: het vorige apparaat, daar gaat het vanzelf naartoe. ask: altijd laten kiezen.
static int choose(const char* last,bool ask){
  state(CS_SEARCH); foundN=0; auto known=[&]{ for(int i=0;i<foundN;i++) if(!strcmp(found[i].id,last)) return i; return -1; };
  for(int i=0;i<5&&!quit;i++){ search(1500); int k=known(); if(!ask&&k>=0) return k; if(i>=1&&foundN) break; }
  if(quit) return -1; if(!foundN){ state(CS_NONE); return -1; } if(!ask&&foundN==1&&!last[0]) return 0;
  share([](Shared& q){ q.state=CS_LIST; q.count=foundN; for(int i=0;i<foundN;i++) strcpy(q.list[i],found[i].name); });
  uint8_t k; while(!quit) if(take(k,100)&&(k&PICK)&&(k&~PICK)<foundN) return k&~PICK;
  return -1; }

// ---- Verbinding ------------------------------------------------------------------
static bool sendTo(void* c,const uint8_t* d,size_t n){ return ((NetworkClientSecure*)c)->write(d,n)==n; }
enum End { END_FAIL, END_DEVICE };       // END_DEVICE: ander apparaat gekozen
static End control(const Found& d,uint8_t* buf){
  NetworkClientSecure net; net.setInsecure();   // een Chromecast heeft een eigen certificaat; er gaat niets geheims overheen
  net.setHandshakeTimeout(10); if(!net.connect(d.ip,d.port,4000)||quit) return END_FAIL;
  CastLink link; link.begin(sendTo,&net,millis()); uint32_t have=0,need=4,shown=0; bool body=false,on=false;
  while(!quit){
    bool draw=false; int n;
    while(!quit&&(n=net.read(buf+have,need-have))>0){ have+=n; if(have<need) continue; have=0;
      if(!body){ need=(uint32_t)buf[0]<<24|(uint32_t)buf[1]<<16|(uint32_t)buf[2]<<8|buf[3]; if(!need||need>CAST_MAX) return END_FAIL; body=true; }
      else { draw|=link.message(buf,need,millis()); need=4; body=false; } }
    if(!link.tick(millis())||!net.connected()) return END_FAIL;
    uint8_t k; if(take(k,20)&&!(k&PICK)){ if(k==CAST_DEVICE) return END_DEVICE; link.command(k,millis()); draw=true; }
    CastInfo i=link.info(millis()); if(i.ready&&!on){ on=draw=true; Preferences p; p.begin("cast",false); if(p.getString("id","")!=d.id) p.putString("id",d.id); p.end(); }
    if(on&&(draw||millis()-shown>=500)){ shown=millis(); share([&](Shared& q){ q.info=i; q.state=CS_ON; }); } }
  return END_FAIL; }

static void run(){
  if(!wifiConnectKnown(9000,nullptr)){ if(!quit) state(CS_NOWIFI); return; } if(quit) return;
  WiFi.setSleep(false); if(mdns_init()!=ESP_OK){ state(CS_NONE); return; }
  uint8_t* buf=(uint8_t*)ps_malloc(CAST_MAX); char last[40]; { Preferences p; p.begin("cast",true); strlcpy(last,p.getString("id","").c_str(),sizeof last); p.end(); }
  for(bool ask=false;buf&&!quit;ask=true){ int i=choose(last,ask); if(i<0) break;
    share([&](Shared& q){ q.state=CS_CONNECT; strcpy(q.dev,found[i].name); }); xQueueReset(keys); if(control(found[i],buf)==END_FAIL){ if(!quit) state(CS_LOST); break; } }
  free(buf); mdns_free(); WiFi.setSleep(true); }
static void task(void*){ run(); running=false; vTaskDelete(nullptr); }

void castStart(){
  castStop(); if(!lock_){ lock_=xSemaphoreCreateMutex(); keys=xQueueCreate(8,1); } xQueueReset(keys); sh=Shared{}; shNew=true; quit=false; wifiStop=false;
  running=true; if(xTaskCreatePinnedToCore(task,"cast",14*1024,nullptr,1,nullptr,0)!=pdPASS){ running=false; sh.state=CS_LOST; } }
bool castTick(Ui& u){
  xSemaphoreTake(lock_,portMAX_DELAY); bool ch=shNew; shNew=false; if(ch){ const CastInfo& i=sh.info; if(sh.state==CS_LIST&&u.castState!=CS_LIST) u.castSel=0;
    u.castState=sh.state; u.castCount=sh.count; memcpy(u.castList,sh.list,sizeof u.castList); strcpy(u.castDev,sh.dev); strcpy(u.castApp,i.appName); strcpy(u.castTitle,i.title);
    u.castCan=i.can; u.castMedia=i.media; u.castPlaying=i.playing; u.castPos=(uint32_t)i.pos; u.castDur=(uint32_t)i.dur; }
  xSemaphoreGive(lock_); return ch; }
bool castKey(uint8_t fn){ return running&&xQueueSend(keys,&fn,0)==pdTRUE; }
void castPick(uint8_t i){ castKey(PICK|i); }
void castStop(){ quit=true; wifiStop=true; while(running) delay(5); wifiStop=false; radioOff(); }
#endif
