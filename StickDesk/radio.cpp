#include "radio.h"
#include "hw.h"
#include "pages.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_sntp.h>
#include <esp_random.h>
#include <esp_mac.h>
#include <WebServer.h>
#include <AsyncUDP.h>
#include "apdns.h"
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <mbedtls/pkcs5.h>
#if DESK_GTV
#include <NimBLEHIDDevice.h>
#endif

char gTz[48]="UTC0"; uint8_t gRegion=0;
static void region(){ esp_wifi_set_country_code(gRegion==2?"US":gRegion==1?"NL":"01",true); }   // geldt voor zenden; meeluisteren mag op alle kanalen
Known known[MAX_KNOWN]; uint8_t knownCount=0;
static bool bleOn=false, promisc=false;
// Het vorige toegangspunt, zodat verbinden zonder zoeken kan. Blijft in de slaap bewaard; ch 0 = niets onthouden.
// Apart per gebruik (HOP_): de tv zit misschien op een ander netwerk dan het sterkste, en een netwerk zonder internet is goed genoeg voor de instellingenpagina.
struct Fast { char ssid[33], key[65]; uint8_t bssid[6], ch; }; RTC_DATA_ATTR static Fast fasts[HOP_COUNT];

uint8_t knownRev=0; bool knownHot[MAX_KNOWN];
// Is het hetzelfde netwerk? iPhones heten vaak "Jan’s iPhone" met een krul, en wie dat overtikt krijgt een rechte apostrof.
static bool sameNet(const char* a,const char* b){ auto next=[](const char*& p)->char{ if((uint8_t)p[0]==0xE2&&(uint8_t)p[1]==0x80&&((uint8_t)p[2]==0x99||(uint8_t)p[2]==0x98)){ p+=3; return '\''; } return *p?*p++:0; }; for(;;){ const char x=next(a),y=next(b); if(x!=y) return false; if(!x) return true; } }
static int knownAt(const char* s){ for(int i=0;i<knownCount;i++) if(sameNet(known[i].ssid,s)) return i; return -1; }
// Netwerken waar geen internet achter zat terwijl een ander het wel had. Voor tijd en weer komen ze een dag lang als laatste.
struct Dead { char ssid[33]; uint32_t until; }; RTC_DATA_ATTR static Dead dead[MAX_KNOWN];
static bool isDead(const char* s){ const uint32_t now=time(nullptr); for(const Dead& d:dead) if(sameNet(d.ssid,s)&&d.until>now&&d.until-now<=86400) return true; return false; }
static void deadDel(const char* s){ for(Dead& d:dead) if(sameNet(d.ssid,s)) memset(&d,0,sizeof d); }
static void deadAdd(const char* s){ deadDel(s); Dead* o=dead; for(Dead& d:dead) if(d.until<o->until) o=&d; strlcpy(o->ssid,s,33); o->until=time(nullptr)+86400; }
void knownLoad(){ Preferences p; p.begin("wifi",true); knownCount=p.getUChar("n",0); if(knownCount>MAX_KNOWN) knownCount=0; if(knownCount) p.getBytes("k",known,sizeof(Known)*knownCount); if(p.getBytesLength("h")==sizeof knownHot) p.getBytes("h",knownHot,sizeof knownHot); p.end(); }
static void knownSave(){ knownRev++; Preferences p; p.begin("wifi",false); p.putUChar("n",knownCount); if(knownCount) p.putBytes("k",known,sizeof(Known)*knownCount); else p.remove("k"); p.putBytes("h",knownHot,sizeof knownHot); p.end(); }
static void knownAdd(const char* s,const char* w,bool hot,const char* drop){   // nieuwste vooraan, zonder dubbelen; drop: dit netwerk maakt plaats als alles vol is
  static Known out[MAX_KNOWN]; bool h[MAX_KNOWN]={hot}; memset(out,0,sizeof out); strlcpy(out[0].ssid,s,33); strlcpy(out[0].pass,w,65); int n=1; const bool full=knownCount==MAX_KNOWN&&knownAt(s)<0;
  for(int i=0;i<knownCount&&n<MAX_KNOWN;i++) if(!sameNet(known[i].ssid,s)&&!(full&&sameNet(known[i].ssid,drop))){ h[n]=knownHot[i]; out[n++]=known[i]; }
  deadDel(s); memset(fasts,0,sizeof fasts);                           // misschien een nieuw wachtwoord
  memcpy(known,out,sizeof known); memcpy(knownHot,h,sizeof h); memset(out,0,sizeof out); knownCount=n; knownSave(); }
void knownDel(const char* s){ const int k=knownAt(s); if(k<0) return; deadDel(s); for(Fast& f:fasts) if(sameNet(f.ssid,s)) memset(&f,0,sizeof f); knownCount--; for(int i=k;i<knownCount;i++){ known[i]=known[i+1]; knownHot[i]=knownHot[i+1]; } memset(&known[knownCount],0,sizeof(Known)); knownHot[knownCount]=false; knownSave(); }
static void modeOnFrame(); static void promiscOff(){ if(promisc){ esp_wifi_set_promiscuous(false); promisc=false; } modeOnFrame(); }
void radioOff(){ promiscOff(); gtvStop(); bleStop(); if(WiFi.getMode()!=WIFI_OFF){ WiFi.scanDelete(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); } }

// ---- Wifi-scan ----------------------------------------------------------
void wifiScanStart(){ bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); WiFi.disconnect(); WiFi.scanDelete(); WiFi.scanNetworks(true,true,false,180); }
static uint8_t authOf(wifi_auth_mode_t a){ switch(a){ case WIFI_AUTH_OPEN: return 0; case WIFI_AUTH_WEP: return 1; case WIFI_AUTH_WPA_PSK: return 2; case WIFI_AUTH_WPA2_PSK: case WIFI_AUTH_WPA_WPA2_PSK: return 3; case WIFI_AUTH_WPA2_WPA3_PSK: return 4; case WIFI_AUTH_WPA3_PSK: return 5; case WIFI_AUTH_WPA2_ENTERPRISE: return 6; default: return 7; } }
bool wifiScanPoll(Ui& u){
  int n=WiFi.scanComplete(); if(n==WIFI_SCAN_RUNNING) return false; if(n<0) n=0; int load[13]={0}; u.netCount=0; u.myChan=-1; int best=-127;
  for(int i=0;i<n;i++){ int ch=WiFi.channel(i),r=WiFi.RSSI(i); int w=r>-95?r+95:0; for(int k=-3;k<=3;k++){ int c=ch-1+k; if(c>=0&&c<13) load[c]+=w*(4-abs(k))/4; }
    for(int k=0;k<knownCount;k++) if(sameNet(WiFi.SSID(i).c_str(),known[k].ssid)&&r>best){ best=r; u.myChan=ch; }
    if(u.netCount<24){ Net& t=u.nets[u.netCount++]; strlcpy(t.ssid,WiFi.SSID(i).c_str(),33); memcpy(t.bssid,WiFi.BSSID(i),6); t.rssi=r; t.ch=ch; t.auth=authOf(WiFi.encryptionType(i)); t.saved=t.ssid[0]&&knownAt(t.ssid)>=0; } }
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
  uint32_t t=millis(); if(gHit){ gHit=false; gLock=t; u.guardTarget[0]=0; for(int k=0;k<bssN;k++) if(!memcmp(bss[k].b,gTarget,6)){ strlcpy(u.guardTarget,bss[k].s,33); break; } }
  if(t-gHop>300&&(!gLock||t-gLock>4000)){ gHop=t; gCh=gCh%13+1; listen(gCh); }
  if(t-gSec<1000) return false; gSec+=1000; uint32_t c=gCount; gCount=0; memmove(u.guardHist,u.guardHist+1,12*sizeof(uint16_t)); u.guardHist[12]=c; u.guardRate=c; u.guardTotal=gTotal; u.guardCh=gCh; u.guardSecs=(t-gStart)/1000;
  uint32_t last10=0; for(int i=3;i<13;i++) last10+=u.guardHist[i]; u.guardAlert=last10>=15; return true;   // losse deauths horen bij normaal verkeer
}

static void modeOnFrame(){ pCb=onFrame; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT; }

