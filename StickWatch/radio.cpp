#include "radio.h"
#include "hw.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_sntp.h>
#include <esp_random.h>
#include <esp_mac.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#if SW_GTV
#include <NimBLEHIDDevice.h>
#endif

char gTz[48]="UTC0"; uint8_t gRegion=0;
static void region(){ esp_wifi_set_country_code(gRegion==2?"US":gRegion==1?"NL":"01",true); }   // geldt voor zenden; meeluisteren mag op alle kanalen
Known known[MAX_KNOWN]; uint8_t knownCount=0;
static bool bleOn=false, promisc=false;

void knownLoad(){ Preferences p; p.begin("wifi",true); knownCount=p.getUChar("n",0); if(knownCount>MAX_KNOWN) knownCount=0; if(knownCount) p.getBytes("k",known,sizeof(Known)*knownCount); p.end(); }
static void knownAdd(const char* s,const char* w){            // nieuwste vooraan, zonder dubbelen
  static Known out[MAX_KNOWN]; memset(out,0,sizeof out); strlcpy(out[0].ssid,s,33); strlcpy(out[0].pass,w,65); int n=1;
  for(int i=0;i<knownCount&&n<MAX_KNOWN;i++) if(strcmp(known[i].ssid,s)) out[n++]=known[i];
  memcpy(known,out,sizeof known); knownCount=n; Preferences p; p.begin("wifi",false); p.putUChar("n",n); p.putBytes("k",known,sizeof(Known)*n); p.end();
}
static void modeOnFrame(); static void promiscOff(){ if(promisc){ esp_wifi_set_promiscuous(false); promisc=false; } modeOnFrame(); }
void radioOff(){ promiscOff(); gtvStop(); bleStop(); if(WiFi.getMode()!=WIFI_OFF){ WiFi.scanDelete(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); } }

// ---- Wifi-scan ----------------------------------------------------------
void wifiScanStart(){ bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); WiFi.disconnect(); WiFi.scanDelete(); WiFi.scanNetworks(true,true,false,180); }
static uint8_t authOf(wifi_auth_mode_t a){ switch(a){ case WIFI_AUTH_OPEN: return 0; case WIFI_AUTH_WEP: return 1; case WIFI_AUTH_WPA_PSK: return 2; case WIFI_AUTH_WPA2_PSK: case WIFI_AUTH_WPA_WPA2_PSK: return 3; case WIFI_AUTH_WPA2_WPA3_PSK: return 4; case WIFI_AUTH_WPA3_PSK: return 5; case WIFI_AUTH_WPA2_ENTERPRISE: return 6; default: return 7; } }
bool wifiScanPoll(Ui& u){
  int n=WiFi.scanComplete(); if(n==WIFI_SCAN_RUNNING) return false; if(n<0) n=0; int load[13]={0}; u.netCount=0; u.myChan=-1; int best=-127;
  for(int i=0;i<n;i++){ int ch=WiFi.channel(i),r=WiFi.RSSI(i); int w=r>-95?r+95:0; for(int k=-3;k<=3;k++){ int c=ch-1+k; if(c>=0&&c<13) load[c]+=w*(4-abs(k))/4; }
    for(int k=0;k<knownCount;k++) if(WiFi.SSID(i)==known[k].ssid&&r>best){ best=r; u.myChan=ch; }
    if(u.netCount<24){ Net& t=u.nets[u.netCount++]; strlcpy(t.ssid,WiFi.SSID(i).c_str(),33); memcpy(t.bssid,WiFi.BSSID(i),6); t.rssi=r; t.ch=ch; t.auth=authOf(WiFi.encryptionType(i)); } }
  int mx=100; for(int c=0;c<13;c++) if(load[c]>mx) mx=load[c]; for(int c=0;c<13;c++) u.chanLoad[c]=load[c]*100/mx; WiFi.scanDelete(); if(u.sel>=u.netCount) u.sel=0; return true;
}

// ---- Meeluisteren (alleen beheerframes) ----------------------------------
static volatile uint32_t gCount,gTotal; static uint8_t gTarget[6]; static volatile bool gHit;
struct Bs { uint8_t b[6]; char s[33]; }; static Bs bss[24]; static volatile uint8_t bssN;
static uint8_t pmfB[6]; static volatile int8_t pmfR;
static void IRAM_ATTR onFrame(void* buf,wifi_promiscuous_pkt_type_t type){
  if(type!=WIFI_PKT_MGMT) return; auto* p=(wifi_promiscuous_pkt_t*)buf; const uint8_t* d=p->payload; int len=p->rx_ctrl.sig_len-4; if(len<26) return; uint8_t st=d[0]&0xFC;
  if(st==0xC0||st==0xA0){ gCount=gCount+1; gTotal=gTotal+1; memcpy(gTarget,d+16,6); gHit=true; return; }
  if(st!=0x80&&st!=0x50) return; const uint8_t* e=d+36; const uint8_t* end=d+len;
  bool want=!memcmp(d+16,pmfB,6); int k=0; while(k<bssN&&memcmp(bss[k].b,d+16,6)) k++; bool add=k==bssN&&bssN<24; if(want&&pmfR==-1) pmfR=-2;
  while(e+2<=end&&e+2+e[1]<=end){ const uint8_t* v=e+2; uint8_t l=e[1];
    if(e[0]==0&&add&&l<=32){ memcpy(bss[k].b,d+16,6); memcpy(bss[k].s,v,l); bss[k].s[l]=0; bssN=k+1; add=false; }
    if(e[0]==48&&want&&l>=8){ int o=6; int pc=v[o]|v[o+1]<<8; o+=2+4*pc; if(o+2<=l){ int ac=v[o]|v[o+1]<<8; o+=2+4*ac; if(o+2<=l) pmfR=v[o]&0x40?2:v[o]&0x80?1:0; else pmfR=0; } }
    e+=2+l; }
}
static uint32_t pFilter=WIFI_PROMIS_FILTER_MASK_MGMT; static wifi_promiscuous_cb_t pCb=onFrame;
static void listen(uint8_t ch){ if(!promisc){ bleStop(); WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect(); esp_wifi_set_country_code("NL",true); esp_wifi_set_ps(WIFI_PS_NONE); wifi_promiscuous_filter_t f={.filter_mask=pFilter}; esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(pCb); esp_wifi_set_promiscuous(true); promisc=true; } esp_wifi_set_channel(ch,WIFI_SECOND_CHAN_NONE); }
int8_t pmfMeasure(const Net& n){ memcpy(pmfB,n.bssid,6); pmfR=-1; listen(n.ch); uint32_t t=millis(); while(pmfR<0&&millis()-t<600) delay(10); int8_t r=pmfR; memset(pmfB,0,6); promiscOff(); return r<0?-1:r; }
static uint32_t gHop,gSec,gStart,gLock; static uint8_t gCh; static bool gAlertOld;
void guardStart(){ gCount=gTotal=0; gHit=false; bssN=0; gCh=1; gStart=gSec=gHop=millis(); gLock=0; listen(1); }
bool guardTick(Ui& u){
  uint32_t t=millis(); if(gHit){ gHit=false; gLock=t; for(int k=0;k<bssN;k++) if(!memcmp(bss[k].b,gTarget,6)){ strlcpy(u.guardTarget,bss[k].s,33); break; } }
  if(t-gHop>300&&(!gLock||t-gLock>4000)){ gHop=t; gCh=gCh%13+1; listen(gCh); }
  if(t-gSec<1000) return false; gSec+=1000; uint32_t c=gCount; gCount=0; memmove(u.guardHist,u.guardHist+1,12*sizeof(uint16_t)); u.guardHist[12]=c; u.guardRate=c; u.guardTotal=gTotal; u.guardCh=gCh; u.guardSecs=(t-gStart)/1000;
  uint32_t last10=0; for(int i=3;i<13;i++) last10+=u.guardHist[i]; u.guardAlert=last10>=15; return true;   // losse deauths horen bij normaal verkeer
}

