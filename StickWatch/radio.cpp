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
#include <DNSServer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <mbedtls/pkcs5.h>
#if SW_GTV
#include <NimBLEHIDDevice.h>
#endif

char gTz[48]="UTC0"; uint8_t gRegion=0;
static void region(){ esp_wifi_set_country_code(gRegion==2?"US":gRegion==1?"NL":"01",true); }   // geldt voor zenden; meeluisteren mag op alle kanalen
Known known[MAX_KNOWN]; uint8_t knownCount=0;
static bool bleOn=false, promisc=false;
// Het vorige toegangspunt, zodat verbinden zonder zoeken kan. Blijft in de slaap bewaard; ch 0 = niets onthouden.
RTC_DATA_ATTR static struct { char ssid[33], key[65]; uint8_t bssid[6], ch; } fast;

void knownLoad(){ Preferences p; p.begin("wifi",true); knownCount=p.getUChar("n",0); if(knownCount>MAX_KNOWN) knownCount=0; if(knownCount) p.getBytes("k",known,sizeof(Known)*knownCount); p.end(); }
static void knownAdd(const char* s,const char* w){            // nieuwste vooraan, zonder dubbelen
  static Known out[MAX_KNOWN]; memset(out,0,sizeof out); strlcpy(out[0].ssid,s,33); strlcpy(out[0].pass,w,65); int n=1;
  for(int i=0;i<knownCount&&n<MAX_KNOWN;i++) if(strcmp(known[i].ssid,s)) out[n++]=known[i];
  memset(&fast,0,sizeof fast);                            // misschien een nieuw wachtwoord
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
const char* tagName(uint8_t t){ switch(t){ case TAG_FINDMY: return TR("Find My-tag","Find My tag","Tag Find My"); case TAG_SMART: return "SmartTag"; case TAG_TILE: return "Tile"; case TAG_GOOGLE: return TR("Google-tag","Google tag","Tag Google"); case TAG_OTHER: return TR("Volgtag","Tracker tag","Tracker"); default: return ""; } }
Seen seen[12]; volatile uint8_t seenCount; static Dev list_[24]; static uint8_t listA[24][6]; static volatile uint8_t listN; static uint8_t folA[6]; static volatile int folR=-127; static volatile uint32_t folT; static bool fol;
static uint8_t tagOf(const NimBLEAdvertisedDevice* d,char* kind){
  if(d->haveManufacturerData()){ std::string m=d->getManufacturerData(); if(m.size()>=3){ uint16_t id=(uint8_t)m[0]|(uint8_t)m[1]<<8; uint8_t t=m[2];
    if(id==0x004C){ if(t==0x12&&m.size()>=4&&(uint8_t)m[3]==0x19){ strcpy(kind,TR("Find My-tag, los","Find My tag, separated","Find My, oddzielony")); return TAG_FINDMY; } strcpy(kind,t==0x12?TR("Find My, bij eigenaar","Find My, with owner","Find My, z właścicielem"):t==0x07?"AirPods":t==0x02?"iBeacon":t==0x09?"AirPlay":TR("Apple-apparaat","Apple device","Urządzenie Apple")); return 0; }
    if(id==0x0006) strcpy(kind,TR("Windows-apparaat","Windows device","Urządzenie Windows")); else if(id==0x0075) strcpy(kind,TR("Samsung-apparaat","Samsung device","Urządzenie Samsung")); else if(id==0x00E0) strcpy(kind,TR("Google-apparaat","Google device","Urządzenie Google")); } }
  auto has=[&](uint16_t u){ NimBLEUUID x(u); if(d->isAdvertisingService(x)) return true; for(int i=0;i<d->getServiceDataCount();i++) if(d->getServiceDataUUID(i)==x) return true; return false; };
  if(has(0xFD5A)){ strcpy(kind,"Samsung SmartTag"); return TAG_SMART; } if(has(0xFEED)||has(0xFD84)){ strcpy(kind,TR("Tile-tag","Tile tag","Tag Tile")); return TAG_TILE; } if(has(0xFCB2)){ strcpy(kind,TR("Volgtag, los","Tracker tag, separated","Tracker, oddzielony")); return TAG_OTHER; }
  if(has(0xFEAA)){ std::string s=d->getServiceData(NimBLEUUID((uint16_t)0xFEAA)); if(s.size()&&(((uint8_t)s[0]&0xFE)==0x40)){ strcpy(kind,TR("Google-volgtag","Google tracker tag","Tracker Google")); return TAG_GOOGLE; } }
  if(has(0x180D)) strcpy(kind,TR("hartslagmeter","heart rate sensor","czujnik tętna")); else if(has(0xFE2C)) strcpy(kind,TR("Android-accessoire","Android accessory","akcesorium Android")); return 0;
}
class ScanCb: public NimBLEScanCallbacks { void onResult(const NimBLEAdvertisedDevice* d) override {
  uint8_t a[6]; memcpy(a,d->getAddress().getVal(),6); int r=d->getRSSI(); if(r>-1) r=-1; if(fol){ if(!memcmp(a,folA,6)){ folR=r; folT=millis(); } return; }
  int i=0; while(i<listN&&memcmp(listA[i],a,6)) i++; bool nw=i==listN; if(nw&&listN>=24) return; Dev& v=list_[i]; char k[26]=""; uint8_t tag=tagOf(d,k);
  if(nw){ memset(&v,0,sizeof v); memcpy(listA[i],a,6); } v.rssi=r; if(d->haveName()) strlcpy(v.name,d->getName().c_str(),24); if(!v.name[0]) sprintf(v.name,"%02X:%02X:%02X:%02X:%02X:%02X",a[5],a[4],a[3],a[2],a[1],a[0]);
  if(k[0]) strlcpy(v.kind,k,26); else if(!v.kind[0]) strcpy(v.kind,d->getAddress().getType()==0||(a[5]&0xC0)==0xC0?TR("vast adres","fixed address","stały adres"):TR("wisselend adres","rotating address","zmienny adres")); v.warn=v.warn||tag; if(nw) listN=listN+1;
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
void (*syncStep)(int,float)=nullptr;
static bool waitConn(uint32_t ms){ uint32_t t=millis(); while(millis()-t<ms&&!wifiStop){ if(WiFi.status()==WL_CONNECTED) return true; if(syncStep) syncStep(SYNC_CONN,(millis()-t)/(float)ms); delay(50); } return false; }
// Wacht op het vorige toegangspunt. Geeft het snel op als het er niet is, maar niet als alleen het adres nog moet komen.
static bool waitFast(uint32_t ms){ uint32_t t=millis(),d; while((d=millis()-t)<ms&&!wifiStop){ wl_status_t s=WiFi.status(); if(s==WL_CONNECTED) return true; if((s==WL_NO_SSID_AVAIL&&d>600)||(s!=WL_IDLE_STATUS&&d>4000)) return false; delay(10); } return false; }
static void fastSave(const Known& k){
  wifi_ap_record_t a; if(esp_wifi_sta_get_ap_info(&a)!=ESP_OK||a.rssi<-78){ fast.ch=0; return; }   // te zwak: de volgende keer zoeken naar een beter punt
  if(strcmp(fast.ssid,k.ssid)){ memset(&fast,0,sizeof fast); strlcpy(fast.ssid,k.ssid,33); } memcpy(fast.bssid,a.bssid,6); fast.ch=a.primary;
  if(a.authmode!=WIFI_AUTH_WPA2_PSK&&a.authmode!=WIFI_AUTH_WPA_WPA2_PSK){ fast.key[0]=0; return; }   // WPA3 heeft het wachtwoord zelf nodig
  size_t n=strlen(k.pass); if(fast.key[0]||n<8||n>63) return; uint8_t b[32];                          // de sleutel uitrekenen kost elke keer tijd, dus een keer is genoeg
  if(!mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA1,(const uint8_t*)k.pass,n,(const uint8_t*)k.ssid,strlen(k.ssid),4096,32,b)) for(int i=0;i<32;i++) sprintf(fast.key+2*i,"%02x",b[i]); }
bool wifiConnectKnown(uint32_t ms,char* name,bool quick){
  if(!knownCount||(quick&&!fast.ch)) return false; bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region();
  if(fast.ch) for(int k=0;k<knownCount;k++) if(!strcmp(known[k].ssid,fast.ssid)){
    if(syncStep) syncStep(SYNC_CONN,0); const char* w=fast.key[0]?fast.key:known[k].pass; WiFi.begin(fast.ssid,w[0]?w:nullptr,fast.ch,fast.bssid);
    if(waitFast(ms)){ if(name) strlcpy(name,fast.ssid,33); fastSave(known[k]); return true; } break; }
  if(quick||wifiStop) return false; if(fast.ch){ fast.ch=0; fast.key[0]=0; WiFi.mode(WIFI_OFF); WiFi.mode(WIFI_STA); region(); }   // anders blijft de vorige poging het zoeken storen
  if(syncStep) syncStep(SYNC_SCAN,0); int ch=0; uint8_t mac[6]; int n=WiFi.scanNetworks(false,true,false,150); int best=-1,br=-127; for(int i=0;i<n;i++) for(int k=0;k<knownCount;k++) if(WiFi.SSID(i)==known[k].ssid&&WiFi.RSSI(i)>br){ br=WiFi.RSSI(i); best=k; ch=WiFi.channel(i); memcpy(mac,WiFi.BSSID(i),6); } WiFi.scanDelete();
  if(wifiStop) return false; if(best<0) best=0; WiFi.begin(known[best].ssid,known[best].pass[0]?known[best].pass:nullptr,ch,ch?mac:nullptr); if(name) strlcpy(name,known[best].ssid,33); if(!waitConn(ms)) return false; fastSave(known[best]); return true;
}
bool timeSync(uint32_t ms){ if(esp_sntp_enabled()) esp_sntp_stop(); sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); configTzTime(gTz,"pool.ntp.org","time.cloudflare.com"); uint32_t t=millis(); while(millis()-t<ms){ if(sntp_get_sync_status()==SNTP_SYNC_STATUS_COMPLETED){ esp_sntp_stop(); return true; } if(syncStep) syncStep(SYNC_TIME,(millis()-t)/(float)ms); delay(50); } esp_sntp_stop(); return false; }

// ---- Koppelen ------------------------------------------------------------
static WebServer* web; static DNSServer* dns; static String netJson; static uint32_t pairT0,connT0; static int pairSt; static char wantS[33],wantP[65]; static bool cfgNew; static PairCfg pc;
// Alle instellingen. De pagina tekent wat /set.json opsomt, dus een nieuwe instelling hoeft alleen in FLD te staan.
struct Fld { const char* key; uint8_t PairCfg::*f; uint8_t n, set, grp; bool sw; };   // n = aantal standen, sw = aan/uit-schakelaar
static constexpr uint8_t FLD_FACE=255;                  // de wijzerplaat staat niet in het instellingenmenu van het horloge
enum : uint8_t { G_LOOK, G_FACES, G_APPS, G_ALARM, G_KEYS, G_SCREEN, G_SYSTEM };   // de koppen op de pagina, van boven naar beneden; bij G_APPS zet de pagina de instelling onder haar app
static const Fld FLD[]={
  {"theme",&PairCfg::theme,THEME_COUNT,SET_THEME,G_LOOK,false}, {"font",&PairCfg::font,0,SET_FONT,G_LOOK,false}, {"bg",&PairCfg::bg,BG_COUNT,SET_BG,G_LOOK,false}, {"motion",&PairCfg::motion,3,SET_MOTION,G_LOOK,false}, {"nred",&PairCfg::nred,2,SET_NRED,G_LOOK,true},
  {"face",&PairCfg::face,FACE_COUNT,FLD_FACE,G_FACES,false},
  {"trackers",&PairCfg::trackers,2,SET_TRACK,G_APPS,true}, {"tv",&PairCfg::tv,TV_BRANDS,SET_TV,G_APPS,false},
  {"alarmOn",&PairCfg::alarmOn,2,SET_ALARM,G_ALARM,true}, {"sound",&PairCfg::sound,3,SET_SOUND,G_ALARM,false},
  {"keys",&PairCfg::keys,KEYS_COUNT,SET_KEYS,G_KEYS,false}, {"hold",&PairCfg::hold,HOLD_CLOCK+1,SET_HOLD,G_KEYS,false},
  {"light",&PairCfg::light,4,SET_LIGHT,G_SCREEN,false}, {"off",&PairCfg::off,3,SET_OFF,G_SCREEN,false}, {"wrist",&PairCfg::wrist,4,SET_WRIST,G_SCREEN,false}, {"night",&PairCfg::night,2,SET_NIGHT,G_SCREEN,true}, {"rightArm",&PairCfg::rightArm,2,SET_ROT,G_SCREEN,false},
  {"lang",&PairCfg::lang,LANG_COUNT,SET_LANG,G_SYSTEM,false}, {"h12",&PairCfg::h12,2,SET_CLOCK,G_SYSTEM,false}, {"sync",&PairCfg::sync,2,SET_SYNC,G_SYSTEM,true} };
static int fldN(const Fld& f){ return f.set==SET_FONT?fontCount():f.n; }
static const char* fldOpt(const Fld& f,int v){ return f.set==FLD_FACE?faceName(v):f.set==SET_TV?tvBrand(v):setOpt(f.set,v); }
static void jstr(String& o,const char* s){ o+='"'; for(;*s;s++){ uint8_t c=*s; if(c=='"'||c=='\\'){ o+='\\'; o+=(char)c; } else if(c<0x20){ char b[8]; sprintf(b,"\\u%04x",c); o+=b; } else o+=(char)c; } o+='"'; }
static bool ownLang,ownClock;                              // zelf gekozen op de instellingenpagina
static bool num(const char* key,long lo,long hi,long& v){ String s=web->arg(key); if(!s.length()||s.length()>6) return false; for(char c:s) if(!isdigit((uint8_t)c)) return false; v=s.toInt(); return v>=lo&&v<=hi; }
static void common(){                                      // taal, klok, tijdzone, regio en plaats: de pagina stuurt ze bij beide formulieren mee
  String z=web->arg("z"); bool ok=z.length()>3&&z.length()<sizeof pc.tz; for(size_t i=0;ok&&i<z.length();i++) if(!isalnum(z[i])&&!strchr("<>+-,./:",z[i])) ok=false; if(ok) strlcpy(pc.tz,z.c_str(),sizeof pc.tz);
  long la; if(!ownLang&&num("la",0,LANG_COUNT-1,la)) pc.lang=la; if(web->hasArg("h")&&!ownClock) pc.h12=web->arg("h")=="1"; if(web->hasArg("rg")) pc.region=web->arg("rg")=="2"?2:1;
  if(web->hasArg("lat")&&web->hasArg("lon")){ float a=web->arg("lat").toFloat(),o=web->arg("lon").toFloat(); if(fabsf(a)<=90&&fabsf(o)<=180){ pc.lat=a; pc.lon=o; pc.locSet=1; } } cfgNew=true; }
static bool home=false; static uint32_t lostT;             // home: de pagina loopt via het eigen wifi-netwerk
static bool clock_(PairCfg& c){ int h=-1,m=-1; sscanf(web->arg("t").c_str(),"%d:%d",&h,&m); if(h<0||h>23||m<0||m>59) return false; c.alarmH=h; c.alarmM=m; return true; }
static bool deg(const char* key,float lim,float& v){ String s=web->arg(key); char* end; float x=strtof(s.c_str(),&end); if(!s.length()||*end||!(fabsf(x)<=lim)) return false; v=x; return true; }
static void sendSettings(){
  pairT0=millis(); String o; o.reserve(5120); o="{\"v\":\"" SW_VERSION; o+=SW_BUILD; o+=" · "; o+=pwrInfo(); o+="\",\"la\":"; o+=(int)pc.lang; o+=",\"pt\":"; o+=pwrHolds()?0:1; o+=",\"home\":"; o+=home?1:0; char loc[48]=""; if(pc.locSet) sprintf(loc,"%.3f, %.3f",pc.lat,pc.lon); o+=",\"loc\":"; jstr(o,loc); o+=",\"rows\":["; bool first=true;
  for(auto& f:FLD){ if(!first) o+=','; first=false; o+="{\"k\":"; jstr(o,f.key); o+=",\"n\":"; jstr(o,f.set==FLD_FACE?TR("Wijzerplaat","Watch face","Tarcza"):setName(f.set)); o+=",\"g\":"; o+=(int)f.grp; o+=",\"v\":"; o+=(int)(pc.*f.f); if(!f.sw){ o+=",\"o\":["; for(int i=0;i<fldN(f);i++){ if(i) o+=','; jstr(o,fldOpt(f,i)); } o+=']'; } o+='}'; }
  char b[96]; sprintf(b,"],\"t\":\"%02u:%02u\",\"d\":%u,\"goal\":%u,\"hide\":%u,\"fhide\":%u,\"menu\":[",pc.alarmH,pc.alarmM,pc.alarmDays,(unsigned)pc.goal,pc.hide,pc.faceHide); o+=b; for(int i=0;i<MENU_COUNT-1;i++){ if(i) o+=','; jstr(o,MENU_MISSING>>i&1?"":menuName(i)); } o+="],\"pomo\":["; for(int i=0;i<POMO_SETS;i++){ sprintf(b,"%s[%u,%u]",i?",":"",pc.pomo.work[i],pc.pomo.brk[i]); o+=b; } o+="],\"th\":["; for(int i=0;i<THEME_COUNT;i++){ o+=i?",\"":"\""; for(int k=0;k<THEME_WEB;k++){ sprintf(b,"%06x",(unsigned)themeWeb(i,k)); o+=b; } o+='"'; } o+="]}";
  web->sendHeader("Cache-Control","no-store"); web->send(200,"application/json",o); }
static void saveSettings(){                                // alleen de meegestuurde velden; klopt er één niet, dan verandert er niets
  PairCfg c=pc; long v; int got=0; bool ok=true;
  for(auto& f:FLD) if(web->hasArg(f.key)){ got++; if(num(f.key,0,fldN(f)-1,v)) c.*f.f=v; else ok=false; }
  if(c.hold&&MENU_MISSING>>(c.hold-1)&1) ok=false;          // die app zit niet in deze versie
  if(web->hasArg("t")){ got++; ok=clock_(c)&&ok; }
  if(web->hasArg("d")){ got++; if(num("d",1,127,v)) c.alarmDays=v; else ok=false; }
  if(web->hasArg("goal")){ got++; if(num("goal",1000,50000,v)) c.goal=v; else ok=false; }
  if(web->hasArg("hide")){ got++; if(num("hide",0,(1<<(MENU_COUNT-1))-1,v)) c.hide=v; else ok=false; }
  if(web->hasArg("fhide")){ got++; if(num("fhide",0,FACE_ALL-1,v)) c.faceHide=v; else ok=false; }   // FACE_ALL zelf mag niet: er blijft altijd een wijzerplaat over
  if(c.faceHide>>c.face&1){ if(web->hasArg("face")) c.faceHide&=~(1<<c.face); else c.face=faceStep(c.faceHide,c.face); }   // een gekozen wijzerplaat gaat aan; gaat de huidige uit, dan komt de volgende
  for(int i=0;i<POMO_SETS;i++) for(int b=0;b<2;b++){ char k[3]={b?'b':'w',(char)('0'+i),0}; if(web->hasArg(k)){ got++; if(num(k,1,POMO_MAX,v)) (b?c.pomo.brk:c.pomo.work)[i]=v; else ok=false; } }
  if(web->hasArg("lat")||web->hasArg("lon")){ got++; if(deg("lat",90,c.lat)&&deg("lon",180,c.lon)) c.locSet=1; else ok=false; }
  if(!ok||!got){ web->send(400,"text/plain","error"); return; } if(web->hasArg("lang")) ownLang=true; if(web->hasArg("h12")) ownClock=true; pc=c; cfgNew=true; pairT0=millis(); web->send(200,"text/plain","ok"); }
static bool allowed(){                                     // via thuiswifi: alleen onze eigen pagina, niet een andere website die op de achtergrond verzoeken stuurt
  if(!home) return true; String ip=WiFi.localIP().toString(); if(web->hostHeader()==ip&&(!web->hasHeader("Origin")||web->header("Origin")=="http://"+ip)) return true; web->send(403,"text/plain","error"); return false; }
static void sendPage(const char* type,const uint8_t* gz,size_t n){ web->sendHeader("Cache-Control","no-store"); web->sendHeader("Content-Encoding","gzip"); web->send_P(200,type,(const char*)gz,n); }   // staat ingepakt in flash, de browser pakt uit
static void setRoutes(){
  web->on("/style.css",HTTP_GET,[]{ sendPage("text/css",CSS_GZ,sizeof CSS_GZ); });
  web->on("/settings",HTTP_GET,[]{ sendPage("text/html; charset=utf-8",SETTINGS_GZ,sizeof SETTINGS_GZ); });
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
  web->on("/",HTTP_GET,[]{ sendPage("text/html; charset=utf-8",PAIR_GZ,sizeof PAIR_GZ); });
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