// ---- Kanaalmeter ----------------------------------------------------------
struct Ap { uint8_t b[6]; uint8_t ch; }; static Ap aps[60]; static volatile uint8_t apN; static volatile uint32_t airUs; static volatile int8_t mine,mineR;
static void IRAM_ATTR onAir(void* buf,wifi_promiscuous_pkt_type_t type){
  static const uint16_t leg[16]={10,20,55,110,10,20,55,110,480,240,120,60,540,360,180,90}, mcs[8]={65,130,195,260,390,520,585,650};   // 0,1 Mbit/s
  auto* p=(wifi_promiscuous_pkt_t*)buf; auto& x=p->rx_ctrl; uint32_t rate=x.sig_mode?mcs[x.mcs&7]*(x.cwb?2:1):leg[x.rate&15]; airUs=airUs+(x.sig_mode?40:rate<=110?192:24)+x.sig_len*80/rate;
  if(type!=WIFI_PKT_MGMT) return; const uint8_t* d=p->payload; int len=x.sig_len-4; uint8_t st=d[0]&0xFC; if((st!=0x80&&st!=0x50)||len<38) return;
  const uint8_t *e=d+36,*end=d+len; uint8_t ch=x.channel; const uint8_t* ss=nullptr; uint8_t sl=0; while(e+2<=end&&e+2+e[1]<=end){ if(e[0]==0&&e[1]<=32){ ss=e+2; sl=e[1]; } if(e[0]==3&&e[1]==1) ch=e[2]; e+=2+e[1]; }
  if(ch<1||ch>13) return; int k=0; while(k<apN&&memcmp(aps[k].b,d+16,6)) k++; if(k<60){ aps[k].ch=ch; if(k==apN){ memcpy(aps[k].b,d+16,6); apN=k+1; } }
  if(!ss||!sl||(x.rssi<=mineR&&ch!=mine)) return; char s[33]; memcpy(s,ss,sl); s[sl]=0; if(knownAt(s)>=0){ mine=ch; mineR=x.rssi; }   // bij meer toegangspunten telt het sterkste
}
static float busy_[13]; static uint8_t cCh, cSweep; static uint32_t cT;
void chanStart(){ promiscOff(); pCb=onAir; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT|WIFI_PROMIS_FILTER_MASK_DATA|WIFI_PROMIS_FILTER_MASK_CTRL; apN=0; mine=-1; mineR=-128; memset(busy_,0,sizeof busy_); cCh=0; cSweep=0; listen(1); airUs=0; cT=micros(); }
bool chanTick(Ui& u){                                  // 150 ms per kanaal, hele ronde in 2 seconden
  uint32_t el=micros()-cT; if(el<150000) return false; float b=100.f*airUs/el; if(b>100) b=100; busy_[cCh]=cSweep?busy_[cCh]*.6f+b*.4f:b;
  u.chanLoad[cCh]=busy_[cCh]+.5f; memset(u.chanAps,0,13); for(int i=0;i<apN;i++) if(u.chanAps[aps[i].ch-1]<99) u.chanAps[aps[i].ch-1]++; u.myChan=mine; u.chanNow=cCh;
  float bs=1e9f; for(int k:{0,5,10}){ float t=0; for(int i=k-2;i<=k+2;i++) if(i>=0&&i<13) t+=(busy_[i]+u.chanAps[i]*1.5f)*(3-abs(i-k))/3.f; if(t<bs-.5f){ bs=t; u.chanBest=k; } }
  if(++cCh>12){ cCh=0; if(cSweep<200) cSweep++; } listen(cCh+1); airUs=0; cT=micros(); return cSweep>0; }

// ---- Google TV (bluetooth HID) ---------------------------------------------
#if DESK_GTV
static bool gtvOn=false; static volatile bool gUp=false,gPair=false,gNew=false; static NimBLEHIDDevice* hid; static NimBLECharacteristic* hin; static uint16_t gConn=0xFFFF;
static uint8_t HMAP[]={0x05,0x0C,0x09,0x01,0xA1,0x01,0x85,0x01,0x15,0x00,0x26,0xFF,0x03,0x19,0x00,0x2A,0xFF,0x03,0x75,0x10,0x95,0x01,0x81,0x00,0xC0};
class GtvCb: public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s,NimBLEConnInfo& i) override { gConn=i.getConnHandle(); if(!gPair&&!NimBLEDevice::isBonded(i.getIdAddress())){ s->disconnect(gConn); return; } NimBLEDevice::startSecurity(gConn); }   // alleen een gekoppelde tv mag verbinden
  void onDisconnect(NimBLEServer*,NimBLEConnInfo&,int) override { gUp=false; gNew=true; }
  void onAuthenticationComplete(NimBLEConnInfo& i) override { if(i.isEncrypted()){ gUp=true; gPair=false; } gNew=true; } };
static GtvCb gtvCb;
void gtvStart(Ui& u){
  radioOff(); NimBLEDevice::init(DESK_NAME); gtvOn=true; gUp=false; gNew=true; NimBLEDevice::setPower(3); NimBLEDevice::setSecurityAuth(true,false,true); NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT); gPair=NimBLEDevice::getNumBonds()==0;
  auto* s=NimBLEDevice::createServer(); s->setCallbacks(&gtvCb,false); s->advertiseOnDisconnect(true); hid=new NimBLEHIDDevice(s); hid->setManufacturer(DESK_NAME); hid->setPnp(0x02,0x303A,0x8253,0x0100); hid->setHidInfo(0x00,0x03); hid->setReportMap(HMAP,sizeof HMAP); hin=hid->getInputReport(1); hid->setBatteryLevel(u.bat); s->start();
  auto* a=NimBLEDevice::getAdvertising(); a->setAppearance(0x03C1); a->addServiceUUID(hid->getHidService()->getUUID()); a->enableScanResponse(true); a->setName(DESK_NAME); a->start();
}
bool gtvTick(Ui& u){ uint8_t st=gUp?2:gPair?0:1; bool ch=gNew||st!=u.gtvState; gNew=false; u.gtvState=st; return ch; }
bool gtvKey(uint8_t f){ static const uint16_t us[12]={0x30,0xE9,0xEA,0xE2,0x223,0x224,0x41,0xCD,0x44,0x42,0x43,0x45}; if(!gUp||f>11) return false; uint8_t r[2]={(uint8_t)us[f],(uint8_t)(us[f]>>8)}; bool ok=hin->notify(r,2); delay(f==0?120:35); r[0]=r[1]=0; return hin->notify(r,2)&&ok; }
void gtvForget(){ if(!gtvOn) return; NimBLEDevice::deleteAllBonds(); gPair=true; gUp=false; gNew=true; auto* s=NimBLEDevice::getServer(); if(s->getConnectedCount()) s->disconnect(gConn); else NimBLEDevice::getAdvertising()->start(); }
void gtvStop(){ if(!gtvOn) return; gtvOn=false; auto* s=NimBLEDevice::getServer(); s->advertiseOnDisconnect(false); NimBLEDevice::getAdvertising()->stop(); if(s->getConnectedCount()){ s->disconnect(gConn); delay(80); } NimBLEDevice::deinit(true); delete hid; hid=nullptr; hin=nullptr; gUp=false; }
#endif