static void modeOnFrame(){ pCb=onFrame; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT; }

// ---- Kanaalmeter ----------------------------------------------------------
struct Ap { uint8_t b[6]; uint8_t ch; }; static Ap aps[60]; static volatile uint8_t apN; static volatile uint32_t airUs; static volatile int8_t mine;
static void IRAM_ATTR onAir(void* buf,wifi_promiscuous_pkt_type_t type){
  static const uint16_t leg[16]={10,20,55,110,10,20,55,110,480,240,120,60,540,360,180,90}, mcs[8]={65,130,195,260,390,520,585,650};   // 0,1 Mbit/s
  auto* p=(wifi_promiscuous_pkt_t*)buf; auto& x=p->rx_ctrl; uint32_t rate=x.sig_mode?mcs[x.mcs&7]*(x.cwb?2:1):leg[x.rate&15]; airUs=airUs+(x.sig_mode?40:rate<=110?192:24)+x.sig_len*80/rate;
  if(type!=WIFI_PKT_MGMT) return; const uint8_t* d=p->payload; int len=x.sig_len-4; uint8_t st=d[0]&0xFC; if((st!=0x80&&st!=0x50)||len<38) return;
  const uint8_t *e=d+36,*end=d+len; uint8_t ch=x.channel; const uint8_t* ss=nullptr; uint8_t sl=0; while(e+2<=end&&e+2+e[1]<=end){ if(e[0]==0&&e[1]<=32){ ss=e+2; sl=e[1]; } if(e[0]==3&&e[1]==1) ch=e[2]; e+=2+e[1]; }
  if(ch<1||ch>13) return; int k=0; while(k<apN&&memcmp(aps[k].b,d+16,6)) k++; if(k<60){ if(k==apN){ memcpy(aps[k].b,d+16,6); apN=k+1; } aps[k].ch=ch; }
  if(ss&&sl) for(int i=0;i<knownCount;i++) if(strlen(known[i].ssid)==sl&&!memcmp(known[i].ssid,ss,sl)) mine=ch;
}
static float busy_[13]; static uint8_t cCh, cSweep; static uint32_t cT;
void chanStart(){ promiscOff(); pCb=onAir; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT|WIFI_PROMIS_FILTER_MASK_DATA|WIFI_PROMIS_FILTER_MASK_CTRL; apN=0; mine=-1; memset(busy_,0,sizeof busy_); cCh=0; cSweep=0; listen(1); airUs=0; cT=micros(); }
bool chanTick(Ui& u){                                  // 150 ms per kanaal, hele ronde in 2 seconden
  uint32_t el=micros()-cT; if(el<150000) return false; float b=100.f*airUs/el; if(b>100) b=100; busy_[cCh]=cSweep?busy_[cCh]*.6f+b*.4f:b;
  u.chanLoad[cCh]=busy_[cCh]+.5f; memset(u.chanAps,0,13); for(int i=0;i<apN;i++) if(u.chanAps[aps[i].ch-1]<99) u.chanAps[aps[i].ch-1]++; u.myChan=mine; u.chanNow=cCh;
  float bs=1e9f; for(int k:{0,5,10}){ float t=0; for(int i=k-2;i<=k+2;i++) if(i>=0&&i<13) t+=(busy_[i]+u.chanAps[i]*1.5f)*(3-abs(i-k))/3.f; if(t<bs-.5f){ bs=t; u.chanBest=k; } }
  if(++cCh>12){ cCh=0; if(cSweep<200) cSweep++; } listen(cCh+1); airUs=0; cT=micros(); return cSweep>0; }

// ---- Google TV (bluetooth HID) ---------------------------------------------
#if SW_GTV
static bool gtvOn=false; static volatile bool gUp=false,gPair=false,gNew=false; static NimBLEHIDDevice* hid; static NimBLECharacteristic* hin; static uint16_t gConn=0xFFFF;
static uint8_t HMAP[]={0x05,0x0C,0x09,0x01,0xA1,0x01,0x85,0x01,0x15,0x00,0x26,0xFF,0x03,0x19,0x00,0x2A,0xFF,0x03,0x75,0x10,0x95,0x01,0x81,0x00,0xC0};
class GtvCb: public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s,NimBLEConnInfo& i) override { gConn=i.getConnHandle(); if(!gPair&&!NimBLEDevice::isBonded(i.getIdAddress())){ s->disconnect(gConn); return; } NimBLEDevice::startSecurity(gConn); }   // alleen een gekoppelde tv mag verbinden
  void onDisconnect(NimBLEServer*,NimBLEConnInfo&,int) override { gUp=false; gNew=true; }
  void onAuthenticationComplete(NimBLEConnInfo& i) override { if(i.isEncrypted()){ gUp=true; gPair=false; } gNew=true; } };
static GtvCb gtvCb;
void gtvStart(Ui& u){
  radioOff(); NimBLEDevice::init(SW_NAME); gtvOn=true; gUp=false; gNew=true; NimBLEDevice::setPower(3); NimBLEDevice::setSecurityAuth(true,false,true); NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT); gPair=NimBLEDevice::getNumBonds()==0;
  auto* s=NimBLEDevice::createServer(); s->setCallbacks(&gtvCb,false); s->advertiseOnDisconnect(true); hid=new NimBLEHIDDevice(s); hid->setManufacturer(SW_NAME); hid->setPnp(0x02,0x303A,0x8253,0x0100); hid->setHidInfo(0x00,0x03); hid->setReportMap(HMAP,sizeof HMAP); hin=hid->getInputReport(1); hid->setBatteryLevel(u.bat); s->start();
  auto* a=NimBLEDevice::getAdvertising(); a->setAppearance(0x03C1); a->addServiceUUID(hid->getHidService()->getUUID()); a->enableScanResponse(true); a->setName(SW_NAME); a->start();
}
bool gtvTick(Ui& u){ uint8_t st=gUp?2:gPair?0:1; bool ch=gNew||st!=u.gtvState; gNew=false; u.gtvState=st; return ch; }
bool gtvKey(uint8_t f){ static const uint16_t us[12]={0x30,0xE9,0xEA,0xE2,0x223,0x224,0x41,0xCD,0x44,0x42,0x43,0x45}; if(!gUp||f>11) return false; uint8_t r[2]={(uint8_t)us[f],(uint8_t)(us[f]>>8)}; bool ok=hin->notify(r,2); delay(f==0?120:35); r[0]=r[1]=0; return hin->notify(r,2)&&ok; }
void gtvForget(){ if(!gtvOn) return; NimBLEDevice::deleteAllBonds(); gPair=true; gUp=false; gNew=true; auto* s=NimBLEDevice::getServer(); if(s->getConnectedCount()) s->disconnect(gConn); else NimBLEDevice::getAdvertising()->start(); }
void gtvStop(){ if(!gtvOn) return; gtvOn=false; auto* s=NimBLEDevice::getServer(); s->advertiseOnDisconnect(false); NimBLEDevice::getAdvertising()->stop(); if(s->getConnectedCount()){ s->disconnect(gConn); delay(80); } NimBLEDevice::deinit(true); delete hid; hid=nullptr; hin=nullptr; gUp=false; }
#endif