// ---- Bluetooth LE --------------------------------------------------------
const char* tagName(uint8_t t){ switch(t){ case TAG_FINDMY: return TR("Find My-tag","Find My tag","Tag Find My"); case TAG_SMART: return "SmartTag"; case TAG_TILE: return "Tile"; case TAG_GOOGLE: return TR("Google-tag","Google tag","Tag Google"); case TAG_OTHER: return TR("Volgtag","Tracker tag","Tracker"); default: return ""; } }
Seen seen[12]; volatile uint8_t seenCount; static Dev list_[24]; static uint8_t listA[24][6]; static volatile uint8_t listN; static uint8_t folA[6]; static volatile int folR=-127; static volatile uint32_t folT; static bool fol;
static uint8_t tagOf(const NimBLEAdvertisedDevice* d,char* kind){
  if(d->haveManufacturerData()){ std::string m=d->getManufacturerData(); if(m.size()>=3){ uint16_t id=(uint8_t)m[0]|(uint8_t)m[1]<<8; uint8_t t=m[2];
    if(id==0x004C){ if(t==0x12&&m.size()>=4&&(uint8_t)m[3]==0x19){ strcpy(kind,TR("Find My-tag, los","Find My tag, separated","Find My, oddalony")); return TAG_FINDMY; } strcpy(kind,t==0x12?TR("Find My, bij eigenaar","Find My, with owner","Find My, z właścicielem"):t==0x07?"AirPods":t==0x02?"iBeacon":t==0x09?"AirPlay":TR("Apple-apparaat","Apple device","Urządzenie Apple")); return 0; }
    if(id==0x0006) strcpy(kind,TR("Windows-apparaat","Windows device","Urządzenie Windows")); else if(id==0x0075) strcpy(kind,TR("Samsung-apparaat","Samsung device","Urządzenie Samsung")); else if(id==0x00E0) strcpy(kind,TR("Google-apparaat","Google device","Urządzenie Google")); } }
  auto has=[&](uint16_t u){ NimBLEUUID x(u); if(d->isAdvertisingService(x)) return true; for(int i=0;i<d->getServiceDataCount();i++) if(d->getServiceDataUUID(i)==x) return true; return false; };
  if(has(0xFD5A)){ strcpy(kind,"Samsung SmartTag"); return TAG_SMART; } if(has(0xFEED)||has(0xFD84)){ strcpy(kind,TR("Tile-tag","Tile tag","Tag Tile")); return TAG_TILE; } if(has(0xFCB2)){ strcpy(kind,TR("Volgtag, los","Tracker tag, separated","Tracker, oddalony")); return TAG_OTHER; }
  if(has(0xFEAA)){ std::string s=d->getServiceData(NimBLEUUID((uint16_t)0xFEAA)); if(s.size()&&(((uint8_t)s[0]&0xFE)==0x40)){ strcpy(kind,TR("Google-volgtag","Google tracker tag","Tracker Google")); return TAG_GOOGLE; } }
  if(has(0x180D)) strcpy(kind,TR("hartslagmeter","heart rate sensor","czujnik tętna")); else if(has(0xFE2C)) strcpy(kind,TR("Android-accessoire","Android accessory","akcesorium Android")); return 0;
}
class ScanCb: public NimBLEScanCallbacks { void onResult(const NimBLEAdvertisedDevice* d) override {
  uint8_t a[6]; memcpy(a,d->getAddress().getVal(),6); int r=d->getRSSI(); if(r>-1) r=-1; if(fol){ if(!memcmp(a,folA,6)){ folR=r; folT=millis(); } return; }
  int i=0; while(i<listN&&memcmp(listA[i],a,6)) i++; const bool nw=i==listN; char k[26]=""; const uint8_t tag=tagOf(d,k);
  if(tag){ int s=0; while(s<seenCount&&memcmp(seen[s].addr,a,6)) s++; if(s<12){ memcpy(seen[s].addr,a,6); seen[s].tag=tag; seen[s].rssi=r; if(s==seenCount) seenCount=seenCount+1; } }   // eerst de tags: in een volle trein is de lijst al vol voordat die in je tas aan de beurt is
  if(i>=24){ i=-1; for(int j=0;j<24;j++) if(!list_[j].warn&&(i<0||list_[j].rssi<list_[i].rssi)) i=j; if(i<0||(!tag&&r<=list_[i].rssi)) return; } Dev& v=list_[i];   // vol: de zwakste maakt plaats
  if(nw){ memset(&v,0,sizeof v); memcpy(listA[i],a,6); } v.rssi=r; if(d->haveName()) strlcpy(v.name,d->getName().c_str(),24); if(!v.name[0]) sprintf(v.name,"%02X:%02X:%02X:%02X:%02X:%02X",a[5],a[4],a[3],a[2],a[1],a[0]);
  if(k[0]) strlcpy(v.kind,k,26); else if(!v.kind[0]) strcpy(v.kind,d->getAddress().getType()==0||(a[5]&0xC0)==0xC0?TR("vast adres","fixed address","stały adres"):TR("wisselend adres","rotating address","zmienny adres")); v.warn=v.warn||tag; if(i==listN) listN=listN+1;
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
void (*syncStep)(int,float)=nullptr;
// Waarom lukt verbinden niet? De wifi-laag zegt het alleen in een melding. Eén keer kan toeval zijn, twee keer niet; AUTH_FAIL is meteen zeker.
static std::atomic<uint8_t> badPass{0},notSeen{0};
static void join(const char* s,const char* w,int ch=0,const uint8_t* mac=nullptr){
  static bool on=false; if(!on){ on=true; WiFi.onEvent([](arduino_event_id_t,arduino_event_info_t i){ const uint8_t r=i.wifi_sta_disconnected.reason;
    if(r==WIFI_REASON_AUTH_FAIL) badPass=2; else if(r==WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT||r==WIFI_REASON_HANDSHAKE_TIMEOUT) badPass=badPass+1; else if(r==WIFI_REASON_NO_AP_FOUND) notSeen=notSeen+1; },ARDUINO_EVENT_WIFI_STA_DISCONNECTED); }
  badPass=notSeen=0; WiFi.setAutoReconnect(true); WiFi.begin(s,w[0]?w:nullptr,ch,ch?mac:nullptr); }
static void unjoin(){ WiFi.setAutoReconnect(false); esp_wifi_disconnect(); delay(60); }   // WiFi.disconnect() doet niets zolang hij nog aan het verbinden is, en dan mislukt de volgende poging ook
static bool joinBad(){ return badPass>1||notSeen>1; }
static bool waitConn(uint32_t ms){ uint32_t t=millis(); while(millis()-t<ms&&!wifiStop){ if(WiFi.status()==WL_CONNECTED) return true; if(joinBad()) return false; if(syncStep) syncStep(SYNC_CONN,(millis()-t)/(float)ms); delay(50); } return false; }
// Wacht op het vorige toegangspunt. Geeft het snel op als het er niet is, maar niet als alleen het adres nog moet komen.
static bool waitFast(uint32_t ms){ uint32_t t=millis(),d; while((d=millis()-t)<ms&&!wifiStop){ wl_status_t s=WiFi.status(); if(s==WL_CONNECTED) return true; if((s==WL_NO_SSID_AVAIL&&d>600)||(s!=WL_IDLE_STATUS&&d>4000)) return false; delay(10); } return false; }
static void fastSave(Fast& f,const Known& k){
  wifi_ap_record_t a; RTC_DATA_ATTR static uint32_t look; const uint32_t t=time(nullptr); if(esp_wifi_sta_get_ap_info(&a)!=ESP_OK||(a.rssi<-78&&t-look>21600)){ look=t; f.ch=0; return; }   // te zwak: de volgende keer zoeken naar een beter punt, maar niet elke keer, want misschien is dat er niet
  if(strcmp(f.ssid,k.ssid)){ memset(&f,0,sizeof f); strlcpy(f.ssid,k.ssid,33); } memcpy(f.bssid,a.bssid,6); f.ch=a.primary;
  if(a.authmode!=WIFI_AUTH_WPA2_PSK&&a.authmode!=WIFI_AUTH_WPA_WPA2_PSK){ f.key[0]=0; return; }   // WPA3 heeft het wachtwoord zelf nodig
  size_t n=strlen(k.pass); if(f.key[0]||n<8||n>63) return; uint8_t b[32];                          // de sleutel uitrekenen kost elke keer tijd, dus een keer is genoeg
  if(!mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA1,(const uint8_t*)k.pass,n,(const uint8_t*)k.ssid,strlen(k.ssid),4096,32,b)) for(int i=0;i<32;i++) sprintf(f.key+2*i,"%02x",b[i]); }
void wifiHop(WifiHop& h,const char* wish,uint8_t use,bool quick){   // een kopie, want vergeten op het scherm of de webpagina kan gebeuren terwijl een andere taak hier bezig is
  memset(&h,0,sizeof h); h.count=knownCount; memcpy(h.list,known,sizeof h.list); memcpy(h.hot,knownHot,sizeof h.hot); h.slot=use; h.quick=quick; h.wish=-1; for(int k=0;k<h.count;k++) { if(wish[0]&&sameNet(h.list[k].ssid,wish)) h.wish=k; h.dead|=isDead(h.list[k].ssid)<<k; } }
static void hopScan(WifiHop& h){
  h.scanned=true; if(syncStep) syncStep(SYNC_SCAN,0); const int n=WiFi.scanNetworks(false,true,false,150);
  for(int i=0;i<n;i++){ const String s=WiFi.SSID(i); if(!s.length()) h.hidden=true; else for(int k=0;k<h.count;k++) if(sameNet(s.c_str(),h.list[k].ssid)&&(!h.at[k].ch||WiFi.RSSI(i)>h.at[k].rssi)){ strlcpy(h.at[k].ssid,s.c_str(),33); h.at[k].rssi=WiFi.RSSI(i); h.at[k].ch=WiFi.channel(i); memcpy(h.at[k].mac,WiFi.BSSID(i),6); } } WiFi.scanDelete(); }
static bool hopLate(const WifiHop& h,int k){ return h.slot==HOP_NET&&(h.dead>>k&1); }
// Het volgende netwerk dat er is: eerst het gewenste, dan het sterkste, hotspots als laatste. Voor internet komen de netwerken zonder daar nog achter.
static int hopBest(const WifiHop& h){ int b=-1; for(int k=0;k<h.count;k++) if(h.at[k].ch&&!(h.tried>>k&1)&&(b<0||(k==h.wish||b==h.wish?k==h.wish:hopLate(h,k)!=hopLate(h,b)?hopLate(h,b):h.hot[k]!=h.hot[b]?h.hot[b]:h.at[k].rssi>h.at[b].rssi))) b=k; return b; }
static bool hopWish(const WifiHop& h){ return h.wish>=0&&!(h.tried>>h.wish&1)&&!h.at[h.wish].ch&&(h.hidden||!h.gone); }   // niet gezien, maar misschien is het er toch
static bool hopAll(const WifiHop& h){ return h.tried==(1<<h.count)-1; }   // alles is geprobeerd, dus zoeken heeft geen zin meer
bool wifiMore(WifiHop& h){ if(h.count<2||hopAll(h)) return false; if(!h.scanned) hopScan(h); return hopBest(h)>=0||hopWish(h); }
bool wifiNext(WifiHop& h,uint32_t ms,char* name){
  if(hopAll(h)) return false; Fast& f=fasts[h.slot];
  if(!h.begun){ h.begun=true; if(!f.ch){ if(h.slot) f=fasts[HOP_WEB]; else if(!h.dead) f=fasts[HOP_NET]; }
    int q=-1; if(f.ch) for(int k=0;k<h.count;k++) if(!strcmp(h.list[k].ssid,f.ssid)&&(h.wish>=0?k==h.wish:h.quick||(!h.hot[k]&&!hopLate(h,k))||h.count==1)) q=k;   // een hotspot niet: eerst kijken of er iets beters is
    if(h.quick&&q<0) return false; bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region();
    if(q>=0){ if(syncStep) syncStep(SYNC_CONN,0); const char* w=f.key[0]?f.key:h.list[q].pass; join(f.ssid,w,f.ch,f.bssid);
      if(waitFast(ms)){ if(name) strlcpy(name,f.ssid,33); fastSave(f,h.list[q]); h.tried|=1<<q; h.cur=q; h.any=true; return true; } h.gone=q==h.wish; }
    if(h.quick||wifiStop) return false; if(f.ch){ f.ch=0; f.key[0]=0; WiFi.mode(WIFI_OFF); WiFi.mode(WIFI_STA); region(); } }   // anders blijft de vorige poging het zoeken storen
  else if(h.any){ if(!h.scanned) hopScan(h); unjoin(); for(int i=0;i<25&&WiFi.status()==WL_CONNECTED;i++) delay(20); }   // eerst echt weg, anders lijkt het volgende netwerk meteen verbonden
  const uint32_t t0=millis(); enum { TOTAL=25000 }; if(!h.scanned) hopScan(h);   // langer dan dit zoekt hij niet door
  auto attempt=[&](int k){ h.tried|=1<<k; auto& a=h.at[k]; if(a.ch&&strcmp(a.ssid,h.list[k].ssid)) strlcpy(h.list[k].ssid,a.ssid,33);   // zoals het netwerk zichzelf schrijft
    join(h.list[k].ssid,h.list[k].pass,a.ch,a.mac); if(!waitConn(ms)){ unjoin(); return false; }
    if(name) strlcpy(name,h.list[k].ssid,33); fastSave(f,h.list[k]); h.cur=k; const int q=knownAt(h.list[k].ssid); if(q>=0&&strcmp(known[q].ssid,h.list[k].ssid)){ strlcpy(known[q].ssid,h.list[k].ssid,33); knownSave(); } return h.any=true; };
  while(!wifiStop&&millis()-t0<TOTAL){ const int b=hopBest(h); if(b<0) break; if(attempt(b)) return true; }
  // Niet gezien: misschien verborgen, of net gemist. Zonder verborgen netwerk in de buurt is een poging met het nieuwste genoeg. Is er al een ander netwerk geprobeerd, dan alleen nog het gewenste.
  RTC_DATA_ATTR static uint8_t turn; if(h.calm){ if(!h.hidden||h.any) return false; const int k=turn++%h.count; return !h.at[k].ch&&!(h.tried>>k&1)&&!wifiStop&&attempt(k); }   // er wacht niemand: alleen gokken als er iets verborgens is, en dan een per keer, om de beurt
  if(hopWish(h)&&!wifiStop&&millis()-t0<TOTAL){ if(attempt(h.wish)) return true; if(!h.hidden) return false; }
  for(int k=0;k<h.count&&!h.any&&!wifiStop&&millis()-t0<TOTAL;k++) if(!h.at[k].ch&&!(h.tried>>k&1)&&(!h.hot[k]||h.count==1)){ if(attempt(k)) return true; if(!h.hidden) break; }
  return false;
}
bool wifiConnectKnown(uint32_t ms,char* name){ WifiHop h; wifiHop(h,"",HOP_WEB,false); const bool ok=wifiNext(h,ms,name); memset(&h,0,sizeof h); return ok; }
bool wifiOnline(bool (*work)(),bool calm){
  static WifiHop h; wifiHop(h,"",HOP_NET,false); h.calm=calm; uint8_t bad=0; bool ok=false; const uint32_t t0=millis();
  while(!wifiStop&&(!bad||millis()-t0<30000)&&wifiNext(h,9000,nullptr)){ if(work()){ ok=true; break; } bad|=1<<h.cur; }   // na een halve minuut begint hij niet meer aan een volgend netwerk
  if(ok){ deadDel(h.list[h.cur].ssid); for(int k=0;k<h.count;k++) if(bad>>k&1) deadAdd(h.list[k].ssid); }   // werkte er geen een, dan ligt het vast niet aan het netwerk
  else if(bad&&!wifiStop&&h.count>1) fasts[HOP_NET].ch=0;
  memset(&h,0,sizeof h); return ok; }
static void clockAsk(){ if(esp_sntp_enabled()) esp_sntp_stop(); sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); configTzTime(gTz,"pool.ntp.org","time.cloudflare.com"); }
static bool clockGot(){ if(sntp_get_sync_status()!=SNTP_SYNC_STATUS_COMPLETED) return false; esp_sntp_stop(); return true; }
bool timeSync(uint32_t ms,const std::atomic<bool>* stop){ clockAsk(); uint32_t t=millis(); while(millis()-t<ms&&!(stop&&*stop)){ if(clockGot()) return true; if(syncStep) syncStep(SYNC_TIME,(millis()-t)/(float)ms); delay(50); } esp_sntp_stop(); return false; }

static bool clocked;                                       // na het koppelen: de tijdserver heeft geantwoord
bool pairLate(){ if(clocked||!clockGot()) return false; return clocked=true; }

// ---- Koppelen ------------------------------------------------------------
// WebServer helpt één browser tegelijk en wacht tot 5 s op een verbinding die niets stuurt. Browsers openen die op voorraad, en dan bleef opslaan hangen. Staat er iemand te wachten, dan gaat zo'n stille verbinding er na 0,4 s uit.
struct Web:WebServer{ using WebServer::WebServer; void handleClient() override { if(_currentStatus==HC_WAIT_READ&&!_currentClient.available()&&millis()-_statusChange>400&&_server.hasClient()) _statusChange=millis()-HTTP_MAX_DATA_WAIT-1; WebServer::handleClient(); } };
static WebServer* web; static AsyncUDP dns; static String netJson; static uint32_t pairT0,connT0; static uint8_t pairSt; static char wantS[33],wantP[65],wantDrop[33]; static bool wantHot,cfgNew; static PairCfg pc;
// Alle instellingen. De pagina tekent wat /set.json opsomt, dus een nieuwe instelling hoeft alleen in FLD te staan.
struct Fld { const char* key; uint8_t PairCfg::*f; uint8_t n, set, grp; bool sw; };   // n = aantal standen, sw = aan/uit-schakelaar
static constexpr uint8_t FLD_FACE=255,FLD_WX=254,FLD_GUARD=253,FLD_CAST=252;   // deze staan niet in het instellingenmenu van StickDesk
enum : uint8_t { G_LOOK, G_FACES, G_APPS, G_ALARM, G_KEYS, G_SCREEN, G_SYSTEM };   // de koppen op de pagina, van boven naar beneden; bij G_APPS zet de pagina de instelling onder haar app
static const Fld FLD[]={
  {"theme",&PairCfg::theme,THEME_COUNT,SET_THEME,G_LOOK,false}, {"font",&PairCfg::font,0,SET_FONT,G_LOOK,false}, {"bg",&PairCfg::bg,BG_COUNT,SET_BG,G_LOOK,false}, {"motion",&PairCfg::motion,3,SET_MOTION,G_LOOK,false}, {"nred",&PairCfg::nred,2,SET_NRED,G_LOOK,true},
  {"face",&PairCfg::face,FACE_COUNT,FLD_FACE,G_FACES,false},
  {"guard",&PairCfg::guardStop,GUARD_STOPS,FLD_GUARD,G_APPS,false}, {"trackers",&PairCfg::trackers,2,SET_TRACK,G_APPS,true}, {"cast",&PairCfg::castStay,CAST_STAYS,FLD_CAST,G_APPS,false}, {"tv",&PairCfg::tv,TV_BRANDS,SET_TV,G_APPS,false}, {"fahr",&PairCfg::fahr,2,SET_TEMP,G_APPS,false}, {"wind",&PairCfg::wind,WU_COUNT,SET_WIND,G_APPS,false}, {"wx",&PairCfg::wxEvery,WX_EVERY,FLD_WX,G_APPS,false},
  {"alarmOn",&PairCfg::alarmOn,2,SET_ALARM,G_ALARM,true}, {"sound",&PairCfg::sound,3,SET_SOUND,G_ALARM,false}, {"style",&PairCfg::style,2,SET_STYLE,G_ALARM,false},
  {"keys",&PairCfg::keys,KEYS_COUNT,SET_KEYS,G_KEYS,false}, {"hold",&PairCfg::hold,MENU_COUNT+1,SET_HOLD,G_KEYS,false}, {"click",&PairCfg::click,2,SET_CLICK,G_KEYS,true}, {"tips",&PairCfg::tips,2,SET_TIPS,G_KEYS,true},
  {"light",&PairCfg::light,4,SET_LIGHT,G_SCREEN,false}, {"off",&PairCfg::off,3,SET_OFF,G_SCREEN,false}, {"wrist",&PairCfg::wrist,4,SET_WRIST,G_SCREEN,false}, {"night",&PairCfg::night,2,SET_NIGHT,G_SCREEN,true}, {"auto",&PairCfg::autoRot,2,SET_AUTO,G_SCREEN,true}, {"rot",&PairCfg::rot,4,SET_ROT,G_SCREEN,false},
  {"lang",&PairCfg::lang,LANG_COUNT,SET_LANG,G_SYSTEM,false}, {"h12",&PairCfg::h12,2,SET_CLOCK,G_SYSTEM,false}, {"sync",&PairCfg::sync,2,SET_SYNC,G_SYSTEM,true} };