// ---- Bluetooth LE --------------------------------------------------------
const char* tagName(uint8_t t){ switch(t){ case TAG_FINDMY: return TR("Find My-tag","Find My tag"); case TAG_SMART: return "SmartTag"; case TAG_TILE: return "Tile"; case TAG_GOOGLE: return TR("Google-tag","Google tag"); case TAG_OTHER: return TR("Volgtag","Tracker tag"); default: return ""; } }
Seen seen[12]; volatile uint8_t seenCount; static Dev list_[24]; static uint8_t listA[24][6]; static volatile uint8_t listN; static uint8_t folA[6]; static volatile int folR=-127; static volatile uint32_t folT; static bool fol;
static uint8_t tagOf(const NimBLEAdvertisedDevice* d,char* kind){
  if(d->haveManufacturerData()){ std::string m=d->getManufacturerData(); if(m.size()>=3){ uint16_t id=(uint8_t)m[0]|(uint8_t)m[1]<<8; uint8_t t=m[2];
    if(id==0x004C){ if(t==0x12&&m.size()>=4&&(uint8_t)m[3]==0x19){ strcpy(kind,TR("Find My-tag, los","Find My tag, separated")); return TAG_FINDMY; } strcpy(kind,t==0x12?TR("Find My, bij eigenaar","Find My, with owner"):t==0x07?"AirPods":t==0x02?"iBeacon":t==0x09?"AirPlay":TR("Apple-apparaat","Apple device")); return 0; }
    if(id==0x0006) strcpy(kind,TR("Windows-apparaat","Windows device")); else if(id==0x0075) strcpy(kind,TR("Samsung-apparaat","Samsung device")); else if(id==0x00E0) strcpy(kind,TR("Google-apparaat","Google device")); } }
  auto has=[&](uint16_t u){ NimBLEUUID x(u); if(d->isAdvertisingService(x)) return true; for(int i=0;i<d->getServiceDataCount();i++) if(d->getServiceDataUUID(i)==x) return true; return false; };
  if(has(0xFD5A)){ strcpy(kind,"Samsung SmartTag"); return TAG_SMART; } if(has(0xFEED)||has(0xFD84)){ strcpy(kind,TR("Tile-tag","Tile tag")); return TAG_TILE; } if(has(0xFCB2)){ strcpy(kind,TR("Volgtag, los","Tracker tag, separated")); return TAG_OTHER; }
  if(has(0xFEAA)){ std::string s=d->getServiceData(NimBLEUUID((uint16_t)0xFEAA)); if(s.size()&&(((uint8_t)s[0]&0xFE)==0x40)){ strcpy(kind,TR("Google-volgtag","Google tracker tag")); return TAG_GOOGLE; } }
  if(has(0x180D)) strcpy(kind,TR("hartslagmeter","heart rate sensor")); else if(has(0xFE2C)) strcpy(kind,TR("Android-accessoire","Android accessory")); return 0;
}
class ScanCb: public NimBLEScanCallbacks { void onResult(const NimBLEAdvertisedDevice* d) override {
  uint8_t a[6]; memcpy(a,d->getAddress().getVal(),6); int r=d->getRSSI(); if(r>-1) r=-1; if(fol){ if(!memcmp(a,folA,6)){ folR=r; folT=millis(); } return; }
  int i=0; while(i<listN&&memcmp(listA[i],a,6)) i++; bool nw=i==listN; if(nw&&listN>=24) return; Dev& v=list_[i]; char k[26]=""; uint8_t tag=tagOf(d,k);
  if(nw){ memset(&v,0,sizeof v); memcpy(listA[i],a,6); } v.rssi=r; if(d->haveName()) strlcpy(v.name,d->getName().c_str(),24); if(!v.name[0]) sprintf(v.name,"%02X:%02X:%02X:%02X:%02X:%02X",a[5],a[4],a[3],a[2],a[1],a[0]);
  if(k[0]) strlcpy(v.kind,k,26); else if(!v.kind[0]) strcpy(v.kind,d->getAddress().getType()==0||(a[5]&0xC0)==0xC0?TR("vast adres","fixed address"):TR("wisselend adres","rotating address")); v.warn=v.warn||tag; if(nw) listN=listN+1;
  if(tag){ int s=0; while(s<seenCount&&memcmp(seen[s].addr,a,6)) s++; if(s<12){ memcpy(seen[s].addr,a,6); seen[s].tag=tag; seen[s].rssi=r; if(s==seenCount) seenCount=seenCount+1; } }
} };
static ScanCb scanCb;
static void bleBegin(){ if(bleOn) return; promiscOff(); if(WiFi.getMode()!=WIFI_OFF) WiFi.mode(WIFI_OFF); NimBLEDevice::init(""); bleOn=true; }
void bleStart(uint32_t ms,bool active){ bleBegin(); auto* s=NimBLEDevice::getScan(); if(s->isScanning()) s->stop(); fol=false; listN=0; seenCount=0; s->setScanCallbacks(&scanCb,true); s->setDuplicateFilter(0); s->setMaxResults(0); s->setActiveScan(active); s->setInterval(100); s->setWindow(95); s->start(ms,false,true); }
bool bleBusy(){ return bleOn&&NimBLEDevice::getScan()->isScanning(); }
void bleFill(Ui& u){ uint8_t n=listN; uint8_t ix[24]; for(int i=0;i<n;i++) ix[i]=i; for(int i=1;i<n;i++) for(int j=i;j>0&&(list_[ix[j]].warn>list_[ix[j-1]].warn||(list_[ix[j]].warn==list_[ix[j-1]].warn&&list_[ix[j]].rssi>list_[ix[j-1]].rssi));j--) std::swap(ix[j],ix[j-1]); for(int i=0;i<n;i++) u.devs[i]=list_[ix[i]]; u.devCount=n; if(u.sel>=n) u.sel=0; }
void bleFollow(const uint8_t* a){ bleStart(0,false); memcpy(folA,a,6); folT=0; fol=true; }
int bleFollowRssi(uint32_t age){ return folT&&millis()-folT<age?folR:-127; }
void bleStop(){ if(!bleOn) return; NimBLEDevice::getScan()->stop(); NimBLEDevice::deinit(true); bleOn=false; fol=false; }

// ---- Tijd ----------------------------------------------------------------
std::atomic<bool> wifiStop{false};
static bool waitConn(uint32_t ms){ uint32_t t=millis(); while(millis()-t<ms&&!wifiStop){ if(WiFi.status()==WL_CONNECTED) return true; delay(50); } return false; }
bool wifiConnectKnown(uint32_t ms,char* name){
  if(!knownCount) return false; bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); int n=WiFi.scanNetworks(false,true,false,150); int best=-1,br=-127; for(int i=0;i<n;i++) for(int k=0;k<knownCount;k++) if(WiFi.SSID(i)==known[k].ssid&&WiFi.RSSI(i)>br){ br=WiFi.RSSI(i); best=k; } WiFi.scanDelete();
  if(wifiStop) return false; if(best<0) best=0; WiFi.begin(known[best].ssid,known[best].pass[0]?known[best].pass:nullptr); if(name) strlcpy(name,known[best].ssid,33); return waitConn(ms);
}
bool timeSync(uint32_t ms){ if(esp_sntp_enabled()) esp_sntp_stop(); sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); configTzTime(gTz,"pool.ntp.org","time.cloudflare.com"); uint32_t t=millis(); while(millis()-t<ms){ if(sntp_get_sync_status()==SNTP_SYNC_STATUS_COMPLETED){ esp_sntp_stop(); return true; } delay(50); } esp_sntp_stop(); return false; }