static int fldN(const Fld& f){ return f.set==SET_FONT?fontCount():f.n; }
static const char* fldName(const Fld& f){ return f.set==FLD_FACE?TR("Wijzerplaat","Clock face","Tarcza"):f.set==FLD_WX?TR("Weer bijwerken","Update weather","Aktualizacja pogody"):f.set==FLD_GUARD?TR("Stoppen op de accu","Stop on battery","Zatrzymaj na baterii"):f.set==FLD_CAST?TR("Verbonden blijven","Stay connected","Utrzymuj połączenie"):setName(f.set); }
static const char* fldOpt(const Fld& f,int v){ static const char* const E[LANG_COUNT][WX_EVERY]={{"when opened","every 15 min","every 30 min","every hour","every 3 hours"},{"bij openen","elke 15 min","elke 30 min","elk uur","elke 3 uur"},{"po otwarciu","co 15 min","co 30 min","co godzinę","co 3 godziny"}};
  static const char* const G[LANG_COUNT][GUARD_STOPS]={{"never","after 30 min","after 1 hour","after 2 hours"},{"nooit","na 30 min","na 1 uur","na 2 uur"},{"nigdy","po 30 min","po 1 godzinie","po 2 godzinach"}}; static const char* const C[CAST_STAYS]={"1 min","3 min","10 min"};
  return f.set==FLD_GUARD?G[gLang][v%GUARD_STOPS]:f.set==FLD_CAST?C[v%CAST_STAYS]:f.set==FLD_WX?E[gLang][v%WX_EVERY]:f.set==FLD_FACE?faceName(v):f.set==SET_TV?tvBrand(v):setOpt(f.set,v); }
static void jstr(String& o,const char* s){ o+='"'; for(;*s;s++){ uint8_t c=*s; if(c=='"'||c=='\\'){ o+='\\'; o+=(char)c; } else if(c<0x20){ char b[8]; sprintf(b,"\\u%04x",c); o+=b; } else o+=(char)c; } o+='"'; }
static bool ownLang,ownClock;                              // zelf gekozen op de instellingenpagina
static bool num(const char* key,long lo,long hi,long& v){ String s=web->arg(key); if(!s.length()||s.length()>6) return false; for(char c:s) if(!isdigit((uint8_t)c)) return false; v=s.toInt(); return v>=lo&&v<=hi; }
static void common(){                                      // taal, klok, tijdzone, regio en plaats: de pagina stuurt ze bij beide formulieren mee
  String z=web->arg("z"); bool ok=z.length()>3&&z.length()<sizeof pc.tz; for(size_t i=0;ok&&i<z.length();i++) if(!isalnum(z[i])&&!strchr("<>+-,./:",z[i])) ok=false; if(ok) strlcpy(pc.tz,z.c_str(),sizeof pc.tz);
  long la; if(!ownLang&&num("la",0,LANG_COUNT-1,la)) pc.lang=la; if(web->hasArg("h")&&!ownClock) pc.h12=web->arg("h")=="1"; if(web->hasArg("rg")) pc.region=web->arg("rg")=="2"?2:1;
  if(pc.locSet!=LOC_OWN&&web->hasArg("lat")&&web->hasArg("lon")){ float a=web->arg("lat").toFloat(),o=web->arg("lon").toFloat(); if(fabsf(a)<=90&&fabsf(o)<=180){ pc.lat=a; pc.lon=o; pc.locSet=LOC_GUESS; pc.place[0]=0; } } cfgNew=true; }
static bool opened=false; static char added[33];           // de telefoon opende een pagina, en het netwerk dat er via die pagina bij kwam
static bool home=false; static uint32_t lostT,homeMax;     // home: de pagina loopt via het eigen wifi-netwerk; homeMax: zo lang blijft hij aan zonder gebruik
static void used(){ pairT0=millis(); homeMax=300000; }
static bool clock_(PairCfg& c){ const String s=web->arg("t"); const char* p=s.c_str(); char* e; const long h=strtol(p,&e,10); if(e==p||*e!=':') return false; p=e+1; const long m=strtol(p,&e,10); if(e==p||e!=s.c_str()+s.length()||h<0||h>23||m<0||m>59) return false; c.alarmH=h; c.alarmM=m; return true; }
static bool deg(const char* key,float lim,float& v){ String s=web->arg(key); char* end; float x=strtof(s.c_str(),&end); if(!s.length()||*end||!(fabsf(x)<=lim)) return false; v=x; return true; }
// Wijzerplaten met vakken: per vak de soort, de plek liggend en staand, en het standaardstukje; per stukje de naam in welke soorten het past, de groep en of het weer ervoor nodig is.
const uint8_t* (*facePic)(uint8_t face,size_t& n);
static void jslots(String& o){ char b[64]; o+=",\"pn\":["; for(int p=0;p<P_COUNT;p++){ if(p) o+=','; jstr(o,pieceName(p)); } o+="],\"pk\":["; for(int p=0;p<P_COUNT;p++){ sprintf(b,"%s%d",p?",":"",pieceFits(p,K_TEXT)|pieceFits(p,K_GAUGE)<<1|pieceFits(p,K_SMALL)<<2|pieceFits(p,K_DOG)<<3); o+=b; }
  o+="],\"pg\":["; for(int p=0;p<P_COUNT;p++){ sprintf(b,"%s%d",p?",":"",pieceGroup(p)); o+=b; } o+="],\"pw\":["; for(int p=0;p<P_COUNT;p++) o+=p?pieceWx(p)?",1":",0":"0";
  o+="],\"sl\":["; for(int f=0;f<FACE_COUNT;f++){ o+=f?",[":"["; for(int i=0;i<SLOTS;i++){ sprintf(b,"%s%d",i?",":"",pc.slot[f][i]); o+=b; } o+=']'; }
  o+="],\"zo\":["; for(int f=0;f<FACE_COUNT;f++){ o+=f?",[":"["; for(int i=0;i<SLOTS;i++){ const Slot& s=SLOT[f][i]; const Zone &l=s.land,&t=s.tall; if(!l.w&&!t.w) break; sprintf(b,"%s[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",i?",":"",s.kind,s.def,l.x,l.y,l.w,l.h,t.x,t.y,t.w,t.h); o+=b; } o+=']'; } o+=']'; }