// ---- Koppelen ------------------------------------------------------------
static WebServer* web; static DNSServer* dns; static String netJson; static uint32_t pairT0,connT0; static int pairSt; static char wantS[33],wantP[65]; static bool cfgNew; static PairCfg pc;
static const char CSS[] PROGMEM=R"HTML(*{box-sizing:border-box}body{margin:0;background:#C9D3D6;color:#14161A;font:17px/1.4 system-ui,sans-serif}main{max-width:480px;margin:auto;padding:24px 16px 48px}h1{font-size:32px;line-height:1.05;margin:0 0 6px}h2{font-size:21px;margin:32px 0 8px}p{margin:0 0 14px}small{color:#46525A}
#l{display:grid;gap:2px;border-radius:14px;overflow:hidden}#l button{display:flex;justify-content:space-between;gap:12px;width:100%;padding:15px 16px;border:0;background:#fff;color:inherit;font:inherit;font-weight:600;text-align:left}#l button[aria-pressed=true]{background:#7CC4F2}#l span{font-weight:400;color:#46525A;white-space:nowrap}
label{display:block;margin:14px 0 4px;font-weight:600}input,select{width:100%;padding:13px;border:1px solid #7C8A92;border-radius:10px;font-size:17px;background:#fff;color:#14161A}.go{width:100%;margin-top:18px;padding:16px;border:0;border-radius:12px;background:#14161A;color:#fff;font:700 18px system-ui}.m{margin-top:16px;font-weight:600}.c{display:flex;align-items:center;gap:10px}.c input{width:24px;height:24px}
nav{display:flex;gap:8px;margin-bottom:24px}nav a{flex:1;padding:11px;border-radius:10px;background:#E4EAEC;color:#14161A;text-align:center;text-decoration:none;font-weight:600}nav a[aria-current]{background:#14161A;color:#fff})HTML";      // gedeeld door beide pagina's
static const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>StickWatch Ptyskju version</title><link rel="stylesheet" href="/style.css"></head><body><main><nav><a href="/" aria-current="page" data-t="7">Wi-Fi</a><a href="/settings" data-t="8">Settings</a></nav>
<h1 data-t="0">Choose your Wi-Fi network</h1><p data-t="1">The watch only sees 2.4 GHz networks.</p><div id="l"></div>
<form id="f"><label for="s" data-t="2">Network name</label><input id="s" maxlength="32" autocomplete="off" autocapitalize="none" required><label for="p" data-t="3">Password</label><input id="p" type="password" maxlength="64" autocomplete="off"><label class="c"><input type="checkbox" id="v"><span data-t="4">Show password</span></label><button class="go" data-t="5">Connect</button><div id="m" class="m" role="status"></div></form>
<p style="margin-top:28px"><small><span data-t="6">Time zone from your phone:</span> <span id="zn"></span> · StickWatch Ptyskju version <span id="ve"></span></small></p>
<script>const $=i=>document.getElementById(i),post=(u,o)=>fetch(u,{method:'POST',body:new URLSearchParams(o)});
const NL=['Kies je wifi-netwerk','Het horloge ziet alleen 2,4 GHz-netwerken.','Netwerknaam','Wachtwoord','Wachtwoord tonen','Koppelen','Tijdzone van je telefoon:','Wifi','Instellingen'],
S=[['open','strong','good','weak','Connecting… look at your watch.','Done. You can close this page.','That did not work. Check the password.'],['open','sterk','goed','zwak','Verbinden… kijk op je horloge.','Gelukt. Je kunt deze pagina sluiten.','Niet gelukt. Controleer het wachtwoord.']],T=[...document.querySelectorAll('[data-t]')],EN=T.map(e=>e.textContent);
let L=0,D={nets:[]},zone='';try{zone=Intl.DateTimeFormat().resolvedOptions().timeZone||''}catch(e){}
/*TZ*/function posix(){const off=t=>-new Date(t).getTimezoneOffset(),p=n=>String(n).padStart(2,'0'),nm=o=>'<'+(o<0?'-':'+')+p(Math.floor(Math.abs(o)/60))+(o%60?p(Math.abs(o)%60):'')+'>',of=o=>(o>0?'-':'')+Math.floor(Math.abs(o)/60)+(o%60?':'+p(Math.abs(o)%60):''),Y=new Date().getFullYear(),H=36e5;
const year=y=>{const r=[];for(let t=Date.UTC(y,0,1),e=Date.UTC(y+1,0,1);t<e;t+=24*H){let a=t,b=t+24*H;if(off(a)==off(b))continue;while(b-a>6e4){const m=(a+b)/2;off(m)==off(a)?a=m:b=m}b=Math.round(b/9e5)*9e5;const w=new Date(b+off(a)*6e4);r.push({f:off(a),t:off(b),m:w.getUTCMonth()+1,d:w.getUTCDate(),n:w.getUTCDay(),h:w.getUTCHours(),i:w.getUTCMinutes(),e:new Date(Date.UTC(w.getUTCFullYear(),w.getUTCMonth()+1,0)).getUTCDate()})}return r};
const now=year(Y);if(now.length!=2)return nm(off(Date.now()))+of(off(Date.now()));const all=[];for(let y=Y;y<Y+7;y++){const q=year(y);if(q.length==2)all.push(q)}
const rule=k=>{const x=now[k],last=all.every(q=>q[k].d+7>q[k].e);return'M'+x.m+'.'+(last?5:Math.ceil(x.d/7))+'.'+x.n+'/'+x.h+(x.i?':'+p(x.i):'')},s=now[0].t>now[0].f?0:1;return nm(now[s].f)+of(now[s].f)+nm(now[s].t)+of(now[s].t)+','+rule(s)+','+rule(1-s)}/*END*/
function text(){T.forEach((e,i)=>e.textContent=L?NL[e.dataset.t]:EN[i]);document.documentElement.lang=L?'nl':'en';$('l').textContent='';D.nets.forEach(n=>{const b=document.createElement('button');b.type='button';b.textContent=n.s;const t=document.createElement('span');t.textContent=(n.o?S[L][0]+' · ':'')+S[L][n.r>-55?1:n.r>-70?2:3];b.append(t);b.setAttribute('aria-pressed',$('s').value===n.s);b.onclick=()=>{$('s').value=n.s;document.querySelectorAll('#l button').forEach(x=>x.setAttribute('aria-pressed',x===b));$('p').focus()};$('l').append(b)})}
/*FIRST*/function guess(){let h=0;try{h=new Intl.DateTimeFormat(navigator.language,{hour:'numeric'}).resolvedOptions().hour12?1:0}catch(e){}const y=new Date().getFullYear(),a=-new Date(y,0,1).getTimezoneOffset(),b=-new Date(y,6,1).getTimezoneOffset(),ams=/Amsterdam/.test(zone);return{la:L,h,lat:ams?52.1:a>b?-33:45,lon:ams?5.3:Math.max(-180,Math.min(a,b)/4)}}
function common(){return{...first,z:posix(),rg:/^(America|US|Canada)\/|Honolulu/.test(zone)?2:1}}
let first={};L=/^nl/i.test(navigator.language)?1:0;$('zn').textContent=zone||posix();text();
fetch('/info').then(r=>r.json()).then(d=>{D=d;if(d.set)L=d.la;else first=guess();$('ve').textContent=d.v;text()});
$('v').onchange=()=>$('p').type=$('v').checked?'text':'password';
$('f').onsubmit=async e=>{e.preventDefault();$('m').textContent=S[L][4];await post('/wifi',{s:$('s').value,p:$('p').value,...common()}).catch(()=>{});let i=0;const h=setInterval(async()=>{if(++i>25)return clearInterval(h);try{const r=await(await fetch('/status')).text();if(r=='3'){$('m').textContent=S[L][5];clearInterval(h)}if(r=='4'){$('m').textContent=S[L][6];clearInterval(h)}}catch(x){}},1000)};
</script></main></body></html>)HTML";
// Alle instellingen. De pagina tekent wat /set.json opsomt, dus een nieuwe instelling hoeft alleen in FLD te staan.
static const char SETPAGE[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>StickWatch Ptyskju version</title><link rel="stylesheet" href="/style.css"><style>
h1{margin-bottom:0}h2{margin:28px 0 8px}.g{border-radius:14px;overflow:hidden;display:grid;gap:2px}.r{display:flex;align-items:center;justify-content:space-between;gap:14px;margin:0;padding:11px 16px;min-height:58px;background:#fff;font-weight:600}.r small{display:block;font-weight:400}.r select,.r input{width:auto;max-width:52%;flex:none;padding:9px}.r input[type=checkbox]{appearance:none;-webkit-appearance:none;position:relative;width:52px;height:31px;margin:0;padding:0;border:0;border-radius:16px;background:#7C8A92}.r input[type=checkbox]:checked{background:#14161A}.r input[type=checkbox]:before{content:"";position:absolute;left:3px;top:3px;width:25px;height:25px;border-radius:50%;background:#fff}.r input[type=checkbox]:checked:before{left:24px}
.p{display:flex;align-items:center;gap:7px}.r .p input{width:62px;max-width:none;text-align:center}
.k{justify-content:flex-start}.r.k input{appearance:auto;width:22px;height:22px;flex:none;margin:0;padding:0;accent-color:#14161A}.k small b{color:#14161A}
.v{position:relative;margin:2px 0 0;padding:14px 14px 16px;background:#fff;display:grid;grid-template-columns:42% 1fr;gap:12px 16px;font-size:14px;line-height:1.3}.v img{width:100%;height:auto;aspect-ratio:150/250;grid-area:1/1/3/2}.v svg{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}.v div{grid-area:2/2}.v div:nth-of-type(2){grid-area:1/2}.v div:nth-of-type(3){grid-area:3/1/4/3}.v h3{margin:0 0 2px;font-size:16px}.v p{margin:0 0 3px}
.d{display:flex;gap:5px;padding:11px 16px;background:#fff}.d button{flex:1;padding:10px 0;border:0;border-radius:8px;background:#E4EAEC;color:#14161A;font:600 14px system-ui}.d button[aria-pressed=true]{background:#14161A;color:#fff}#m{position:fixed;left:0;right:0;bottom:0;margin:0;padding:12px 16px;background:#14161A;color:#fff;text-align:center;font-weight:600}#m:empty{display:none}#m.e{background:#A32A12}:focus-visible{outline:3px solid #1F6FB5;outline-offset:2px}</style></head><body><main><nav><a href="/" id="w">Wi-Fi</a><a href="/settings" id="s" aria-current="page">Settings</a></nav><h1 id="h">Settings</h1><div id="b"></div><p style="margin-top:28px"><small id="ve"></small></p></main><div id="m" role="status"></div>
<script>const $=i=>document.getElementById(i),el=(t,p,x)=>{const e=document.createElement(t);if(x!=null)e.textContent=x;if(p)p.append(e);return e};
const TX=[{s:'Settings',w:'Wi-Fi',g:['Clock face','Screen and wrist','Sound and alarm','System','Pomodoro','Buttons'],pw:'Option',wk:'work',br:'break',pbad:'Enter whole minutes from 1 to 99.',ph:['Hold KEY1','Press KEY2'].map(k=>'Work and break, in minutes. '+k+' on the watch to switch between the three.'),t:'Alarm time',d:'Alarm days',go:'Step goal',dn:['Su','Mo','Tu','We','Th','Fr','Sa'],m:'Menu',mh:'Turn off what you never use. It disappears from the menu on the watch.',ok:'Saved',no:'Not saved. Is the page still turned on on the watch?',ld:'Cannot reach the watch. Turn the page on again on the watch.',bad:'Enter a step goal from 1000 to 50000.',lo:'Location',lh:'Latitude, longitude, for sunrise and sunset. Stays on the watch.',lbad:'Enter the location like this: 52.1, 5.3',
h:{motion:'Costs extra battery',nred:'From 11 pm to 7 am',night:'No raise to wake or tracker scans from 11 pm to 7 am',trackers:'Looks for tags every 15 minutes',sync:'Sets the time over Wi-Fi once a day',rightArm:'Turns raise to wake too'},
kb:['KEY1, front','KEY2, right side','Power, left side'],kn:['KEY1','KEY2','Power'],kv:['Press','Hold','Press twice'],
ks:[['open, start or stop; hold for extras','next or back; hold for the clock','restarts; press twice for off'],['select, switch, start or stop','next option; hold for the clock','back; hold for off','back; press twice for off']],
kd:[[['menu, open, start or stop','extras, such as lap or play memo; next theme on the clock'],['next face, menu item or setting; back in most functions','back to the clock; next digit style on the clock'],['restarts the watch','2 seconds for download mode','turns the watch off']],
[['menu on the clock, then select, switch, start or stop','nothing'],['next watch face, menu item, setting or option','back to the clock'],['back one screen','1 second, then release: off'],['back one screen','','turns the watch off']]]},
{s:'Instellingen',w:'Wifi',g:['Wijzerplaat','Scherm en pols','Geluid en wekker','Systeem','Pomodoro','Knoppen'],pw:'Keuze',wk:'werk',br:'pauze',pbad:'Vul hele minuten in van 1 tot 99.',ph:['Houd KEY1 op het horloge ingedrukt','Druk op KEY2 op het horloge'].map(k=>'Werk en pauze, in minuten. '+k+' om te wisselen.'),t:'Wektijd',d:'Wekdagen',go:'Stappendoel',dn:['zo','ma','di','wo','do','vr','za'],m:'Menu',mh:'Zet uit wat je nooit gebruikt. Het verdwijnt uit het menu op het horloge.',ok:'Opgeslagen',no:'Niet opgeslagen. Staat de pagina nog aan op het horloge?',ld:'Het horloge is niet bereikbaar. Zet de pagina op het horloge opnieuw aan.',bad:'Vul een stappendoel in van 1000 tot 50000.',lo:'Plaats',lh:'Breedtegraad, lengtegraad, voor zonsopkomst en -ondergang. Blijft op het horloge.',lbad:'Vul de plaats zo in: 52.1, 5.3',
h:{motion:'Kost extra accu',nred:'Van 23 tot 7 uur',night:'Van 23 tot 7 uur geen pols optillen en geen trackerscans',trackers:'Zoekt elke 15 minuten naar tags',sync:'Zet de tijd elke dag gelijk via wifi',rightArm:'Pols optillen draait mee'},
kb:['KEY1, voorkant','KEY2, rechterkant','Aan/uit, linkerkant'],kn:['KEY1','KEY2','Aan/uit'],kv:['Druk','Lang','Dubbel'],
ks:[['openen, start of stop; lang voor extra','volgende of terug; lang voor de klok','herstart; dubbel voor uit'],['kiezen, schakelen, start of stop','volgende optie; lang voor de klok','terug; lang voor uit','terug; dubbel voor uit']],
kd:[[['menu, openen, start of stop','extra, zoals ronde of memo afspelen; op de klok volgend thema'],['volgende wijzerplaat, menukeuze of instelling; in de meeste functies terug','naar de klok; op de klok volgende cijferstijl'],['herstart het horloge','2 seconden voor de downloadstand','zet het horloge uit']],
[['menu op de klok, daarna kiezen, schakelen, start of stop','niets'],['volgende wijzerplaat, menukeuze, instelling of optie','naar de klok'],['een scherm terug','1 seconde, dan loslaten: uit'],['een scherm terug','','zet het horloge uit']]]}];
let D,X=TX[/^nl/i.test(navigator.language)?1:0],q=Promise.resolve(),tm;
function say(t,bad){clearTimeout(tm);$('m').textContent=t;$('m').className=bad?'e':'';if(!bad)tm=setTimeout(()=>$('m').textContent='',1500)}
function save(o){q=q.then(async()=>{let ok=false;try{ok=(await fetch('/set',{method:'POST',body:new URLSearchParams(o)})).ok}catch(e){}if(ok&&!('lang'in o))return say(X.ok);try{await load()}catch(e){}ok?say(X.ok):say(X.no,1)})}
function row(p,name,hint,e){const l=el('label',p),t=el('span',l,name);l.className='r';if(hint)el('small',t,hint);l.append(e);return e}
function sw(p,name,hint,on,cb){const e=document.createElement('input');e.type='checkbox';e.checked=on;e.onchange=()=>cb(e.checked);return row(p,name,hint,e)}
function inp(p,name,a,cb){const e=Object.assign(document.createElement('input'),a);e.onchange=()=>cb(e);return row(p,name,'',e)}
function group(t){el('h2',$('b'),t);const g=el('div',$('b'));g.className='g';return g}
const ART='<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 150 250"><g fill="#23262A"><rect x="13" y="178" width="12" height="32" rx="3"/><rect x="129" y="106" width="12" height="38" rx="3"/></g><rect x="20" y="3" width="114" height="244" rx="15" fill="#3B3F44"/><rect x="24" y="7" width="106" height="236" rx="12" fill="#484D53"/><rect x="37" y="20" width="80" height="139" rx="4" fill="#23262A"/><rect x="39" y="22" width="76" height="135" rx="2" fill="#0B0D10"/><g transform="translate(77 89.5)rotate(90)"><text y="8" text-anchor="middle" font-family="sans-serif" font-weight="700" font-size="42" fill="#F4F1EA">16:51</text><path d="M-54 22H54" stroke="#4A525A" stroke-width="5"/><path d="M-54 22H20" stroke="#F2C230" stroke-width="5"/></g><rect x="48" y="181" width="58" height="13" rx="6.5" fill="#1D8FE0"/><rect x="60" y="244" width="34" height="3" rx="1.5" fill="#14161A"/></svg>';   // eigen tekening van de StickS3, rechtop
const P=[[92,187.5],[138,125],[16,194]];   // de knoppen in die tekening
function key(j,i){return j==1&&i==2&&D.pt?3:i}   // oude voedingschip: vasthouden is niet te zien, dubbel drukken wel
function lines(){const v=document.querySelector('.v');if(!v)return;const s=v.querySelector('svg'),b=v.getBoundingClientRect(),m=v.querySelector('img').getBoundingClientRect(),N='http://www.w3.org/2000/svg';s.textContent='';
v.querySelectorAll('h3').forEach((h,i)=>{const r=h.getBoundingClientRect(),x=m.left-b.left+P[i][0]*m.width/150,y=m.top-b.top+P[i][1]*m.height/250,X=i<2?r.left-b.left-4:r.left-b.left+3,Y=i<2?r.top-b.top+10:r.top-b.top-3,e=(t,a)=>{const n=document.createElementNS(N,t);for(const k in a)n.setAttribute(k,a[k]);s.append(n)};
const d=i<2?`M${x} ${y}L${X-10} ${Y}H${X}`:`M${x} ${y}H${X}V${Y}`;e('path',{d,fill:'none',stroke:'#fff','stroke-width':5});e('path',{d,fill:'none',stroke:'#D2401C','stroke-width':2});e('circle',{cx:x,cy:y,r:5,fill:'#D2401C',stroke:'#fff','stroke-width':2})})}
function view(j){const v=document.querySelector('.v');v.querySelectorAll('div').forEach((d,i)=>{d.textContent='';el('h3',d,X.kb[i]);const t=X.kd[j][key(j,i)];[0,2,1].forEach(n=>{if(t[n]){const p=el('p',d);el('b',p,X.kv[n]+': ');p.append(t[n])}})});lines()}
function sets(g,r){g.setAttribute('role','radiogroup');g.setAttribute('aria-label',r.n);r.o.forEach((n,j)=>{const l=el('label',g),e=Object.assign(document.createElement('input'),{type:'radio',name:'keys',checked:j==r.v});l.className='r k';l.append(e);const t=el('span',l,n);X.kn.forEach((k,i)=>{const s=el('small',t);el('b',s,k);s.append(' '+X.ks[j][key(j,i)])});e.onchange=()=>{r.v=j;view(j);$('ph').textContent=X.ph[j];save({keys:j})}});
const v=el('figure',g);v.className='v';v.append(Object.assign(new Image(),{src:'data:image/svg+xml,'+encodeURIComponent(ART),alt:'StickS3',onload:lines}));v.append(document.createElementNS('http://www.w3.org/2000/svg','svg'));for(let i=0;i<3;i++)el('div',v);view(r.v)}
addEventListener('resize',lines);
function draw(){const y=scrollY;X=TX[D.la];document.documentElement.lang=D.la?'nl':'en';$('h').textContent=$('s').textContent=X.s;$('w').textContent=X.w;$('w').parentNode.style.display=D.home?'none':'';$('ve').textContent='StickWatch Ptyskju version '+D.v;$('b').textContent='';
X.g.forEach((t,i)=>{const g=group(t);D.rows.filter(r=>r.g==i).forEach(r=>{if(r.k=='keys')return sets(g,r);if(!r.o)return sw(g,r.n,X.h[r.k],!!r.v,v=>save({[r.k]:v?1:0}));const e=document.createElement('select');r.o.forEach((n,j)=>{el('option',e,n).value=j});e.value=r.v;e.onchange=()=>save({[r.k]:e.value});row(g,r.n,X.h[r.k],e)});
if(i==0){const e=Object.assign(document.createElement('input'),{type:'text',value:D.loc,placeholder:'52.1, 5.3',autocomplete:'off'});e.onchange=()=>{const a=e.value.trim().split(/[,;\s]+/),n=a.map(Number);a.length==2&&a[0]&&a[1]&&Math.abs(n[0])<=90&&Math.abs(n[1])<=180?(D.loc=e.value,save({lat:n[0],lon:n[1]})):say(X.lbad,1)};row(g,X.lo,X.lh,e)}
if(i==2){inp(g,X.t,{type:'time',value:D.t,required:true},e=>e.value?save({t:e.value}):e.value=D.t);const d=el('div',g);d.className='d';d.setAttribute('role','group');d.setAttribute('aria-label',X.d);[1,2,3,4,5,6,0].forEach(n=>{const b=el('button',d,X.dn[n]);b.setAttribute('aria-pressed',!!(D.d>>n&1));b.onclick=()=>{const v=D.d^1<<n;if(!v)return;D.d=v;b.setAttribute('aria-pressed',!!(v>>n&1));save({d:v})}});
inp(g,X.go,{type:'number',min:1000,max:50000,step:500,value:D.goal},e=>{const v=+e.value;Number.isInteger(v)&&v>=1000&&v<=50000?save({goal:v}):say(X.bad,1)})}
if(i==4){const h=document.createElement('p');h.id='ph';h.textContent=X.ph[D.rows.find(r=>r.k=='keys').v];g.before(h);D.pomo.forEach((o,j)=>{const r=el('div',g);r.className='r';el('span',r,X.pw+' '+(j+1));const s=el('span',r);s.className='p';['w','b'].forEach((k,n)=>{if(n)el('span',s,'/');const e=Object.assign(document.createElement('input'),{type:'number',min:1,max:99,value:o[n],inputMode:'numeric'});e.setAttribute('aria-label',X.pw+' '+(j+1)+', '+(n?X.br:X.wk));e.onchange=()=>{const v=+e.value;Number.isInteger(v)&&v>=1&&v<=99?(o[n]=v,save({[k+j]:v})):(e.value=o[n],say(X.pbad,1))};s.append(e);el('small',s,n?X.br:X.wk)})})}});
const g=group(X.m);const p=document.createElement('p');p.textContent=X.mh;g.before(p);D.menu.forEach((n,i)=>n&&sw(g,n,'',!(D.hide>>i&1),on=>{D.hide=on?D.hide&~(1<<i):D.hide|1<<i;save({hide:D.hide})}));scrollTo(0,y)}
async function load(){const r=await fetch('/set.json');if(!r.ok)throw 0;D=await r.json();draw()}
load().catch(()=>say(X.ld,1))</script></body></html>)HTML";
struct Fld { const char* key; uint8_t PairCfg::*f; uint8_t n, set, grp; bool sw; };   // n = aantal standen, sw = aan/uit-schakelaar
static constexpr uint8_t FLD_FACE=255;                  // de wijzerplaat staat niet in het instellingenmenu van het horloge
static const Fld FLD[]={
  {"face",&PairCfg::face,FACE_COUNT,FLD_FACE,0,false}, {"theme",&PairCfg::theme,THEME_COUNT,SET_THEME,0,false}, {"font",&PairCfg::font,0,SET_FONT,0,false}, {"bg",&PairCfg::bg,BG_COUNT,SET_BG,0,false}, {"motion",&PairCfg::motion,3,SET_MOTION,0,false}, {"nred",&PairCfg::nred,2,SET_NRED,0,true},
  {"light",&PairCfg::light,4,SET_LIGHT,1,false}, {"off",&PairCfg::off,3,SET_OFF,1,false}, {"wrist",&PairCfg::wrist,4,SET_WRIST,1,false}, {"rightArm",&PairCfg::rightArm,2,SET_ROT,1,false}, {"night",&PairCfg::night,2,SET_NIGHT,1,true},
  {"sound",&PairCfg::sound,3,SET_SOUND,2,false}, {"alarmOn",&PairCfg::alarmOn,2,SET_ALARM,2,true},
  {"trackers",&PairCfg::trackers,2,SET_TRACK,3,true}, {"sync",&PairCfg::sync,2,SET_SYNC,3,true}, {"tv",&PairCfg::tv,TV_BRANDS,SET_TV,3,false}, {"h12",&PairCfg::h12,2,SET_CLOCK,3,false}, {"lang",&PairCfg::lang,2,SET_LANG,3,false},
  {"keys",&PairCfg::keys,KEYS_COUNT,SET_KEYS,5,false} };
static int fldN(const Fld& f){ return f.set==SET_FONT?fontCount():f.n; }
static const char* fldOpt(const Fld& f,int v){ return f.set==FLD_FACE?faceName(v):f.set==SET_TV?tvBrand(v):setOpt(f.set,v); }
static void jstr(String& o,const char* s){ o+='"'; for(;*s;s++){ uint8_t c=*s; if(c=='"'||c=='\\'){ o+='\\'; o+=(char)c; } else if(c<0x20){ char b[8]; sprintf(b,"\\u%04x",c); o+=b; } else o+=(char)c; } o+='"'; }
static bool ownLang,ownClock;                              // zelf gekozen op de instellingenpagina
static void common(){                                      // taal, klok, tijdzone, regio en plaats: de pagina stuurt ze bij beide formulieren mee
  String z=web->arg("z"); bool ok=z.length()>3&&z.length()<sizeof pc.tz; for(size_t i=0;ok&&i<z.length();i++) if(!isalnum(z[i])&&!strchr("<>+-,./:",z[i])) ok=false; if(ok) strlcpy(pc.tz,z.c_str(),sizeof pc.tz);
  if(web->hasArg("la")&&!ownLang) pc.lang=web->arg("la")=="1"; if(web->hasArg("h")&&!ownClock) pc.h12=web->arg("h")=="1"; if(web->hasArg("rg")) pc.region=web->arg("rg")=="2"?2:1;
  if(web->hasArg("lat")&&web->hasArg("lon")){ float a=web->arg("lat").toFloat(),o=web->arg("lon").toFloat(); if(fabsf(a)<=90&&fabsf(o)<=180){ pc.lat=a; pc.lon=o; pc.locSet=1; } } cfgNew=true; }
static bool home=false; static uint32_t lostT;             // home: de pagina loopt via het eigen wifi-netwerk
static bool num(const char* key,long lo,long hi,long& v){ String s=web->arg(key); if(!s.length()||s.length()>6) return false; for(char c:s) if(!isdigit((uint8_t)c)) return false; v=s.toInt(); return v>=lo&&v<=hi; }
static bool clock_(PairCfg& c){ int h=-1,m=-1; sscanf(web->arg("t").c_str(),"%d:%d",&h,&m); if(h<0||h>23||m<0||m>59) return false; c.alarmH=h; c.alarmM=m; return true; }
static bool deg(const char* key,float lim,float& v){ String s=web->arg(key); char* end; float x=strtof(s.c_str(),&end); if(!s.length()||*end||!(fabsf(x)<=lim)) return false; v=x; return true; }
static void sendSettings(){
  pairT0=millis(); String o; o.reserve(3584); o="{\"v\":\"" SW_VERSION; o+=SW_BUILD; o+=" · "; o+=pwrInfo(); o+="\",\"la\":"; o+=pc.lang?1:0; o+=",\"pt\":"; o+=pwrHolds()?0:1; o+=",\"home\":"; o+=home?1:0; char loc[48]=""; if(pc.locSet) sprintf(loc,"%.3f, %.3f",pc.lat,pc.lon); o+=",\"loc\":"; jstr(o,loc); o+=",\"rows\":["; bool first=true;
  for(auto& f:FLD){ if(!first) o+=','; first=false; o+="{\"k\":"; jstr(o,f.key); o+=",\"n\":"; jstr(o,f.set==FLD_FACE?TR("Wijzerplaat","Watch face"):setName(f.set)); o+=",\"g\":"; o+=(int)f.grp; o+=",\"v\":"; o+=(int)(pc.*f.f); if(!f.sw){ o+=",\"o\":["; for(int i=0;i<fldN(f);i++){ if(i) o+=','; jstr(o,fldOpt(f,i)); } o+=']'; } o+='}'; }
  char b[80]; sprintf(b,"],\"t\":\"%02u:%02u\",\"d\":%u,\"goal\":%u,\"hide\":%u,\"menu\":[",pc.alarmH,pc.alarmM,pc.alarmDays,(unsigned)pc.goal,pc.hide); o+=b; for(int i=0;i<MENU_COUNT-1;i++){ if(i) o+=','; jstr(o,MENU_MISSING>>i&1?"":menuName(i)); } o+="],\"pomo\":["; for(int i=0;i<POMO_SETS;i++){ sprintf(b,"%s[%u,%u]",i?",":"",pc.pomo.work[i],pc.pomo.brk[i]); o+=b; } o+="]}";
  web->sendHeader("Cache-Control","no-store"); web->send(200,"application/json",o); }
static void saveSettings(){                                // alleen de meegestuurde velden; klopt er één niet, dan verandert er niets
  PairCfg c=pc; long v; int got=0; bool ok=true;
  for(auto& f:FLD) if(web->hasArg(f.key)){ got++; if(num(f.key,0,fldN(f)-1,v)) c.*f.f=v; else ok=false; }
  if(web->hasArg("t")){ got++; ok=clock_(c)&&ok; }
  if(web->hasArg("d")){ got++; if(num("d",1,127,v)) c.alarmDays=v; else ok=false; }
  if(web->hasArg("goal")){ got++; if(num("goal",1000,50000,v)) c.goal=v; else ok=false; }
  if(web->hasArg("hide")){ got++; if(num("hide",0,(1<<(MENU_COUNT-1))-1,v)) c.hide=v; else ok=false; }
  for(int i=0;i<POMO_SETS;i++) for(int b=0;b<2;b++){ char k[3]={b?'b':'w',(char)('0'+i),0}; if(web->hasArg(k)){ got++; if(num(k,1,POMO_MAX,v)) (b?c.pomo.brk:c.pomo.work)[i]=v; else ok=false; } }
  if(web->hasArg("lat")||web->hasArg("lon")){ got++; if(deg("lat",90,c.lat)&&deg("lon",180,c.lon)) c.locSet=1; else ok=false; }
  if(!ok||!got){ web->send(400,"text/plain","error"); return; } if(web->hasArg("lang")) ownLang=true; if(web->hasArg("h12")) ownClock=true; pc=c; cfgNew=true; pairT0=millis(); web->send(200,"text/plain","ok"); }
static bool allowed(){                                     // via thuiswifi: alleen onze eigen pagina, niet een andere website die op de achtergrond verzoeken stuurt
  if(!home) return true; String ip=WiFi.localIP().toString(); if(web->hostHeader()==ip&&(!web->hasHeader("Origin")||web->header("Origin")=="http://"+ip)) return true; web->send(403,"text/plain","error"); return false; }
static void setRoutes(){
  web->on("/style.css",HTTP_GET,[]{ web->sendHeader("Cache-Control","no-store"); web->send_P(200,"text/css",CSS); });
  web->on("/settings",HTTP_GET,[]{ web->sendHeader("Cache-Control","no-store"); web->send_P(200,"text/html; charset=utf-8",SETPAGE); });
  web->on("/set.json",HTTP_GET,[]{ if(allowed()) sendSettings(); }); web->on("/set",HTTP_POST,[]{ if(allowed()) saveSettings(); }); }
void homeStop(){ if(!home) return; home=false; web->stop(); delete web; web=nullptr; radioOff(); }
bool homeStart(char* ip){
  homeStop(); if(!wifiConnectKnown(9000,nullptr)){ radioOff(); return false; } home=true; cfgNew=false; pairT0=lostT=millis(); strlcpy(ip,WiFi.localIP().toString().c_str(),16);
  web=new WebServer(80); static const char* hdr[]={"Origin"}; web->collectHeaders(hdr,1); setRoutes(); web->onNotFound([]{ web->sendHeader("Location","/settings"); web->send(302,"text/plain",""); }); web->begin(); return true; }
bool homeTick(char* ip,PairCfg& c,bool& ch){
  if(!home) return false; pc=c; web->handleClient(); if(cfgNew){ cfgNew=false; c=pc; ch=true; } uint32_t t=millis();
  if(WiFi.status()==WL_CONNECTED){ lostT=t; strlcpy(ip,WiFi.localIP().toString().c_str(),16); } return t-lostT<15000&&t-pairT0<300000; }
void pairStart(Ui& u,const PairCfg& c){
  pc=c; cfgNew=false; ownLang=ownClock=false; radioOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); int n=WiFi.scanNetworks(false,false,false,200); netJson="["; int put=0; for(int i=0;i<n&&put<15;i++){ String s=WiFi.SSID(i); if(!s.length()) continue; bool dup=false; for(int k=0;k<i;k++) if(WiFi.SSID(k)==s) dup=true; if(dup) continue; if(put++) netJson+=','; netJson+="{\"s\":"; jstr(netJson,s.c_str()); netJson+=",\"r\":"+String(WiFi.RSSI(i))+",\"o\":"+(WiFi.encryptionType(i)==WIFI_AUTH_OPEN?"1":"0")+"}"; } netJson+="]"; WiFi.scanDelete();
  uint8_t mac[6]; esp_read_mac(mac,ESP_MAC_WIFI_STA); sprintf(u.apSsid,"StickWatch-%02X%02X",mac[4],mac[5]); static const char A[]="abcdefghjkmnpqrstuvwxyz23456789"; for(int i=0;i<10;i++) u.apPass[i]=A[esp_random()%31]; u.apPass[10]=0; sprintf(u.qr,"WIFI:T:WPA;S:%s;P:%s;;",u.apSsid,u.apPass);
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(u.apSsid,u.apPass,1,0,2); delay(100); dns=new DNSServer; dns->start(53,"*",WiFi.softAPIP()); web=new WebServer(80);
  web->on("/",HTTP_GET,[]{ web->sendHeader("Cache-Control","no-store"); web->send_P(200,"text/html; charset=utf-8",PAGE); });
  web->on("/info",HTTP_GET,[]{ web->send(200,"application/json","{\"nets\":"+netJson+",\"la\":"+String(pc.lang)+",\"set\":"+String(pc.locSet)+",\"v\":\"" SW_VERSION "\"}"); });
  web->on("/status",HTTP_GET,[]{ web->send(200,"text/plain",String(pairSt)); });
  web->on("/wifi",HTTP_POST,[]{ common(); String s=web->arg("s"),p=web->arg("p"); if(!s.length()||s.length()>32||p.length()>64||(p.length()&&p.length()<8)){ pairSt=4; web->send(400,"text/plain","error"); return; } strlcpy(wantS,s.c_str(),33); strlcpy(wantP,p.c_str(),65); web->send(200,"text/plain","ok"); pairSt=2; connT0=0; });
  setRoutes();
  web->onNotFound([]{ web->sendHeader("Location","http://192.168.4.1/"); web->send(302,"text/plain",""); }); web->begin(); pairT0=millis(); pairSt=0; u.pairState=0; u.pairLeft=300; u.pairNet[0]=0;
}
bool pairTick(Ui& u,PairCfg& c,bool& ch){
  if(!web) return false; dns->processNextRequest(); web->handleClient(); if(cfgNew){ cfgNew=false; c=pc; ch=true; } uint32_t t=millis();
  if(pairSt<=1) pairSt=WiFi.softAPgetStationNum()?1:0;
  if(pairSt==2){ strcpy(u.pairNet,wantS); if(!connT0){ connT0=t; WiFi.disconnect(); WiFi.begin(wantS,wantP[0]?wantP:nullptr); } else if(WiFi.status()==WL_CONNECTED){ knownAdd(wantS,wantP); memset(wantP,0,65); timeSync(6000); pairSt=3; connT0=millis(); } else if(t-connT0>15000){ WiFi.disconnect(); pairSt=4; memset(wantP,0,65); connT0=t; } }
  u.pairState=pairSt; if(pairSt==3&&t-connT0>8000) return false; u.pairLeft=t-pairT0<300000?(300000-(t-pairT0))/1000:0; return u.pairLeft>0||pairSt==2||pairSt==3;
}
void pairStop(){ if(web){ web->stop(); delete web; web=nullptr; dns->stop(); delete dns; dns=nullptr; } netJson=""; WiFi.softAPdisconnect(true); radioOff(); }