static bool slots(const char* key,int f,PairCfg& c){       // s5=6,1,12,11,2,0: precies zes stukjes, en elk past in zijn vak
  const String s=web->arg(key); const char* p=s.c_str(); if(s.length()>3*SLOTS) return false; for(int i=0;i<SLOTS;i++){ if(!isdigit((uint8_t)*p)) return false; int v=0; while(isdigit((uint8_t)*p)) if((v=v*10+*p++-'0')>99) return false; if(v>=P_COUNT||!pieceFits(v,SLOT[f][i].kind)) return false; c.slot[f][i]=v; if(*p++!=(i<SLOTS-1?',':0)) return false; } return true; }
static void sendFace(){ long f; size_t n=0; const uint8_t* b=num("f",0,FACE_COUNT-1,f)&&facePic?facePic(f,n):nullptr; used(); if(!b){ web->send(404,"text/plain","error"); return; } web->sendHeader("Cache-Control","no-store"); web->send_P(200,"image/bmp",(const char*)b,n); }
static void sendSettings(){
  used(); opened=true; String o; o.reserve(8192); o="{\"v\":\"" DESK_VERSION; o+=DESK_BUILD; o+=" · "; o+=pwrInfo(); o+="\",\"la\":"; o+=(int)pc.lang; o+=",\"pt\":"; o+=pwrHolds()?0:1; o+=",\"home\":"; o+=home?1:0; o+=",\"wifi\":["; for(int i=0;i<knownCount;i++){ if(i) o+=','; jstr(o,known[i].ssid); } o+=']'; char loc[48]=""; if(pc.locSet) sprintf(loc,"%.3f, %.3f",pc.lat,pc.lon); o+=",\"loc\":"; jstr(o,loc); o+=",\"own\":"; o+=pc.locSet==LOC_OWN?1:0; o+=",\"place\":"; jstr(o,pc.place); o+=",\"rows\":["; bool first=true;
  for(auto& f:FLD){ if(!first) o+=','; first=false; o+="{\"k\":"; jstr(o,f.key); o+=",\"n\":"; jstr(o,fldName(f)); o+=",\"g\":"; o+=(int)f.grp; o+=",\"v\":"; o+=(int)(pc.*f.f); if(!f.sw){ o+=",\"o\":["; for(int i=0;i<fldN(f);i++){ if(i) o+=','; jstr(o,fldOpt(f,i)); } o+=']'; } o+='}'; }
  char b[96]; sprintf(b,"],\"t\":\"%02u:%02u\",\"d\":%u,\"goal\":%u,\"hide\":%u,\"fhide\":%u,\"menu\":[",pc.alarmH,pc.alarmM,pc.alarmDays,(unsigned)pc.goal,(unsigned)pc.hide,pc.faceHide); o+=b; for(int i=0;i<MENU_COUNT-1;i++){ if(i) o+=','; jstr(o,MENU_MISSING>>i&1?"":menuName(i)); } o+="],\"pomo\":["; for(int i=0;i<POMO_SETS;i++){ sprintf(b,"%s[%u,%u]",i?",":"",pc.pomo.work[i],pc.pomo.brk[i]); o+=b; } o+="],\"cnt\":["; for(int i=0;i<CNT_SETS;i++){ sprintf(b,"%s[%u,%u]",i?",":"",pc.cnt.reps[i],pc.cnt.sets[i]); o+=b; } o+="],\"th\":["; for(int i=0;i<THEME_COUNT;i++){ o+=i?",\"":"\""; for(int k=0;k<THEME_WEB;k++){ sprintf(b,"%06x",(unsigned)themeWeb(i,k)); o+=b; } o+='"'; } o+=']'; jslots(o); o+='}';
  web->sendHeader("Cache-Control","no-store"); web->send(200,"application/json",o); }
static void saveSettings(){                                // alleen de meegestuurde velden; klopt er één niet, dan verandert er niets
  PairCfg c=pc; long v; int got=0; bool ok=true;
  for(auto& f:FLD) if(web->hasArg(f.key)){ got++; if(num(f.key,0,fldN(f)-1,v)) c.*f.f=v; else ok=false; }
  if(c.hold&&MENU_MISSING>>(c.hold-1)&1) ok=false;          // die app zit niet in deze versie
  if(web->hasArg("rot")&&pc.autoRot&&c.autoRot) ok=false;               // dan bepaalt de sensor de stand
  if(web->hasArg("t")){ got++; ok=clock_(c)&&ok; }
  if(web->hasArg("d")){ got++; if(num("d",1,127,v)) c.alarmDays=v; else ok=false; }
  if(web->hasArg("goal")){ got++; if(num("goal",1000,50000,v)) c.goal=v; else ok=false; }
  if(web->hasArg("hide")){ got++; if(num("hide",0,(1<<(MENU_COUNT-1))-1,v)) c.hide=v; else ok=false; }
  if(web->hasArg("fhide")){ got++; if(num("fhide",0,FACE_ALL-1,v)) c.faceHide=v; else ok=false; }   // FACE_ALL zelf mag niet: er blijft altijd een wijzerplaat over
  if(c.faceHide>>c.face&1){ if(web->hasArg("face")) c.faceHide&=~(1<<c.face); else c.face=faceStep(c.faceHide,c.face); }   // een gekozen wijzerplaat gaat aan; gaat de huidige uit, dan komt de volgende
  for(int i=0;i<POMO_SETS;i++) for(int b=0;b<2;b++){ char k[3]={b?'b':'w',(char)('0'+i),0}; if(web->hasArg(k)){ got++; if(num(k,1,POMO_MAX,v)) (b?c.pomo.brk:c.pomo.work)[i]=v; else ok=false; } }
  for(int i=0;i<CNT_SETS;i++) for(int b=0;b<2;b++){ char k[3]={b?'x':'r',(char)('0'+i),0}; if(web->hasArg(k)){ got++; if(num(k,1,b?CNT_ROUNDS:CNT_REPS,v)) (b?c.cnt.sets:c.cnt.reps)[i]=v; else ok=false; } }
  for(int f=0;f<FACE_COUNT;f++){ char k[5]; sprintf(k,"s%d",f); if(web->hasArg(k)){ got++; ok=slots(k,f,c)&&ok; } }
  if(web->hasArg("lat")||web->hasArg("lon")){ got++; if(deg("lat",90,c.lat)&&deg("lon",180,c.lon)) c.locSet=LOC_OWN; else ok=false;   // de naam hoort bij deze coördinaten; zonder naam vervalt de vorige
    String n=web->arg("place"); if(n.length()>=sizeof c.place) ok=false; for(char q:n) if((uint8_t)q<0x20) ok=false; strlcpy(c.place,n.c_str(),sizeof c.place); }
  if(!ok||!got){ web->send(400,"text/plain","error"); return; } if(web->hasArg("lang")) ownLang=true; if(web->hasArg("h12")) ownClock=true; pc=c; cfgNew=true; used(); web->send(200,"text/plain","ok"); }
static bool allowed(){                                     // via thuiswifi: alleen onze eigen pagina, niet een andere website die op de achtergrond verzoeken stuurt
  if(!home) return true; String ip=WiFi.localIP().toString(); if(web->hostHeader()==ip&&(!web->hasHeader("Origin")||web->header("Origin")=="http://"+ip)) return true; web->send(403,"text/plain","error"); return false; }
static void sendPage(const char* type,const uint8_t* gz,size_t n){ web->sendHeader("Cache-Control","no-store"); web->sendHeader("Content-Encoding","gzip"); web->send_P(200,type,(const char*)gz,n); }   // staat ingepakt in flash, de browser pakt uit
// De wifi-pagina: bij het koppelen en via het eigen wifi-netwerk dezelfde. Wachtwoorden gaan er alleen in, nooit uit.
static uint8_t pairRes,pairWhy; static bool told; static char gotIp[16];   // pairRes: hoe de laatste poging afliep, blijft staan tot de volgende; told: de pagina weet dat het gelukt is
static void netsRead(int n){ netJson="["; int put=0; for(int i=0;i<n&&put<15;i++){ String s=WiFi.SSID(i); if(!s.length()) continue; bool dup=false; for(int k=0;k<i;k++) if(WiFi.SSID(k)==s) dup=true; if(dup) continue; if(put++) netJson+=','; netJson+="{\"s\":"; jstr(netJson,s.c_str()); netJson+=",\"r\":"+String(WiFi.RSSI(i))+",\"o\":"+(WiFi.encryptionType(i)==WIFI_AUTH_OPEN?"1":"0")+"}"; } netJson+="]"; WiFi.scanDelete(); }
static void sendJson(const String& o){ web->sendHeader("Cache-Control","no-store"); web->send(200,"application/json",o); }
static void sendInfo(){ if(home) used(); opened=true; String th; for(int k=0;k<3;k++){ char b[8]; sprintf(b,"%06x",(unsigned)themeWeb(pc.theme,k)); th+=b; }   // de pagina krijgt de kleuren van het gekozen thema
  const String on=home?WiFi.SSID():String(); String o="{\"nets\":"+(netJson.length()?netJson:String("[]"))+",\"th\":\""+th+"\",\"la\":"+String(pc.lang)+",\"set\":"+String(pc.locSet)+",\"home\":"+String(home?1:0)+",\"max\":"+String(MAX_KNOWN)+",\"v\":\"" DESK_VERSION "\",\"want\":"; jstr(o,!home&&pairRes==PS_FAIL?wantS:""); o+=",\"hot\":"; o+=wantHot?1:0;
  o+=",\"saved\":["; for(int i=0;i<knownCount;i++){ o+=i?",{\"s\":":"{\"s\":"; jstr(o,known[i].ssid); o+=",\"h\":"; o+=knownHot[i]?1:0; o+=",\"on\":"; o+=on.length()&&on==known[i].ssid?1:0; o+='}'; } o+="]}"; sendJson(o); }
static void sendScan(){                                    // ?go=1 begint opnieuw te zoeken; 202 = nog bezig
  if(home) used(); int n=WiFi.scanComplete(); if(web->hasArg("go")&&n!=WIFI_SCAN_RUNNING&&(home||pairSt<=PS_PHONE||pairSt==PS_FAIL)){ WiFi.scanDelete(); WiFi.scanNetworks(true,false,false,150); n=WIFI_SCAN_RUNNING; }
  if(n==WIFI_SCAN_RUNNING){ web->send(202,"text/plain",""); return; } if(n>=0) netsRead(n); sendJson(netJson.length()?netJson:String("[]")); }
static void sendPing(){ String o="{\"st\":"+String(home?-1:(int)pairSt)+",\"res\":"+String(home?0:(int)pairRes)+",\"why\":"+String((int)pairWhy)+",\"ip\":\""+(pairSt==PS_OK?gotIp:"")+"\",\"net\":"; jstr(o,home?"":wantS); o+='}'; if(!home&&pairSt==PS_OK) told=true; sendJson(o); }   // telt niet als gebruik, anders ging de pagina nooit uit
static void takeWifi(){
  const String s=web->arg("s"),p=web->arg("p"),r=web->arg("r"); const bool hot=web->arg("hs")=="1"; if(!home) common();
  if(!s.length()||s.length()>32||p.length()>64||(p.length()&&p.length()<8)){ web->send(400,"text/plain","error"); return; }
  if((knownCount==MAX_KNOWN&&knownAt(s.c_str())<0&&(!r.length()||knownAt(r.c_str())<0))||(!home&&(pairSt==PS_TEST||pairSt==PS_OK||pairSt==PS_HOT))){ web->send(409,"text/plain","error"); return; }   // vol: de pagina moet zeggen welk netwerk weg mag
  if(home){ used(); knownAdd(s.c_str(),p.c_str(),hot,r.c_str()); strlcpy(added,s.c_str(),33); web->send(200,"text/plain","ok"); return; }   // alleen bewaren: uitproberen zou deze verbinding verbreken
  strlcpy(wantS,s.c_str(),33); strlcpy(wantP,p.c_str(),65); strlcpy(wantDrop,r.c_str(),33); wantHot=hot; web->send(200,"text/plain","ok"); pairRes=PS_QR; pairWhy=PW_NONE; pairSt=hot?PS_HOT:PS_TEST; connT0=0; pairT0=millis(); }
static void setRoutes(){
  web->on("/style.css",HTTP_GET,[]{ sendPage("text/css",CSS_GZ,sizeof CSS_GZ); });
  web->on("/settings",HTTP_GET,[]{ sendPage("text/html; charset=utf-8",SETTINGS_GZ,sizeof SETTINGS_GZ); });
  web->on("/net",HTTP_GET,[]{ sendPage("text/html; charset=utf-8",PAIR_GZ,sizeof PAIR_GZ); });
  web->on("/info",HTTP_GET,[]{ if(allowed()) sendInfo(); }); web->on("/scan",HTTP_GET,[]{ if(allowed()) sendScan(); }); web->on("/ping",HTTP_GET,sendPing); web->on("/wifi",HTTP_POST,[]{ if(allowed()) takeWifi(); });
  web->on("/forget",HTTP_POST,[]{ if(!allowed()) return; used(); knownDel(web->arg("s").c_str()); web->send(200,"text/plain","ok"); });
  web->on("/set.json",HTTP_GET,[]{ if(allowed()) sendSettings(); }); web->on("/rot",HTTP_GET,[]{ if(!allowed()) return; char b[4]={(char)('0'+pc.autoRot),(char)('0'+pc.rot),0}; web->sendHeader("Cache-Control","no-store"); web->send(200,"text/plain",b); });   // de pagina vraagt dit steeds zolang Autom. draaien aan staat; telt niet als gebruik, anders ging de pagina nooit uit
  web->on("/face.bmp",HTTP_GET,[]{ if(allowed()) sendFace(); }); web->on("/set",HTTP_POST,[]{ if(allowed()) saveSettings(); }); }
void homeStop(){ if(!home) return; home=false; web->stop(); delete web; web=nullptr; radioOff(); }
static void homeServe(uint32_t max){
  home=true; cfgNew=opened=false; added[0]=0; netJson=""; homeMax=max; pairT0=lostT=millis();
  web=new Web(80); static const char* hdr[]={"Origin"}; web->collectHeaders(hdr,1); setRoutes();
  // Een letter als pad houdt de code op het scherm klein, zie linkSet() in desk.cpp. Hij wijst naar de plek op de pagina.
  web->onNotFound([]{ const String& p=web->uri(); const char c=p.length()==2?toupper(p[1]):0; web->sendHeader("Location",c=='P'?"/settings#place":c=='H'?"/settings#hold":c=='A'?"/settings#alarm":c=='W'?"/net":"/settings"); web->send(302,"text/plain",""); }); web->begin(); }
// Verbinden kan een halve minuut duren, dus dat gebeurt in een eigen taak: zo blijven de knoppen werken en is het af te breken.
static std::atomic<bool> joining{false}; static bool joinNew=false,joinOk=false;   // joinNew: gestart en nog niet afgerond
static void joinTask(void*){ joinOk=wifiConnectKnown(9000,nullptr); joining=false; vTaskDelete(nullptr); }
void homeAsk(){ homeStop(); wifiStop=false; joinOk=false; joinNew=joining=true; if(xTaskCreatePinnedToCore(joinTask,"web",10*1024,nullptr,1,nullptr,0)!=pdPASS) joining=false; }
uint8_t homePoll(char* ip){ if(!joinNew||joining) return HOME_BUSY; joinNew=false; if(!joinOk||WiFi.status()!=WL_CONNECTED){ radioOff(); return HOME_FAIL; } strlcpy(ip,WiFi.localIP().toString().c_str(),16); homeServe(300000); return HOME_OK; }
bool homeHalt(){ if(!joinNew) return true; wifiStop=true; if(joining) return false; joinNew=false; wifiStop=false; radioOff(); return true; }
bool homeOpened(){ const bool o=opened; opened=false; return o; }
bool homeAdded(char* ssid){ if(!added[0]) return false; strlcpy(ssid,added,33); added[0]=0; return true; }
bool homeLost(){ return home&&millis()-lostT>=15000; }
bool homeTick(char* ip,PairCfg& c,bool& ch){
  if(!home) return false; pc=c; web->handleClient(); if(cfgNew){ cfgNew=false; c=pc; ch=true; } uint32_t t=millis();
  if(WiFi.status()==WL_CONNECTED){ lostT=t; strlcpy(ip,WiFi.localIP().toString().c_str(),16); } return t-lostT<15000&&t-pairT0<homeMax; }
// Het eigen netwerk van StickDesk, met de pagina erop. Gaat uit zolang StickDesk op een hotspot wacht: de telefoon kan niet tegelijk hier verbonden zijn en zelf een netwerk maken.
static bool pairing=false; static uint32_t hotT0;
// Het adres hoort bij het blok dat voor voorbeelden is gereserveerd (RFC 5737), dus het is van niemand. Met een privé-adres zoals 192.168.4.1 zegt een nieuwe Android "geen internet" en opent hij de pagina niet.
static const uint8_t AP_IP[4]={192,0,2,1};
static void apUp(const Ui& u){
  const IPAddress ip(AP_IP); WiFi.mode(WIFI_AP_STA); WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0),IPAddress((uint32_t)0),ip); WiFi.softAP(u.apSsid,u.apPass,1,0,2); delay(100);
  dns.onPacket([](AsyncUDPPacket& p){ uint8_t o[APDNS_MAX]; const size_t n=apDns(p.data(),p.length(),AP_IP,o); if(n) p.write(o,n); }); dns.listen(53); web=new Web(80);
  web->on("/",HTTP_GET,[]{ sendPage("text/html; charset=utf-8",PAIR_GZ,sizeof PAIR_GZ); }); setRoutes();
  web->onNotFound([]{ web->sendHeader("Location","http://" AP_ADDR "/"); web->send(302,"text/plain",""); }); web->begin(); }
static void apDown(){ if(!web) return; web->stop(); delete web; web=nullptr; dns.close(); WiFi.softAPdisconnect(true); }
void pairStart(Ui& u,const PairCfg& c){
  pc=c; cfgNew=false; ownLang=ownClock=false; radioOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); WiFi.scanDelete(); WiFi.scanNetworks(true,false,false,200);   // op de achtergrond, dus ook dit is meteen te stoppen; pairTick() gaat verder
  uint8_t mac[6]; esp_read_mac(mac,ESP_MAC_WIFI_STA); sprintf(u.apSsid,"StickDesk-%02X%02X",mac[4],mac[5]); static const char A[]="abcdefghjkmnpqrstuvwxyz23456789"; for(int i=0;i<10;i++) u.apPass[i]=A[esp_random()%31]; u.apPass[10]=0; sprintf(u.qr,"WIFI:T:WPA;S:%s;P:%s;;",u.apSsid,u.apPass);
  pairing=true; pairT0=millis(); pairSt=u.pairState=PS_SCAN; pairRes=PS_QR; pairWhy=PW_NONE; wantHot=false; wantS[0]=0; u.pairLeft=300; u.pairNet[0]=0; u.pairClock=u.linkNoNet=false;
}
static void pairOk(Ui& u){
  knownAdd(wantS,wantP,wantHot,wantDrop); memset(wantP,0,65); strlcpy(gotIp,WiFi.localIP().toString().c_str(),16); strcpy(u.linkNet,wantS); strcpy(u.linkIp,gotIp); sprintf(u.linkUrl,"http://%s/settings",gotIp);
  pairSt=pairRes=PS_OK; told=clocked=false; connT0=millis(); clockAsk(); }
static void pairFail(Ui& u,uint8_t why){ unjoin(); WiFi.scanDelete(); memset(wantP,0,65); pairSt=pairRes=PS_FAIL; pairWhy=why; if(!web) apUp(u); connT0=pairT0=millis(); }   // met hetzelfde wachtwoord terug, dus de telefoon vindt hem weer
static void hotLook(Ui& u,uint32_t t){                     // zoekt steeds opnieuw tot de hotspot er is
  static uint32_t scanT; if(web){ if(!connT0) connT0=t; if(t-connT0<2500) return; apDown(); WiFi.scanDelete(); hotT0=t; scanT=0; }   // eerst de pagina laten weten dat het gelukt is
  const int n=WiFi.scanComplete(); if(n==WIFI_SCAN_RUNNING) return;
  if(n>=0){ int b=-1; for(int i=0;i<n;i++) if(sameNet(WiFi.SSID(i).c_str(),wantS)&&(b<0||WiFi.RSSI(i)>WiFi.RSSI(b))) b=i; if(b>=0){ const int ch=WiFi.channel(b); uint8_t mac[6]; memcpy(mac,WiFi.BSSID(b),6); strlcpy(wantS,WiFi.SSID(b).c_str(),33); WiFi.scanDelete(); join(wantS,wantP,ch,mac); pairSt=PS_TEST; connT0=t; return; } WiFi.scanDelete(); }
  if(t-hotT0>180000){ pairFail(u,PW_GONE); return; } if(!scanT||t-scanT>4000){ scanT=t; WiFi.scanNetworks(true,true,false,150); } }
bool pairTick(Ui& u,PairCfg& c,bool& ch){
  if(!pairing) return false; if(pairSt==PS_SCAN){ const int n=WiFi.scanComplete(); if(n==WIFI_SCAN_RUNNING&&millis()-pairT0<8000) return true; netsRead(n); apUp(u); pairT0=millis(); pairSt=u.pairState=PS_QR; }
  pc.rot=c.rot; if(web){ web->handleClient(); } if(cfgNew){ cfgNew=false; c=pc; ch=true; } uint32_t t=millis(); static uint32_t emptyT; const bool phone=web&&WiFi.softAPgetStationNum(); if(phone) emptyT=t;
  if(pairSt<=PS_PHONE) pairSt=phone?PS_PHONE:PS_QR; else if(pairSt==PS_FAIL&&t-connT0>10000&&t-emptyT>5000) pairSt=PS_QR;   // niemand meer verbonden: de code weer laten zien
  if(pairSt==PS_HOT) hotLook(u,t);
  else if(pairSt==PS_TEST){ if(!connT0){ if(t-pairT0>500){ connT0=t; esp_wifi_scan_stop(); unjoin(); WiFi.scanDelete(); join(wantS,wantP); } }   // de halve seconde is voor het antwoord aan de pagina: verbinden kan de telefoon eraf gooien
    else if(WiFi.status()==WL_CONNECTED) pairOk(u); else if(joinBad()||t-connT0>15000){ const uint8_t why=badPass?PW_PASS:notSeen?PW_GONE:PW_NONE; if(!web&&why!=PW_PASS&&t-hotT0<180000){ unjoin(); pairSt=PS_HOT; } else pairFail(u,why); } }
  else if(pairSt==PS_OK&&!clocked&&clockGot()) clocked=u.pairClock=true;
  t=millis();                                              // pairOk() en pairFail() zetten connT0 later dan de t van hierboven; het verschil werd dan enorm en het koppelen stopte meteen
  u.pairState=pairSt; u.pairWhy=pairWhy; u.pairHot=wantHot; strcpy(u.pairNet,wantS);
  if(pairSt==PS_OK){ const uint32_t d=t-connT0; u.linkNoNet=!clocked&&d>8000; return !(d>12000||(d>2500&&(clocked||d>8000)&&(told||!phone))); }   // even blijven, zodat de pagina het nieuwe adres krijgt
  const uint32_t from=pairSt==PS_HOT&&!web?hotT0:pairT0,all=pairSt==PS_HOT&&!web?180000:300000; u.pairLeft=t-from<all?(all-(t-from))/1000:0; return u.pairLeft>0||pairSt==PS_TEST||pairSt==PS_HOT;
}
void pairHome(uint32_t max){ if(!pairing||pairSt!=PS_OK) return; apDown(); pairing=false; homeServe(max); }
void pairStop(){ if(home) return; pairing=false; memset(wantP,0,65); apDown(); netJson=""; radioOff(); }
