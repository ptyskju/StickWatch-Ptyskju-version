// Hoofdprogramma
#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <sys/time.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include "ui.h"
#include "agenda.h"
#include "hw.h"
#include "radio.h"
#include "cast.h"
#include "weather.h"
#include "unpack.h"
#include "sound.h"                       // als laatste, zie daar

SET_LOOP_TASK_STACK_SIZE(24*1024);        // de letters en netwerkfuncties hebben meer nodig dan de standaard 8 kB

// ---- Blijvende gegevens ---------------------------------------------------
struct Cfg { uint8_t ver, light, off, wrist, rot, sound, alarmOn, alarmH, alarmM, alarmDays, trackers, sync, night, tv, face; /* vanaf versie 18, was opvulling: na hoe lang de Wifi-wacht stopt op de accu, zie GUARD_MIN */ uint8_t guardStop; uint32_t goal; /* vanaf versie 3: */ uint8_t lang, h12, region, locSet; float lat, lon; char tz[48]; /* vanaf versie 5: */ uint8_t theme, font, bg, motion, nred; /* vanaf versie 18, was opvulling: zo lang blijft Chromecast verbonden, zie CAST_MIN */ uint8_t castStay; union { /* versie 6 tot en met 12, nu hide: */ uint16_t hideOld; /* vanaf versie 19: welke geluiden, 0 = Origineel, 1 = Oldschool */ uint8_t style; }; /* vanaf versie 7: */ Pomo pomo; uint8_t pomoSel; /* vanaf versie 8: */ uint8_t keys; /* sneltoets, lang KEY2 op de klok: 0 = geen, anders menu-item + 1 */ uint8_t hold; /* vanaf versie 11: verborgen wijzerplaten */ uint16_t faceHide; /* vanaf versie 13: verborgen menu-items, °F, en hoe vaak het weer ververst, zie wxSecs() */ uint32_t hide; uint8_t fahr, wxEvery; /* vanaf versie 14: naam bij lat en lon, leeg bij zelf getypte coördinaten */ char place[PLACE_LEN]; /* vanaf versie 15: eenheid voor de wind, WU_; stond als opvulling al in versie 14 */ uint8_t wind; /* vanaf versie 16: beeld draait vanzelf mee; ook dit was opvulling */ uint8_t autoRot; };
static Cfg cfg={19,1,0,3,3,1,0,7,0,0x3E,0,1,1,0,FACE_TOEREN,0,8000,0,0,0,0,52.1f,5.3f,"UTC0",THEME_NEON,0,0,1,1,0,0,{{25,50,90},{5,10,15}},0,KEYS_GUIDE,0,0,0,0,2,"",WU_KMH,1};
static constexpr size_t CFG_V2=20, CFG_V4=80, CFG_V6=88, CFG_V10=96, CFG_V12=100, CFG_V13=108;
static_assert(offsetof(Cfg,guardStop)==15&&offsetof(Cfg,castStay)==85&&offsetof(Cfg,theme)==CFG_V4&&offsetof(Cfg,pomo)==CFG_V6&&offsetof(Cfg,hold)==CFG_V10&&offsetof(Cfg,hide)==CFG_V12&&offsetof(Cfg,wxEvery)==CFG_V13-3&&offsetof(Cfg,wind)==CFG_V12+46&&offsetof(Cfg,autoRot)==CFG_V12+47&&offsetof(Cfg,style)==86&&sizeof(Cfg)==CFG_V12+48,"oude instellingen passen niet meer");   // hideOld staat in de opvulling van versie 5 keys in die van versie 7 en faceHide in die van versie 10, dus even groot
struct Trk { uint8_t addr[6]; uint8_t tag, n; uint32_t first, last, steps0, steps1; bool ignored, told; };
RTC_DATA_ATTR struct Rtc { uint32_t magic, stepRaw, steps; uint16_t hist[24]; int16_t yday; uint8_t lastHour; float mScreen, mRadio, mSleep, mTotal, hours; int64_t sleepAt, lastSync; float ppm; bool syncTry;
  Down timer, pomo; int64_t swBase; uint32_t swMs; bool swRun; uint32_t laps[3], lapFrom; uint8_t lapCount; uint32_t alarmSeen; Trk trk[12]; uint8_t trkN; uint32_t trkNext; int8_t trkAlert; bool trkShown, imuOk; uint8_t bat;
  bool pomoShow; uint8_t dice, diceVal[DICE_MODES][2];
  struct Cnt { uint32_t n, was; uint8_t sel, reps, sets; bool show; } cnt; bool cntLate; } rt;   // timer.total: de gekozen tijd; alarmSeen: tot hier is naar de wekker gekeken; pomoShow: scherm terug na het wekken; cnt: zie Teller
static constexpr uint32_t MAGIC=0x57A7C404;
struct Learned { uint16_t n; uint16_t us[132]; }; static Learned learned[5];

static Ui u; static Cv canvas(&M5.Display); static Screen scr=S_FACE; static uint32_t lastTouch, lastDraw, scrT0; static uint32_t bootMs=0, tm_[4]; RTC_DATA_ATTR static uint32_t wakeMs=0, wakeFont=0; static bool coldBoot=false, dirty=true, dark=false, onUsb=false, displayOn=false;
static const uint8_t LIGHT[4]={40,95,160,255}; static const uint8_t OFFS[3]={5,10,20};

// ---- Licht -----------------------------------------------------------------
// Het licht gaat niet met een ruk aan en uit maar loopt, in stappen die het oog even groot vindt. DIM_MS voor het slapen dimt het scherm: elke knop houdt StickDesk dan wakker en doet verder niets. Met Beweging uit gaat alles hard.
enum { WAKE_MS=200, DIM_MS=1500, FADE_MS=280 }; static struct { int now,from,to,ms; uint32_t t0; } lamp; static bool dim=false, armed=false;   // armed: false zolang de knop die het scherm aandeed nog ingedrukt is
static bool lampTick(){ if(lamp.now==lamp.to) return false; const float x=lamp.ms?(millis()-lamp.t0)/(float)lamp.ms:1; if(x>=1) lamp.now=lamp.to; else { const float a=sqrtf(lamp.from),q=a+(sqrtf(lamp.to)-a)*x; lamp.now=(int)(q*q+.5f); } M5.Display.setBrightness(lamp.now); return lamp.now!=lamp.to; }
static void lampTo(int v,int ms){ if(v==lamp.to&&(ms||v==lamp.now)) return; lamp.from=lamp.now; lamp.to=v; lamp.ms=cfg.motion?ms:0; lamp.t0=millis(); lampTick(); }
static void undim(){ if(!dim) return; dim=false; lastTouch=millis(); lampTo(LIGHT[cfg.light],150); }
static void cntTap();                                    // op het scherm Teller telt ook de druk die het scherm wekt, zie daar
static bool fadeOut(){ auto down=[]{ return !digitalRead(PIN_KEY1)||!digitalRead(PIN_KEY2); }; bool was=M5.BtnA.isPressed()||M5.BtnB.isPressed(); lampTo(0,FADE_MS);   // false: er werd op het laatste moment toch gedrukt
  while(lampTick()){ delay(5); if(!down()) was=false; else if(!was){ dim=true; undim(); armed=false; if(!digitalRead(PIN_KEY1)) cntTap(); return false; } } return true; }

static uint32_t nowS(){ return (uint32_t)time(nullptr); }
static uint32_t timerFull(){ return rt.timer.total?rt.timer.total:300; }
static void runNow(){ u.pomoRun=rt.pomo.run; u.pomoBrk=rt.pomo.brk; u.timerRun=rt.timer.run; u.timerTotal=timerFull(); u.timerLeft=downLeft(rt.timer,nowS(),timerFull()); }
static int64_t nowMs(){ timeval t; gettimeofday(&t,nullptr); return (int64_t)t.tv_sec*1000+t.tv_usec/1000; }
// De stukjes op de wijzerplaten staan apart van cfg, dus een andere wijzerplaat of een extra stukje raakt de oude instellingen niet. Zonder deze sleutel is alles standaard.
// De naamruimte heet nog "watch", van toen dit project StickWatch heette. Niet wijzigen: dan raakt iedereen zijn instellingen kwijt.
static void slotsSave(){ Preferences p; p.begin("watch",false); p.putBytes("slots",u.slot,sizeof u.slot); p.end(); }
static void slotsLoad(){ slotsReset(u.slot); Preferences p; p.begin("watch",true); const size_t n=p.getBytesLength("slots"); if(n&&n<=sizeof u.slot&&n%SLOTS==0) p.getBytes("slots",u.slot,n); p.end();   // een wijzerplaat die er later bij kwam, houdt haar standaardstukjes
  for(int f=0;f<FACE_COUNT;f++) for(int i=0;i<SLOTS;i++) if(!pieceFits(u.slot[f][i],SLOT[f][i].kind)) u.slot[f][i]=SLOT[f][i].def; }
static bool cfgSoon=false; static void cfgSave(){ cfgSoon=false; Preferences p; p.begin("watch",false); p.putBytes("cfg",&cfg,sizeof cfg); p.end(); }
// De koppelpagina raadde de plaats uit de tijdzone en bewaarde die tot versie 13 als een echte. Aan de waarden is het te zien: twee vaste plaatsen, of breedte 45 of -33 met een lengte die bij hele kwartieren tijdverschil hoort.
static bool guessed(float la,float lo){ auto is=[](float a,float b){ return fabsf(a-b)<.001f; }; return (is(la,52.1f)&&is(lo,5.3f))||(is(la,52.2f)&&is(lo,21))||((is(la,45)||is(la,-33))&&is(lo*4/15,roundf(lo*4/15))); }
static void cfgLoad(){ bool moved_=false; Preferences p; p.begin("watch",true); size_t n=p.getBytesLength("cfg"); if(n==sizeof cfg||n==CFG_V13||n==CFG_V12||n==CFG_V10||n==CFG_V6||n==CFG_V4||n==CFG_V2){ p.getBytes("cfg",&cfg,n); moved_=cfg.ver<17; cfg.tz[47]=0; if(cfg.ver<2&&cfg.wrist) cfg.wrist=2; if(n==CFG_V2){ cfg.lang=1; cfg.region=1; cfg.locSet=1; strcpy(cfg.tz,"CET-1CEST,M3.5.0,M10.5.0/3"); } if(cfg.ver<4&&cfg.wrist==2) cfg.wrist=3; if(cfg.ver<5) cfg.theme=0;   /* had nog geen thema: zo blijft het Origineel */ if(cfg.theme>=THEME_COUNT) cfg.theme=THEME_NEON; if(cfg.ver<13) cfg.hide=cfg.hideOld; if(cfg.ver<6) cfg.hide=0; if(cfg.ver<7) cfg.hide=(cfg.hide&0x0FFF)|(cfg.hide&0x1000)<<1;   /* Pomodoro kwam op plek 12 in het menu */ if(cfg.ver<9) cfg.hide=(cfg.hide&0x3F)|(cfg.hide&~0x3F)<<1;   /* en Chromecast op plek 6 */ if(cfg.ver<8||cfg.keys>=KEYS_COUNT) cfg.keys=KEYS_CLASSIC; if(cfg.ver<13&&cfg.hold>MENU_WEATHER) cfg.hold++; if(cfg.ver<17&&cfg.hold>MENU_COUNTER) cfg.hold++; if(cfg.hold>MENU_COUNT||(cfg.hold&&MENU_MISSING>>(cfg.hold-1)&1)) cfg.hold=0; if(cfg.ver<10) cfg.hide=(cfg.hide&0x3FFF)|(cfg.hide&0x4000)<<1;   /* Dobbelen op plek 14 */ if(cfg.ver<13){ cfg.hide=(cfg.hide&0x3FF)|(cfg.hide&~0x3FF)<<1;   /* Weer op plek 10 */ if(cfg.locSet) cfg.locSet=guessed(cfg.lat,cfg.lon)?LOC_GUESS:LOC_OWN; } if(cfg.ver<17) cfg.hide=(cfg.hide&0x7FFF)|(cfg.hide&~0x7FFF)<<1;   /* Teller op plek 15 */ if(cfg.wxEvery>=WX_EVERY) cfg.wxEvery=2; cfg.fahr=cfg.fahr?1:0; if(cfg.ver<14) memset(cfg.place,0,PLACE_LEN); cfg.place[PLACE_LEN-1]=0; if(cfg.ver<11) cfg.faceHide=0; if(cfg.ver<12&&cfg.rot) cfg.rot=2;   /* was aan/uit: 0° of 180° */ cfg.rot&=3; if(cfg.ver<15||cfg.wind>=WU_COUNT) cfg.wind=WU_KMH; cfg.autoRot=cfg.ver>=16&&cfg.autoRot; if(cfg.ver<18||cfg.guardStop>=GUARD_STOPS) cfg.guardStop=0; if(cfg.ver<18||cfg.castStay>=CAST_STAYS) cfg.castStay=0; if(cfg.ver<19||cfg.style>1) cfg.style=0; cfg.ver=19; for(int i=0;i<POMO_SETS;i++){ cfg.pomo.work[i]=constrain(cfg.pomo.work[i],1,POMO_MAX); cfg.pomo.brk[i]=constrain(cfg.pomo.brk[i],1,POMO_MAX); } cfg.pomoSel%=POMO_SETS; cfg.hide&=(1u<<(MENU_COUNT-1))-1; cfg.face%=FACE_COUNT; cfg.faceHide&=FACE_ALL; if(cfg.faceHide==FACE_ALL) cfg.faceHide=0; if(cfg.faceHide>>cfg.face&1) cfg.face=faceStep(cfg.faceHide,cfg.face); cfg.light&=3; cfg.off%=3; cfg.sound%=3; cfg.theme%=THEME_COUNT; cfg.font%=fontCount(); cfg.bg%=BG_COUNT; if(cfg.motion>2) cfg.motion=1; cfg.nred=cfg.nred?1:0; if(cfg.lang>=LANG_COUNT) cfg.lang=LANG_EN; if(cfg.tv>=TV_BRANDS) cfg.tv=0; if(cfg.wrist>3) cfg.wrist=3; } if(p.getBytesLength("ir")==sizeof learned) p.getBytes("ir",learned,sizeof learned); u.menu=p.getUChar("app",0); if(moved_&&u.menu>=MENU_COUNTER) u.menu++; u.menu%=MENU_COUNT; p.end(); if(moved_){ Preferences q; q.begin("watch",false); q.putUChar("app",u.menu); q.end(); cfgSave(); }   /* de laatst geopende app schuift ook op; samen vastleggen, anders schuift hij straks nog eens */ for(auto& q:learned) if(q.n>132||!irValid(q.us,q.n)) q.n=0;
  if(!n){ Preferences d; d.begin("diag",true); if(d.isKey("n")) cfg.autoRot=0; d.end(); cfgSave(); } }   // Autom. draaien staat alleen aan op een nieuwe installatie; wie bijwerkt zonder ooit iets ingesteld te hebben, houdt het uit
static void cfgApply(){ gLang=cfg.lang; gRegion=cfg.region; strlcpy(gTz,cfg.tz,sizeof gTz); setenv("TZ",cfg.tz,1); tzset(); u.h12=cfg.h12; u.fahr=cfg.fahr; u.windUnit=cfg.wind; u.hide=cfg.hide|MENU_MISSING; u.keys=cfg.keys; u.autoRot=cfg.autoRot; }
// Wat guide onthoudt staat los van cfg, zodat een oudere versie de instellingen nog kan lezen. Een nieuwe StickDesk begint met KEYS_GUIDE, zie cfg; wie al een set had, houdt die.
static GuideSaved guideFlash; static bool guideNews(){ if(guideKept.click!=guideFlash.click||guideKept.tips!=guideFlash.tips||guideKept.back!=guideFlash.back) return true; for(int i=0;i<GUIDE_SCREENS;i++) for(int j=0;j<3;j++) if((guideKept.n[i][j]>=GUIDE_DONE)!=(guideFlash.n[i][j]>=GUIDE_DONE)) return true; return false; }
// Elke knoppenset onthoudt zelf wat er geleerd is (btn0, btn1, btn2), dus wisselen of bijwerken begint niet opnieuw. "btn" is van testversies van 1.5.4, toen er een geheugen was voor alle sets samen.
static int guideSet=0; static const char* guideKey(int set){ static char k[]="btn0"; k[3]='0'+set; return k; }
static void guideSave(bool all){ if(all?!memcmp(&guideKept,&guideFlash,sizeof guideKept):!guideNews()) return; guideFlash=guideKept; Preferences p; p.begin("watch",false); p.putBytes(guideKey(guideSet),&guideKept,sizeof guideKept); p.end(); }
static bool guideRead(GuideSaved& g,const char* key){ Preferences p; p.begin("watch",true); const size_t n=p.getBytesLength(key); const bool ok=n>=4&&n<=sizeof g&&p.getBytes(key,&g,n)==n; p.end(); return ok; }
static void guideLoad(){ GuideSaved g={}; guideSet=cfg.keys; bool had=guideRead(g,guideKey(guideSet)); if(had) guideFlash=g; else had=guideRead(g,"btn"); if(!had||g.ver<GUIDE_OLD) g={GUIDE_VER,(uint8_t)(had?g.click:1),(uint8_t)(had?g.tips:TIPS_ON)}; g.ver=GUIDE_VER; guideKept=g; guideKept.click&=1; if(guideKept.tips!=TIPS_OFF) guideKept.tips=TIPS_ON; guideSave(true); }
static void guideSwitch(){ guideSave(true); GuideSaved g={}; guideSet=cfg.keys; if(!guideRead(g,guideKey(guideSet))||g.ver<GUIDE_OLD) g={}; g.ver=GUIDE_VER; g.click=guideKept.click; g.tips=guideKept.tips; guideKept=g; guideFlash={}; guideSave(true); guideReset(); }   // andere knoppenset: verder met wat daar al bekend was. Geluid en uitleg gelden voor alle sets
static void tipsSet(bool on){ guideKept.tips=on?TIPS_ON:TIPS_OFF; memset(guideKept.n,0,sizeof guideKept.n); guideKept.back=0; Preferences p; p.begin("watch",false); for(int i=0;i<KEYS_COUNT;i++) if(i!=guideSet&&p.isKey(guideKey(i))) p.remove(guideKey(i)); p.end(); guideReset(); }   // weer aan: dan begint de uitleg opnieuw, in elke set
RTC_DATA_ATTR static bool redPause=false;               // zelf een thema gekozen tijdens Nachtrood: pas morgennacht weer rood
static bool redNow(){ bool n=u.timeOk&&(u.now.tm_hour>=23||u.now.tm_hour<7); if(!n) redPause=false; return n&&cfg.nred&&!redPause; }
// Scherm draaien. Liggend en staand zijn even groot, dus het beeld houdt altijd hetzelfde geheugen: draaien kan niet mislukken door te weinig ruimte. Het vorige beeld blijft erin staan tot er opnieuw getekend wordt; uiShow() laat het naar de nieuwe stand draaien.
static void turn(){ static uint8_t* px=(uint8_t*)heap_caps_malloc(240*135*2+4,MALLOC_CAP_DMA); M5.Display.setRotation((cfg.rot+1)&3); u.rot=cfg.rot; canvas.setBuffer(px,M5.Display.width(),M5.Display.height(),16); }
static void look(){ u.theme=redNow()?THEME_RED:cfg.theme; u.font=cfg.font; u.bg=cfg.bg; }
static bool moving(){ return cfg.motion&&(onUsb||(u.bat>=20&&(cfg.motion==1||scr==S_WEATHER))); }   // het weer beweegt ook met "aan de lader" op de accu, maar niets onder 20%
static uint32_t animMs(){ return (uint32_t)(nowMs()%3600000LL)+1; }   // de tijd voor de animaties
static int faceMs(){ return moving()?uiAnimated(u,cfg.rot&1):0; }   // ms per beeld van de wijzerplaat, 0 = staat stil
static void nextTheme(){ if(redNow()) redPause=true; else cfg.theme=cfg.theme==THEME_NEON?0:cfg.theme==0?THEME_NEON+1:(cfg.theme+1)%THEME_COUNT==0?THEME_NEON:cfg.theme+1; }   // Neon staat vooraan, net als op de instellingenpagina; de nummers zelf liggen vast in het geheugen
static bool nightNow(){ time_t t=time(nullptr); tm l; localtime_r(&t,&l); return cfg.night&&(l.tm_hour>=23||l.tm_hour<7); }

// USB telt als aanwezig zolang de voedingschip 5 V ziet of een computer via USB met de chip praat.
static bool hostSeen(){ return HWCDC::isPlugged(); }
static bool usbNow(){ if(hostSeen()||usbPower()) return true; delay(5); return usbPower()||batteryMv()<2500; }   // onleesbaar = niet gaan slapen

// ---- Geluid ---------------------------------------------------------------
uint8_t sndLevel(){ return cfg.sound; }                 // al het geluid loopt via sound.h
static void beep(int f,int ms){ sndPlay({{(uint16_t)f,(uint16_t)ms}}); }
static bool hear=false;                                    // net een andere geluidsstijl gekozen: laat hem horen, zie loop()

// ---- Tijd, stappen en verbruik ----------------------------------------------
static void account(float sec,float mA,float& part){ float m=mA*sec/3600; part+=m; rt.mTotal+=m; rt.hours+=(&part==&rt.mRadio)?0:sec/3600; }
struct WLog { uint32_t t, dur; uint8_t why, pin, armed, irq0, tries, pm[5]; uint16_t mv; }; RTC_DATA_ATTR static WLog wlog_[24]; RTC_DATA_ATTR static uint8_t wlogN; RTC_DATA_ATTR static uint8_t slArmed, slIrq, slTries; RTC_DATA_ATTR static uint16_t slMv;   // mv: de accu vlak voor het slapen. Zo laat het logboek van een nacht zien hoeveel elk uur kost
struct SLog { uint32_t t, raw, steps; uint8_t ok, why, cold, usb; }; RTC_DATA_ATTR static SLog slog[60]; RTC_DATA_ATTR static uint8_t slogN; RTC_DATA_ATTR static uint32_t stSaved; static uint8_t bootWhy, bootCold;
static void stepsSave(){ Preferences p; p.begin("watch",false); p.putUInt("t",nowS()); p.putUInt("st",rt.steps); p.putShort("yd",rt.yday); p.end(); stSaved=rt.steps; }
static void stepsUpdate(){
  uint32_t r=0; time_t t=time(nullptr); tm l; localtime_r(&t,&l); bool ok=imuSteps(r);
  if(ok){ uint32_t d=r>=rt.stepRaw?r-rt.stepRaw:r; if(d<20000){ rt.steps+=d; int h=rt.hist[rt.lastHour%24]+d; rt.hist[rt.lastHour%24]=h>65535?65535:h; } rt.stepRaw=r; }
  { SLog& g=slog[slogN%60]; g={nowS(),r,rt.steps,(uint8_t)ok,bootWhy,bootCold,(uint8_t)onUsb}; slogN=(slogN+1)%60; }
  if(l.tm_yday!=rt.yday){ if(rt.yday>=0){ rt.steps=0; memset(rt.hist,0,sizeof rt.hist); rt.mScreen=rt.mRadio=rt.mSleep=0; } rt.yday=l.tm_yday; }
  if(l.tm_hour!=rt.lastHour){ rt.lastHour=l.tm_hour; stepsSave(); }
}
static void drift(){                                     // de slaapklok loopt niet precies; corrigeer met de gemeten afwijking
  if(!rt.sleepAt) return; int64_t n=nowMs(),d=n-rt.sleepAt; if(d>0&&d<90000000LL){ account(d/1000.f,0.11f,rt.mSleep); int64_t c=(int64_t)(d*rt.ppm/1e6f); if(c){ n+=c; timeval t={(time_t)(n/1000),(suseconds_t)(n%1000*1000)}; settimeofday(&t,nullptr); } } rt.sleepAt=0;
}
// ---- Weer ------------------------------------------------------------------
// Ververst op de achtergrond, net als Trackers, en op het scherm zelf. Nachtrust zet dat stil; KEY1 op het scherm werkt altijd. Een verborgen app ververst niet, tenzij de sneltoets hem opent of de wijzerplaat het weer toont.
RTC_DATA_ATTR static Wx wx; RTC_DATA_ATTR static uint32_t wxNext; RTC_DATA_ATTR static uint8_t wxBad; static uint32_t wxT0, wxMarkT; static bool wxRun, wxShare, wxEnd, wxToo;   // wxBad: mislukte pogingen op rij
static bool wxCan(){ return cfg.locSet==LOC_OWN&&knownCount; }
static bool wxFace(){ for(int i=0;i<SLOTS;i++){ const Zone& z=cfg.rot&1?SLOT[cfg.face][i].tall:SLOT[cfg.face][i].land; if(z.w&&pieceWx(u.slot[cfg.face][i])) return true; } return false; }   // staat het weer op de gekozen wijzerplaat?
static bool wxPlan(){ return cfg.wxEvery&&wxCan()&&(!(cfg.hide>>MENU_WEATHER&1)||cfg.hold==MENU_WEATHER+1||wxFace()); }
static bool wxAuto(){ return wxPlan()&&!nightNow(); }
static uint32_t wxSecs(){ static const uint8_t m[WX_EVERY]={15,15,30,60,180}; return m[cfg.wxEvery]*60u; }   // de eerste stand haalt alleen op bij het openen
// Kijkt er niemand, dan haalt StickDesk het weer steeds minder vaak op: na elke keer voor niets twee keer zo lang wachten, tot WX_REST. De verwachting loopt intussen gewoon door, zie wxView(). Zodra iemand kijkt, geldt de gekozen tijd weer.
static constexpr uint32_t WX_REST=10800, TRK_EVERY=900; RTC_DATA_ATTR static uint32_t wxGot; RTC_DATA_ATTR static uint8_t wxIdle;   // wxGot: laatst gelukt, op onze klok (wx.at is van Open-Meteo en loopt tot een kwartier achter); wxIdle: keren op rij opgehaald sinds er iemand keek
static void wxSaw(){ if(!wxIdle) return; wxIdle=0; if(!wxBad) wxNext=min(wxNext,wxGot+wxSecs()); }
static void wxDone(bool ok){ uint32_t s=wxSecs(); if(ok){ wxBad=0; wxGot=nowS(); s=max(s,min(s<<wxIdle,WX_REST)); if(wxIdle<4) wxIdle++; } else { if(wxBad<4) wxBad++; s=min(s<<(wxBad-1),max<uint32_t>(s,7200)); } wxNext=nowS()+s; }   // onderweg, zonder bekend netwerk, steeds minder vaak proberen: hooguit elke twee uur
// De tijd gaat een keer per dag mee met het weer, dus zonder nog eens wifi te zoeken, en anders om 4 uur, zie agClock(). Met het scherm aan alleen dan: overdag verspringt er niets in beeld. Lukt het niet, dan pas na 6 uur weer: wachten op een tijdserver die zwijgt kost 5 s wifi.
static constexpr int64_t HOUR_MS=3600000; RTC_DATA_ATTR static uint32_t clockAsked, clockGo;   // clockAsked: laatst een tijdserver gevraagd die zweeg; clockGo: laatst wifi aangezet, ook voor de tijd

// Wie de klok ook verzet (tijdserver, telefoon, USB), en wanneer: dit ziet het, en wat loopt, loopt gewoon door. clkErr: alles bij elkaar sinds de vorige keer, daar leert de slaapklok van, zie drift().
static int64_t clkB,clkT,clkErr; static void pomoSave();
static void clockWatch(int least=100){ const int64_t n=nowMs(),e=esp_timer_get_time()/1000,err=clkB?n-clkB-(e-clkT):0; if(clkB&&llabs(err)<least) return; clkB=n; clkT=e; clkErr+=err;
  for(Down* d:{&rt.timer,&rt.pomo}) downFix(*d,err,rt.lastSync,n); rt.swBase+=clockFix(err,rt.swBase,rt.lastSync,n); if(rt.pomo.run&&llabs(err)>2000) pomoSave(); }   // ook na een herstart moet hij kloppen
RTC_DATA_ATTR static float ppmKept;                       // wat drift() leerde, zoals het in flash staat: na een herstart hoeft dat niet opnieuw
static void clockSynced(){ clockWatch(1); const int64_t n=nowMs(),el=n-rt.lastSync; if(el>6*HOUR_MS&&clockSmall(clkErr,rt.lastSync,n)) rt.ppm=constrain(rt.ppm+0.7f*clkErr*1e6f/el,-30000.f,30000.f); clkErr=0; rt.lastSync=n; if(fabsf(rt.ppm-ppmKept)>100){ Preferences p; p.begin("watch",false); p.putShort("ppm",ppmKept=rt.ppm); p.end(); } }
static void clockEnd(){ if(wxClock==WXC_ASKED) clockAsked=nowS(); if(wxClock==WXC_SET) clockSynced(); }   // zonder verbinding is er niets gevraagd
static void wxDrop(){ if(!wxRun) return; wxStop(); clockEnd(); wxRun=wxEnd=false; if(!wxShare) account((millis()-wxT0)/1000.f,100,rt.mRadio); if(wxToo) wxNext=nowS()+60; }   // iets anders heeft de radio nodig
static bool wxGone(){ if(!wxRun) return true; wxEnd=true; if(!wxHalt()) return false; wxDrop(); return true; }   // ophouden zonder te wachten, zie castGone()
static void wxBegin(uint8_t share,uint8_t due=0){ const bool clock=due?due>>AG_CLOCK&1:!rt.lastSync,wx=!due||due>>AG_WX&1; if(wxRun||!knownCount||(wx&&!wxCan())) return; if(clock) clockGo=nowS(); wxToo=wx; wxRun=true; wxShare=share==WX_LENT; wxT0=millis(); wxStart(cfg.lat,cfg.lon,share,clock,wxToo,!displayOn); }   // due: wat agDue() zegt; 0 = iemand vraagt om het weer, en de tijd gaat mee als die nog nooit gelijkgezet is
static void castDrop(); static bool webOn();
static bool wxTick(){ if(!wxRun) return false; if(wxEnd){ wxGone(); return false; } uint8_t r=wxPoll(wx); if(r==WXR_BUSY) return false; wxRun=false; if(!wxShare) account((millis()-wxT0)/1000.f,100,rt.mRadio); clockEnd();
  if(!wxToo) return true;
  if(r==WXR_DEAD&&wxShare&&u.wxMark==WXM_BUSY&&!webOn()&&knownCount>1){ castDrop(); wxBegin(false); return false; }   // de tv zit op een netwerk zonder internet: wie om het weer vraagt, krijgt het via een ander
  if(r!=WXR_OK&&wxShare) wxNext=nowS()+600; else wxDone(r==WXR_OK); if(u.wxMark==WXM_BUSY){ u.wxMark=r==WXR_OK?WXM_OK:WXM_FAIL; wxMarkT=millis(); } return true; }
static bool wxUi(){ u.wxBusy=wxRun; bool ok=cfg.locSet==LOC_OWN&&wxView(wx,nowS(),max<uint32_t>(wxSecs()*2,3600)+600,u.wx); u.wxState=ok?WXS_OK:cfg.locSet!=LOC_OWN?WXS_PLACE:!knownCount?WXS_PAIR:wxRun?WXS_WAIT:WXS_FAIL; return ok; }
static bool doSync(){
  uint32_t m0=millis(); bool ok=wifiOnline([]{ return timeSync(7000); }); if(!ok) radioOff(); uint32_t used=millis()-m0; account(used/1000.f,100,rt.mRadio);
  clockGo=nowS(); if(ok){ clockSynced(); if(wxAuto()&&nowS()>=wxNext) wxBegin(WX_TAKE,1<<AG_WX); else radioOff(); } return ok;   // alleen bij het opstarten, met een balk in beeld. Het weer gaat meteen mee, terwijl de klok al in beeld komt
}
// Wat er wanneer moet, zie agenda.h. Altijd opnieuw uit de stand zelf, dus er is niets bij te houden. Ligt een tijd verder weg dan kan, dan is de klok teruggezet: dan maar nu.
static Agenda plan(){ clockWatch(); Agenda a={}; const uint32_t t=nowS(),sync=rt.lastSync/1000; auto soon=[t](uint32_t x,uint32_t most){ return x>t+most?t:max<uint32_t>(x,1); }; const bool low=u.bat<8&&!onUsb,night=nightNow();
  if(rt.timer.run) a.at[AG_TIMER]=rt.timer.end; if(rt.pomo.run) a.at[AG_POMO]=rt.pomo.end;
  if(cfg.alarmOn) a.at[AG_ALARM]=agAlarm(rt.alarmSeen,t,cfg.alarmH,cfg.alarmM,cfg.alarmDays);
  a.at[AG_HOUR]=agHour(t); if(low) return a;
  if(cfg.trackers&&!night&&!onUsb) a.at[AG_TRK]=soon(rt.trkNext,TRK_EVERY);
  if(wxAuto()){ a.at[AG_WX]=soon(wxNext,WX_REST); a.ride[AG_WX]=a.at[AG_WX]-min(a.at[AG_WX],wxSecs()/2); }
  if(cfg.sync&&knownCount){ const uint32_t asked=min(clockAsked,t); a.at[AG_CLOCK]=agClock(sync,asked,min(clockGo,t),wxPlan()&&!onUsb); if(!sync||!displayOn) a.ride[AG_CLOCK]=max<uint32_t>(sync+20*3600,asked+6*3600); }
  return a; }
static void sunTimes(){                                  // zon op/onder voor de ingestelde plaats
  float d=u.now.tm_yday+1,g=2*PI/365*(d-1+.5f),eq=229.18f*(0.000075f+0.001868f*cosf(g)-0.032077f*sinf(g)-0.014615f*cosf(2*g)-0.040849f*sinf(2*g)),dec=0.006918f-0.399912f*cosf(g)+0.070257f*sinf(g)-0.006758f*cosf(2*g)+0.000907f*sinf(2*g)-0.002697f*cosf(3*g)+0.00148f*sinf(3*g);
  time_t t=time(nullptr); tm z; gmtime_r(&t,&z); int off=(u.now.tm_hour-z.tm_hour)*60+u.now.tm_min-z.tm_min; if(off>840) off-=1440; if(off<-720) off+=1440;
  float la=constrain(cfg.lat,-89.f,89.f)*DEG_TO_RAD,ha=acosf(constrain(cosf(90.833f*DEG_TO_RAD)/(cosf(la)*cosf(dec))-tanf(la)*tanf(dec),-1.f,1.f))*RAD_TO_DEG,noon=720-4*cfg.lon-eq+off; u.sunriseMin=noon-4*ha; u.sunsetMin=noon+4*ha; }
static bool anim=false, todo=false;                      // anim: er beweegt iets op het scherm, todo: het nieuwe scherm is getekend maar nog niet begonnen, zie settle()
// Lading uit de spanning. Laden tilt die meteen op, zo'n 110 mV, en dan leek een accu van 7% na een minuut 15%. Dus in de eerste 30 s aan de lader meten hoeveel hij stijgt boven de laatste stand zonder lader, en dat er tijdens het laden aftrekken. Langer meten telt ook mee wat er echt bij komt.
static constexpr uint16_t LIFT_MV=80,LIFT_MAX=200; RTC_DATA_ATTR static uint16_t restMv,liftMv=LIFT_MV; RTC_DATA_ATTR static uint32_t liftT;   // zonder laatste stand, na een koude start aan de lader: LIFT_MV
// Vanaf CV_MV houdt de lader de spanning vast en zakt de stroom, in zo'n kwartier tot een derde. De verhoging zakt mee (liftK), anders blijft de stand op 91% hangen.
// Net los is de spanning nog te hoog. Tot SETTLE_S daarna telt daarom niet meer dan de laatste stand aan de lader, anders springt 91% naar 100%.
static constexpr uint16_t CV_MV=4170,SETTLE_S=600; RTC_DATA_ATTR static float liftK=1; RTC_DATA_ATTR static uint16_t estMv; RTC_DATA_ATTR static uint32_t offT; RTC_DATA_ATTR static uint8_t offPct;   // estMv: laatste schatting zonder de lader; 0 = er is niet geladen
// Vol is hij pas als we de lader hem vol zagen maken: hij laadde tot bij de top (cvSeen), en toen hield hij op. Alleen "laadt niet" zegt niets, want zo staat de lader er ook bij als hij niet begonnen is: dan telt gewoon de spanning. Vol blijft vol tot de kabel eruit gaat, ook als hij even bijlaadt.
// Waar een volle accu daarna op blijft staan verschilt per accu. fullMv onthoudt dat (omhoog pas na tien minuten rust, want net na het laden is de spanning nog te hoog), en boven 4 V telt de stand daar naartoe; 20 mV eraf, want op de accu trekt het scherm hem iets omlaag.
static constexpr uint16_t TOP_MV=4000; RTC_DATA_ATTR static uint16_t fullMv; RTC_DATA_ATTR static bool full; static uint16_t calcMv; static bool batSoon=false;   // batSoon: meteen nog eens lezen, want net na het insteken meldt de lader zich nog niet
RTC_DATA_ATTR static bool cvSeen; RTC_DATA_ATTR static float chgS; RTC_DATA_ATTR static uint16_t fullKept,liftKept,onMv; RTC_DATA_ATTR static uint8_t lcdSaid[3];   // chgS: zo lang laadt hij al, onMv: laatste spanning tijdens het laden, Kept: wat er bewaard is, lcdSaid: lcdState() voor en na de slaap bij een koude start, en pwrCause()
// 4100 tot hij het weet: op een echte StickS3 zakte een bijna volle accu (4,14 V aan de lader) los naar 4,09 V. De naam is fullmv; onder "full" stond in een testversie soms een te lage waarde.
static void batLoad(){ if(fullMv) return; Preferences p; p.begin("diag",true); fullMv=fullKept=constrain(p.getUShort("fullmv",4100),4050,4150); liftMv=liftKept=constrain(p.getUShort("lift",LIFT_MV),20,LIFT_MAX); p.end(); }
static uint8_t batPct(uint16_t mv){ batLoad(); return mv<=TOP_MV?batteryPct(mv):min(100,82+18*(mv-TOP_MV)/(fullMv-TOP_MV)); }
static void batKeep(const char* k,uint16_t v,uint16_t& kept){ if(abs((int)v-kept)<=10) return; kept=v; Preferences p; p.begin("diag",false); p.putUShort(k,v); p.end(); }
static uint8_t batRead(bool busy){ const uint16_t mv=batteryMv(); static uint32_t t0=0; static bool idle=false; static uint32_t idleT=0; const float dt=min<uint32_t>(millis()-t0,60000)/1000.f; t0=millis(); batSoon=false; batLoad();
  if(!onUsb){ full=cvSeen=idle=false; chgS=0; if(estMv&&!offT){ offT=nowS(); offPct=rt.bat; if(onMv>mv&&liftK>.9f) batKeep("lift",constrain(onMv-mv+20,20,LIFT_MAX),liftKept); } onMv=0; const bool settle=offT&&nowS()-offT<SETTLE_S; if(!settle) estMv=0,offT=0; restMv=settle?min(mv,estMv):mv; liftT=0; liftK=1; calcMv=restMv; return settle?min(batPct(mv),offPct):batPct(mv); }
  offT=0; if(busy){ chgS+=dt; onMv=mv; if(mv>=4150||(mv>=4100&&chgS>=300)) cvSeen=true; } if(mv<TOP_MV) full=cvSeen=false; else if(!busy){ if(!idle) batSoon=true; else if(cvSeen) full=true; } if(busy||!idle) idleT=millis(); idle=!busy;
  if(full){ estMv=0; if(!busy){ batPct(mv); const uint16_t f=constrain(mv-20,4050,4150); if(f<fullMv||millis()-idleT>SETTLE_S*1000u) { fullMv=f; batKeep("fullmv",f,fullKept); } } calcMv=fullMv; return 100; } if(!busy){ calcMv=mv; return batPct(mv); }
  if(!liftT) liftT=nowS(); if(restMv&&nowS()-liftT<30) liftMv=mv>restMv?min<uint16_t>(mv-restMv,LIFT_MAX):0; else if(mv>=CV_MV) liftK*=expf(-dt/900);
  calcMv=estMv=mv-(uint16_t)(liftMv*liftK); return min<uint8_t>(batPct(estMv),98); }   // 98: vol is hij pas als de lader dat zegt, en dan gaat ook de led uit
static void batVals(){ u.batMv=batteryMv(); u.batUsb=usbMv(); u.batFull=fullMv; u.batCalc=calcMv; u.lcd[0]=lcdSaid[0]; u.lcd[1]=lcdSaid[1]; u.lcd[2]=lcdSaid[2]; }   // gemeten zoals het is, dus zonder afvlakken
static void refresh(){
  static uint32_t slow=0,plug=0; time_t t=time(nullptr); localtime_r(&t,&u.now); u.timeOk=t>1767225600; look(); runNow(); if(!anim&&!todo&&millis()-plug>=2000){ plug=millis(); if((hostSeen()||usbPower())!=onUsb) slow=0; }   // de lader erin of eruit: de led en het scherm volgen binnen 2 s
  if(slow&&(anim||todo||millis()-slow<15000)){ u.steps=rt.steps; return; } slow=millis();
  bool was=onUsb; onUsb=usbNow(); if(onUsb&&!was&&rt.steps!=stSaved) stepsSave(); const bool busy=onUsb&&charging(); chargeLed(busy); const uint8_t b=batRead(busy); if(batSoon) slow-=13000; rt.bat=rt.bat&&!onUsb&&abs((int)rt.bat-b)<4?(rt.bat*3+b)/4:b; u.bat=rt.bat; u.charging=onUsb;
  stepsUpdate(); if(onUsb&&rt.steps>=stSaved+10) stepsSave(); u.steps=rt.steps; memcpy(u.hist,rt.hist,sizeof u.hist); u.goal=cfg.goal;
  float perDay=rt.hours>12?rt.mTotal/rt.hours*24:9; if(perDay<2.7f) perDay=2.7f; u.daysLeft=212*u.bat/100.f/perDay; u.mAhScreen=rt.mScreen; u.mAhRadio=rt.mRadio; u.mAhSleep=rt.mSleep; sunTimes();
}

// ---- Trackers --------------------------------------------------------------
static void trkMerge(){                                  // alarm: dezelfde losse tag, 30+ min, 3+ keer gezien, terwijl jij 500+ stappen liep
  const uint32_t t=nowS(),total=rt.stepRaw; auto at=[](const uint8_t* m){ int k=0; while(k<rt.trkN&&memcmp(rt.trk[k].addr,m,6)) k++; return k; };
  for(int fresh=0;fresh<2;fresh++) for(int i=0;i<seenCount;i++){ int k=at(seen[i].addr); const bool nw=k==rt.trkN; if(nw!=(fresh==1)) continue;   // eerst de bekende bijwerken, dan pas plaats maken
    if(nw&&k==12){ k=-1; for(int j=0;j<12;j++){ const Trk& x=rt.trk[j]; if(x.last<t&&(!x.ignored||t-x.last>604800)&&(k<0||x.last<rt.trk[k].last||(x.last==rt.trk[k].last&&x.n<rt.trk[k].n))) k=j; } if(k<0) continue; }   // een tag die je negeert blijft een week bekend
    Trk& x=rt.trk[k]; if(nw){ memset(&x,0,sizeof x); memcpy(x.addr,seen[i].addr,6); x.first=t; x.steps0=total; x.tag=seen[i].tag; if(k==rt.trkN) rt.trkN++; }
    if(t-x.last>120&&x.n<250) x.n++; x.last=t; x.steps1=total; u.trackRssi=seen[i].rssi; }
  rt.trkAlert=-1; for(int k=0;k<rt.trkN;k++){ Trk& x=rt.trk[k]; if(t-x.last>=3600) x.told=false; else if(!x.ignored&&x.n>=3&&x.last-x.first>=1800&&x.steps1-x.steps0>=500&&(rt.trkAlert<0||!x.told)) rt.trkAlert=k; } rt.trkShown=rt.trkAlert>=0&&rt.trk[rt.trkAlert].told;   // een die nog niet gemeld is gaat voor
}
// Is scannen nu de moeite waard? Het alarm vraagt om stappen, dus wie stilzit hoeft niet elk kwartier: alleen als er gelopen is, als een tag nog niet lang genoeg gevolgd is, en anders elk uur.
RTC_DATA_ATTR static uint32_t trkStep,trkScan;            // stappen en tijd bij de laatste hele scan
static bool trkWorth(){ const uint32_t t=nowS(); if(rt.stepRaw!=trkStep||t-trkScan>=3540) return true; for(int k=0;k<rt.trkN;k++){ const Trk& x=rt.trk[k]; if(!x.ignored&&t-x.last<3600&&(x.n<3||x.last-x.first<1800)) return true; } return false; }
static void trkUi(){ if(rt.trkAlert>=0&&nowS()-rt.trk[rt.trkAlert].last>=3600) rt.trkAlert=-1; u.trackFound=rt.trkAlert>=0; if(u.trackFound){ Trk& x=rt.trk[rt.trkAlert]; u.trackMin=(x.last-x.first)/60; strcpy(u.trackKind,tagName(x.tag)); } }

// ---- Slapen ----------------------------------------------------------------
static void castDrop(); static void webStop();
// Inslapen duurt even, en op de achtergrond meten of ophalen ook. Een korte klik op KEY1 viel dan weg, juist als je het scherm uit ziet gaan. Bij Teller vangt een interrupt hem op; cntLate neemt hem mee door de slaap.
// Een knop die ingedrukt blijft, in een tas of onder een boek, zou StickDesk meteen weer wekken, en dan is de accu in een nacht leeg. Hij doet niet mee tot hij los is; daar wordt elke STUCK_S naar gekeken.
static constexpr uint32_t STUCK_S=600; RTC_DATA_ATTR static uint8_t stuck; static bool keyLow(int pin){ const uint8_t bit=pin==PIN_KEY1?1:2; if(digitalRead(pin)){ stuck&=~bit; return false; } return !(stuck&bit); }
static volatile bool cntHit=false; static void IRAM_ATTR cntIsr(){ cntHit=true; }
static void cntWatch(){ if(rt.cnt.show) attachInterrupt(PIN_KEY1,cntIsr,FALLING); }
static void saves(bool all=true); static void cntKeep(); static void imuRedo(); static void imuFit(); static bool imuSoon=false;
static void runSave(bool off);
static void listen(){ pm1Setup(); if(cfg.keys==KEYS_GUIDE) pwrWakes(); pm1Wakes(cfg.wrist&&!nightNow()); }   // de voedingschip: pols, lader en (bij default) de aan/uit-knop trekken PIN_IRQ laag
static void deepSleep(){ cntWatch(); if(displayOn) runSave(false);
  webStop(); if(!homeHalt()){ if(displayOn) lampTo(0,0); while(!homeHalt()) delay(5); } castDrop(); radioOff(); cntKeep(); saves(); if(imuSoon) imuRedo(); imuFit(); if(displayOn){ sndOff(); M5.Mic.end(); irPower(false); lampTo(0,0); M5.Display.sleep(); M5.Display.waitDisplay(); }
  auto held1=[]{ return keyLow(PIN_KEY1)&&(!rt.cnt.show||M5.BtnA.isPressed()); }; uint32_t t0=millis(); while((held1()||keyLow(PIN_KEY2))&&millis()-t0<3000) delay(10); if(millis()-t0>=3000){ if(held1()) stuck|=1; if(keyLow(PIN_KEY2)) stuck|=2; }   // bij Teller niet op KEY1 wachten: die druk wekt meteen weer, en telt
  // Bij default blijft de herstart tot pwrWakes() uit: de chip voert een klik pas 250 ms na het loslaten uit, dus pwrAsleep() hier zou StickDesk herstarten.
  uint64_t mask=(stuck&1?0:1ULL<<PIN_KEY1)|(stuck&2?0:1ULL<<PIN_KEY2); const bool pk=cfg.keys==KEYS_GUIDE; slMv=batteryMv(); if(!pk) pwrAsleep(cfg.keys!=KEYS_CLASSIC); listen(); pm1BeforeSleep(); pinMode(PIN_IRQ,INPUT_PULLUP); delay(2); slIrq=digitalRead(PIN_IRQ); slTries=0; for(int i=0;i<6&&!digitalRead(PIN_IRQ);i++){ slTries++; pm1Wake(); pm1BeforeSleep(); delay(15); }   // een net gemaakte polsbeweging mag het wekken niet blokkeren
  if(digitalRead(PIN_IRQ)) mask|=1ULL<<PIN_IRQ; else if(pk) pwrAsleep(true);   // de lijn blijft hangen: dan maar wekken met een herstart, anders doet de aan/uit-knop niets
  slArmed=mask>>PIN_IRQ&1;
  if(rt.steps>stSaved+100) stepsSave();             // zo kost een herstart hooguit 100 stappen
  rt.cntLate=cntHit;                                 // dan meteen weer wakker, en tellen
  Serial.flush(); rt.sleepAt=nowMs(); esp_sleep_enable_timer_wakeup(rt.cntLate?1000:agSleepUs(min(agWake(plan(),nowS()),stuck?nowS()+STUCK_S:UINT32_MAX),rt.sleepAt,rt.ppm)); esp_sleep_enable_ext1_wakeup(mask,ESP_EXT1_WAKEUP_ANY_LOW); esp_deep_sleep_start();
}

// ---- Spraakmemo (IMA ADPCM, 8 kHz, 4 kB per seconde) --------------------------
static const int16_t ST[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t IX[8]={-1,-1,-1,-1,2,4,6,8}; struct Ad { int p,i; };
static int16_t adDec(Ad& a,uint8_t c){ int s=ST[a.i],d=s>>3; if(c&4) d+=s; if(c&2) d+=s>>1; if(c&1) d+=s>>2; a.p+=c&8?-d:d; a.p=constrain(a.p,-32768,32767); a.i=constrain(a.i+IX[c&7],0,88); return a.p; }
static uint8_t adEnc(Ad& a,int16_t v){ int s=ST[a.i],d=v-a.p; uint8_t c=0; if(d<0){ c=8; d=-d; } if(d>=s){ c|=4; d-=s; } if(d>=s>>1){ c|=2; d-=s>>1; } if(d>=s>>2) c|=1; adDec(a,c); return c; }
static constexpr uint32_t MEMO_MAX=300, MEMO_N=400; static uint8_t* memoBuf; static uint32_t memoLen, memoPos; static int16_t mic[3][800]; static uint8_t micIx; static Ad ad; static File memoF; static bool fsOk; RTC_DATA_ATTR static uint16_t memoLast;   // memoLast: lengte in seconden, met bit 15 als er een opname is; zo klopt het eerste beeld al voordat het bestand open is
static bool fsBegin(){ if(!fsOk) fsOk=LittleFS.begin(true); return fsOk; }
static void micOn(){ sndOff(); if(!M5.Mic.isRunning()) M5.Mic.begin(); micIx=0; }
static void memoInfo(){ u.memoMax=MEMO_MAX; u.memoHas=false; u.memoSecs=0; if(fsBegin()&&LittleFS.exists("/memo.adp")){ File f=LittleFS.open("/memo.adp","r"); u.memoHas=f.size()>200; u.memoSecs=f.size()/4000; f.close(); } memoLast=u.memoSecs|u.memoHas<<15; }
static void memoRec(){ if(!memoBuf) memoBuf=(uint8_t*)ps_malloc(MEMO_MAX*4000); if(!memoBuf||!fsBegin()){ beep(300,200); return; } memoLen=0; ad={0,0}; memset(u.memoHist,0,24); micOn(); M5.Mic.record(mic[0],MEMO_N,8000); M5.Mic.record(mic[1],MEMO_N,8000); u.memoState=1; }
static void levelPush(const int16_t* s,int n){ int m=0; for(int i=0;i<n;i++) if(abs(s[i])>m) m=abs(s[i]); memmove(u.memoHist,u.memoHist+1,23); u.memoHist[23]=m>8000?255:m*255/8000; }
static void memoStop(){
  if(u.memoState==2){ sndStop(); memoF.close(); }
  else if(u.memoState==1){ M5.Mic.end(); u.memoState=3; uiDraw(canvas,scr,u); canvas.pushSprite(0,0); File f=LittleFS.open("/memo.adp","w"); for(uint32_t o=0;o<memoLen;o+=4096) f.write(memoBuf+o,min<uint32_t>(4096,memoLen-o)); f.close(); }
  u.memoState=0; memoInfo(); dirty=true; }
static void memoPlay(){ if(!u.memoHas) return; memoF=LittleFS.open("/memo.adp","r"); ad={0,0}; memoPos=0; micIx=0; memset(u.memoHist,0,24); u.memoState=2; }
static void memoTick(){
  if(u.memoState==1&&M5.Mic.isRecording()<2){ int16_t* s=mic[micIx]; if(memoLen+MEMO_N/2<=MEMO_MAX*4000) for(uint32_t i=0;i<MEMO_N;i+=2){ uint8_t a=adEnc(ad,s[i]); memoBuf[memoLen++]=a|adEnc(ad,s[i+1])<<4; } levelPush(s,MEMO_N); M5.Mic.record(mic[(micIx+2)%3],MEMO_N,8000); micIx=(micIx+1)%3; u.memoSecs=memoLen/4000; dirty=true; if(memoLen+MEMO_N/2>MEMO_MAX*4000) memoStop(); }
  else if(u.memoState==2&&sndLeft()<2){ uint8_t b[MEMO_N/2]; int n=memoF.read(b,sizeof b); if(n<=0){ if(!sndLeft()) memoStop(); return; } int16_t* s=mic[micIx]; for(int i=0;i<n;i++){ s[2*i]=adDec(ad,b[i]&15); s[2*i+1]=adDec(ad,b[i]>>4); } levelPush(s,n*2); sndStream(s,n*2,8000); micIx=(micIx+1)%3; memoPos+=n; u.memoSecs=memoPos/4000; dirty=true; }
}
static float micRms,micPk,micAvg; static uint32_t micSec;
static void soundTick(){ static uint32_t pt=0; if(M5.Mic.isRecording()>=2) return; int16_t* s=mic[micIx]; float m=0,q=0; for(int i=0;i<800;i++) m+=s[i]; m/=800; for(int i=0;i<800;i++) q+=(s[i]-m)*(s[i]-m); micRms=sqrtf(q/800); M5.Mic.record(mic[(micIx+2)%3],800,16000); micIx=(micIx+1)%3;
  if(millis()-scrT0<600) return;                          // inschakelplop overslaan
  float d=20*log10f(micRms+1)-5; if(d<25) d=25; if(d>110) d=110; micAvg=micAvg?(micAvg*2+d)/3:d; u.db=micAvg+.5f; if(d>micPk) micPk=d; if(d>u.dbPeak||millis()-pt>20000){ u.dbPeak=d; pt=millis(); } if(millis()-micSec>1000){ micSec=millis(); memmove(u.dbHist,u.dbHist+1,19); u.dbHist[19]=micPk; micPk=0; } dirty=true; }

// ---- Schermen --------------------------------------------------------------
static uint8_t capN; static Learned cap,cap0; static bool follow; static uint32_t radioT0, gtvT0; static bool radioBusy;
static char webIp[16]; static uint32_t webT0; static enum : uint8_t { WEB_OFF, WEB_JOIN, WEB_ON } webSt;   // instellingenpagina via het eigen wifi-netwerk: uit, aan het verbinden, aan
static Screen webFrom=S_SETTINGS; static bool webEnd=false, pairDoor=false;   // webFrom: vanaf dit scherm ging het naar de telefoon, en daar kom je weer uit; webEnd: de pagina gaat uit zodra het volgende scherm stil staat; pairDoor: koppelen hoort bij een instelling en gaat daarna verder met de code
static void setVals(){ look(); const char** v=u.setVal; const struct { uint8_t set,at; } opt[]={{SET_THEME,cfg.theme},{SET_FONT,cfg.font},{SET_BG,cfg.bg},{SET_MOTION,cfg.motion},{SET_LIGHT,cfg.light},{SET_OFF,cfg.off},{SET_AUTO,cfg.autoRot},{SET_ROT,cfg.rot},{SET_WRIST,cfg.wrist},{SET_NRED,cfg.nred},{SET_NIGHT,cfg.night},{SET_SOUND,cfg.sound},{SET_STYLE,cfg.style},{SET_ALARM,cfg.alarmOn},{SET_CLOCK,cfg.h12},{SET_SYNC,cfg.sync},{SET_LANG,cfg.lang},{SET_TRACK,cfg.trackers},{SET_TV,cfg.tv},{SET_TEMP,cfg.fahr},{SET_WIND,cfg.wind},{SET_KEYS,cfg.keys},{SET_CLICK,guideKept.click},{SET_TIPS,guideKept.tips==TIPS_ON}}; for(auto& o:opt) u.setAt[o.set]=o.at;
  static char at[12],nw[12],pl[PLACE_LEN]; if(cfg.h12) sprintf(at,"%d:%02d %s",(cfg.alarmH+11)%12+1,cfg.alarmM,cfg.alarmH<12?"am":"pm"); else sprintf(at,"%02d:%02d",cfg.alarmH,cfg.alarmM); v[SET_ATIME]=at; v[SET_HOLD]=setOpt(SET_HOLD,cfg.hold); v[SET_WEB]=webSt==WEB_ON&&!webEnd?webIp:TR("uit","off","wył."); v[SET_PAIR]="start"; sprintf(nw,TR("%u van %u","%u of %u","%u z %u"),knownCount,(unsigned)MAX_KNOWN); v[SET_NETS]=nw;
  if(cfg.locSet!=LOC_OWN) strcpy(pl,TR("niet ingevuld","not set","nie podano")); else if(cfg.place[0]) strcpy(pl,cfg.place); else sprintf(pl,"%.2f, %.2f",cfg.lat,cfg.lon); v[SET_PLACE]=pl;
  u.savedCount=knownCount; u.savedHot=0; for(int i=0;i<knownCount;i++){ strcpy(u.saved[i],known[i].ssid); u.savedHot|=knownHot[i]<<i; } if(u.savedSel>knownCount) u.savedSel=knownCount; if(cfg.autoRot&&u.setSel==SET_ROT) u.setSel=SET_AUTO;
  u.trackOn=cfg.trackers; u.tvName=tvBrand(cfg.tv); u.learned=0; for(int i=0;i<5;i++) if(learned[i].n) u.learned|=1<<i; u.alarmOn=cfg.alarmOn; u.alarmH=cfg.alarmH; u.alarmM=cfg.alarmM; u.alarmDays=cfg.alarmDays; }
// Velden die StickDesk en de webpagina delen; alleen hier opsommen.
#define PAIR_FIELDS(X) X(alarmOn) X(alarmH) X(alarmM) X(alarmDays) X(goal) X(lang) X(h12) X(region) X(locSet) X(lat) X(lon) X(light) X(off) X(wrist) X(rot) X(autoRot) X(sound) X(style) X(trackers) X(sync) X(night) X(tv) X(face) X(theme) X(font) X(bg) X(motion) X(nred) X(keys) X(hold) X(fahr) X(wind) X(wxEvery) X(guardStop) X(castStay) X(hide) X(faceHide) X(pomo)
static PairCfg pairCfg(){ PairCfg c={};
#define X(f) c.f=cfg.f;
  PAIR_FIELDS(X)
#undef X
  strlcpy(c.tz,cfg.tz,sizeof c.tz); strlcpy(c.place,cfg.place,sizeof c.place); memcpy(c.slot,u.slot,sizeof c.slot); c.cnt=u.cnt; c.click=guideKept.click; c.tips=guideKept.tips==TIPS_ON; return c; }
static void radioBill(){ if(radioBusy){ account((millis()-radioT0)/1000.f,95,rt.mRadio); radioBusy=false; } }
static void radioStart(){ radioBill(); radioT0=millis(); radioBusy=true; }
// Een wijzerplaat zoals hij nu op StickDesk zou staan, voor de instellingenpagina. Beeld en bmp staan in het grote geheugen en blijven bewaard tot de pagina uit gaat.
static Cv* picCv; static uint8_t* picBmp;
static void picFree(){ delete picCv; picCv=nullptr; free(picBmp); picBmp=nullptr; }
static const uint8_t* picDraw(uint8_t face,size_t& n){
  const int w=M5.Display.width(),h=M5.Display.height(); if(!picCv||picCv->width()!=w){ picFree(); picCv=new Cv; picCv->setColorDepth(16); picCv->setPsram(true); picBmp=(uint8_t*)ps_malloc(bmpSize(w,h)); if(!picCv->createSprite(w,h)||!picBmp){ picFree(); return nullptr; } }
  static Ui v; wxUi(); v=u; v.face=face; v.ms=0; v.glide=0; uiDraw(*picCv,S_FACE,v); n=bmpSize(w,h); bmpWrite(picBmp,(const uint8_t*)picCv->getBuffer(),w,h); return picBmp; }
static void webStop(){ if(webSt==WEB_JOIN) homeHalt(); if(webSt==WEB_ON){ if(wxShare) wxDrop(); homeStop(); picFree(); } if(webSt!=WEB_OFF) account((millis()-webT0)/1000.f,95,rt.mRadio); webSt=WEB_OFF; webEnd=false; }
static bool webGone(){ return webSt!=WEB_JOIN&&homeHalt(); }   // is een afgebroken poging klaar, en de radio dus vrij? Net als castGone(): vragen, niet wachten
static bool tvSoon=false; static int8_t appSoon=-1;   // wat na de beweging nog moet, zie calm()
static void go(Screen s);
static bool webOn(){ return webSt==WEB_ON; }
static void linkSet(){ u.linkNoNet=false; strlcpy(u.linkNet,WiFi.SSID().c_str(),33); strcpy(u.linkIp,webIp); sprintf(u.linkUrl,"http://%s/settings",webIp);
  const char* at=u.webFor==SET_PLACE?"P":u.webFor==SET_HOLD?"H":u.webFor==SET_ATIME?"A":u.webFor==SET_NETS?"W":""; sprintf(u.webUrl,"HTTP://%s/%s",webIp,at); }   // alleen hoofdletters en hoogstens 25 tekens: dan is de code 21 blokjes breed in plaats van 29. De letter wijst naar de plek op de pagina, zie homeServe() in radio.cpp
static bool napping=false;                               // het scherm is uit en moet uit blijven terwijl StickDesk wakker is, zoals aan de lader: bij guide zelf uitgezet, of slapend aan de lader gelegd
static void lightUp(){ if(!dark) return; dark=napping=false; guideReset(); dirty=true; lampTo(LIGHT[cfg.light],WAKE_MS); lastTouch=millis(); }
// ---- Chromecast --------------------------------------------------------------
// Na gebruik blijft de verbinding nog CAST_MIN minuten staan, ook met het scherm uit of op een ander scherm. StickDesk slaapt dan niet, dus dat kost veel meer dan opnieuw verbinden (2 s). Tot CAST_SOON na het laatste gebruik verbindt StickDesk bij het
// wekken alvast. Beide tellen pas vanaf een gelukte verbinding op het scherm Chromecast; alvast verbinden telt niet mee.
static constexpr uint8_t CAST_MIN[CAST_STAYS]={1,3,10}; static constexpr uint32_t CAST_SOON=3600; static constexpr uint8_t CAST_BAT=15;   // s, en onder deze lading geen van beide
RTC_DATA_ATTR static uint32_t castLast; static uint32_t castT0, castUntil; static bool castOn, castPre, castLow, castEnd;   // castPre: alvast verbonden, nog niet gebruikt; castEnd: hij is aan het ophouden
static void castBill(){ if(castOn) account((millis()-castT0)/1000.f,castLow?20:95,rt.mRadio); castT0=millis(); }   // 20 mA zuinig verbonden is een schatting
static void castDrop(){ wxDrop(); if(!castOn) return; castStop(); castBill(); castOn=castPre=castLow=castEnd=false; }
// Ophouden kan seconden duren: zoeken naar wifi en een beveiligde verbinding opzetten zijn niet af te breken. Wachten zou de lus stilzetten, en dan doet geen knop iets. Deze vraagt het alleen, net als wxGone(); true: klaar.
static bool castGone(){ if(!castOn) return true; castEnd=true; if(!castHalt()) return false; castDrop(); return true; }
static void castBegin(bool pre){ castDrop(); castOn=true; castPre=pre; castT0=millis(); castUntil=castT0+60000; castStart(pre); castTick(u); }
static void castUse(){ castPre=false; castUntil=millis()+CAST_MIN[cfg.castStay]*60000; castLast=nowS(); }
static bool castKeep(){ return castOn&&!castEnd&&!castPre&&u.castState==CS_ON&&u.bat>=CAST_BAT&&(int32_t)(castUntil-millis())>0; }
static void castPoll(uint32_t t){
  if(!castOn) return; if(castEnd){ castGone(); return; } const bool see=scr==S_CAST; const uint8_t old=u.castState; if(castTick(u)&&see) dirty=true; if(see&&!dark&&old!=u.castState) lastTouch=t;
  if(u.castState>=CS_NOWIFI){ if(!see){ if(castPre) castLast=0; castDrop(); return; } if(castPre){ castBegin(false); return; } }   // alvast verbinden mislukt: niet blijven proberen, en op het scherm zelf nu gewoon zoeken
  if(see&&u.castState==CS_ON&&(castPre||old!=CS_ON)) castUse(); if(!see&&(int32_t)(t-castUntil)>=0){ castGone(); return; }
  bool rest=dark||!see,low=rest&&u.castState==CS_ON; castRest(rest); if(low!=castLow){ castBill(); castLow=low; } }
// ---- Pomodoro ----------------------------------------------------------------
// Na het werk begint de pauze vanzelf; na de pauze wacht StickDesk op KEY1. Bewaard in flash, want een klik op de aan/uit-knop herstart een slapend StickDesk.
static uint32_t pomoDur(bool brk){ return 60u*(brk?cfg.pomo.brk:cfg.pomo.work)[cfg.pomoSel]; }
static void pomoSave(){ Preferences p; p.begin("watch",false); p.putBytes("pomo",&rt.pomo,sizeof rt.pomo); p.putUInt("t",nowS()); p.end(); }
static void pomoLoad(){ Preferences p; p.begin("watch",true); if(p.getBytesLength("pomo")==sizeof rt.pomo) p.getBytes("pomo",&rt.pomo,sizeof rt.pomo); p.end(); downAge(rt.pomo,nowS()); rt.pomoShow=rt.pomo.run; }
static void pomoUi(){ const Down& q=rt.pomo; u.pomo=cfg.pomo; u.pomoSel=cfg.pomoSel; u.pomoRun=q.run; u.pomoBrk=q.brk; u.pomoTotal=q.run||q.left?q.total:pomoDur(q.brk); u.pomoLeft=downLeft(q,nowS(),u.pomoTotal); }
static void pomoStop(){ if(downStop(rt.pomo,nowS())) pomoSave(); }
static void pomoStart(){ if(downStart(rt.pomo,nowS(),pomoDur(rt.pomo.brk))) pomoSave(); }
static void pomoNext(int dir=1){ cfg.pomoSel=(cfg.pomoSel+dir+POMO_SETS)%POMO_SETS; cfgSoon=true; downReset(rt.pomo); pomoSave(); }
static void pomoDue(uint32_t t){ Down& q=rt.pomo; while(q.run&&t>=q.end){ if(q.brk) downReset(q); else { q.brk=true; q.left=q.total=pomoDur(true); q.end+=q.total; } } pomoSave(); }
// Een klik op de aan/uit-knop herstart een slapend StickDesk. Bij guide is die knop ook hoe je hem laat slapen, dus daar gaan Timer en Stopwatch mee in flash. RunKept ligt vast: hij wordt als geheel bewaard.
struct RunKept { int64_t swBase; uint32_t timerEnd,timerTotal,timerLeft,swMs,laps[3],lapFrom; uint8_t timerRun,swRun,lapCount,ver,pad[4]; }; RTC_DATA_ATTR static RunKept runKept;
static void runSave(bool off=false){ RunKept k={}; k.ver=1; if(!off&&cfg.keys==KEYS_GUIDE&&(rt.timer.run||rt.timer.left||rt.swRun||rt.swMs)) k={rt.swBase,rt.timer.end,rt.timer.total,rt.timer.left,rt.swMs,{rt.laps[0],rt.laps[1],rt.laps[2]},rt.lapFrom,rt.timer.run,rt.swRun,rt.lapCount,1,{}};
  if(!memcmp(&k,&runKept,sizeof k)||(!runKept.ver&&!k.timerTotal&&!k.swRun&&!k.swMs)) return; runKept=k; Preferences p; p.begin("watch",false); p.putBytes("run",&k,sizeof k); p.putUInt("t",nowS()); p.end(); }
static void runLoad(){ RunKept k={}; Preferences p; p.begin("watch",true); if(p.getBytesLength("run")==sizeof k) p.getBytes("run",&k,sizeof k); p.end(); if(k.ver!=1) return; runKept=k; if(cfg.keys!=KEYS_GUIDE) return; const uint32_t t=nowS();
  rt.timer={k.timerEnd,k.timerLeft<k.timerTotal||k.timerRun?k.timerLeft:0,k.timerTotal,(bool)k.timerRun,false}; downAge(rt.timer,t);   // tot en met 1.6.0 stond left bij een nieuwe timer op de hele tijd
  rt.swBase=k.swBase; rt.swMs=k.swMs; rt.swRun=k.swRun&&nowMs()>=k.swBase; memcpy(rt.laps,k.laps,sizeof rt.laps); rt.lapFrom=k.lapFrom; rt.lapCount=k.lapCount; }
// Dobbelen: 8 willekeurige beelden, elk 12 ms langer dan het vorige, en dan de worp. De munt draait in dezelfde tijd drie keer rond.
static uint32_t diceT0; static bool diceRun; static int diceStep;
static uint8_t diceRnd(){ return 1+esp_random()%(rt.dice==DICE_COIN?2:rt.dice==DICE_100?100:6); }
static void diceUi(){ rt.dice%=DICE_MODES; auto& v=rt.diceVal[rt.dice]; if(!v[0]){ v[0]=rt.dice==DICE_100?100:rt.dice==DICE_COIN?1:5; v[1]=5; } u.dice=rt.dice; memcpy(u.diceVal,v,2); u.diceTurn=1; u.diceLit=diceRun=false; dirty=true; }
static void diceNext(int dir=1){ rt.dice=(rt.dice+dir+DICE_MODES)%DICE_MODES; diceUi(); }
static void diceRoll(){ if(diceRun) return; for(auto& v:rt.diceVal[rt.dice]) v=diceRnd(); diceRun=true; diceStep=-1; diceT0=millis(); u.diceLit=false; }
static void diceTick(uint32_t t){ if(!diceRun) return; static const int N=8,END=816; int ms=t-diceT0; if(ms>=END){ diceUi(); u.diceLit=true; return; }   // 816 = 8 x 60 + 12 x (0+1+..+7)
  if(rt.dice==DICE_COIN){ memcpy(u.diceVal,rt.diceVal[rt.dice],2); u.diceTurn=cosf((1-(float)ms/END)*6*(float)M_PI); dirty=true; return; }
  int s=0; for(int e=60;s<N-1&&ms>=e;) e+=60+12*++s; if(s!=diceStep){ diceStep=s; for(auto& v:u.diceVal) v=diceRnd(); dirty=true; } }
// ---- Teller ------------------------------------------------------------------
// Keuze 0 telt gewoon door, 1 t/m CNT_SETS tellen herhalingen in sets. Alles volgt uit het aantal klikken n. reps en sets liggen vast vanaf de eerste klik: wie ze onderweg in de browser wijzigt, maakt zijn reeks eerst af.
// was: de stand voor het wissen of opnieuw beginnen, zodat KEY2 bij launcher ook dat terugdraait. show: Teller staat op het scherm, dus daar komt StickDesk na het wekken terug.
// Bewaard in flash, los van cfg: een klik op de aan/uit-knop herstart StickDesk, en oudere versies houden zo hun instellingen.
RTC_DATA_ATTR static decltype(rt.cnt) cntKept; static constexpr uint32_t CNT_STAY=120000;   // cntKept: wat er in flash staat; CNT_STAY: zo lang blijft het scherm aan, want tussen twee klikken zit een oefening
static void cntKeep(){ if(!memcmp(&cntKept,&rt.cnt,sizeof cntKept)) return; cntKept=rt.cnt; Preferences p; p.begin("watch",false); p.putBytes("cntn",&rt.cnt,sizeof rt.cnt); p.end(); }
static bool cntFits(const Count& c){ for(int i=0;i<CNT_SETS;i++) if(c.reps[i]<1||c.reps[i]>CNT_REPS||c.sets[i]<1||c.sets[i]>CNT_ROUNDS) return false; return true; }
static void cntSetsSave(){ Preferences p; p.begin("watch",false); p.putBytes("cnt",&u.cnt,sizeof u.cnt); p.end(); }
static void cntSetsLoad(){ static const Count STD={{10,12,5},{3,4,5}}; Preferences p; p.begin("watch",true); if(p.getBytesLength("cnt")!=sizeof u.cnt||p.getBytes("cnt",&u.cnt,sizeof u.cnt)!=sizeof u.cnt||!cntFits(u.cnt)) u.cnt=STD; p.end(); }
static uint32_t cntAll(){ return rt.cnt.sel?rt.cnt.reps*rt.cnt.sets:CNT_MAX; }
static void cntLoad(){ auto& q=rt.cnt; Preferences p; p.begin("watch",true); if(p.getBytesLength("cntn")==sizeof q) p.getBytes("cntn",&q,sizeof q); p.end(); cntKept=q; if(q.sel>CNT_SETS||q.n>cntAll()||q.was>cntAll()){ q.n=q.was=0; q.sel=0; } }
static void cntUi(){ auto& q=rt.cnt; const bool own=q.n&&q.sel; u.cntN=q.n; u.cntSel=q.sel; u.cntReps=own?q.reps:q.sel?u.cnt.reps[q.sel-1]:0; u.cntSets=own?q.sets:q.sel?u.cnt.sets[q.sel-1]:0; dirty=true; }
static void cntClick(){ auto& q=rt.cnt; const bool again=q.n&&q.sel&&q.n>=cntAll(); sndPlay({}); q.was=0;   // {}: piepen die nog moesten komen vervallen
  if(!q.n||again){ const uint32_t old=again?q.n:0; if(q.sel){ q.reps=u.cnt.reps[q.sel-1]; q.sets=u.cnt.sets[q.sel-1]; } if(old==cntAll()) q.was=old; q.n=0; }   // een nieuwe reeks, met de voorkeuze zoals die nu is
  if(q.n<cntAll()) q.n++; if(q.sel&&q.n%q.reps==0){ if(q.n<cntAll()) sndPlay({{2200,130}}); else sndPlay({{2200,130},{0,90},{2200,130},{0,90},{2200,130}}); } else if(q.sel&&(q.n+1)%q.reps==0) sndWarm(); cntUi(); }   // een set vol: een piep; alles klaar: drie. Een voor het einde van de set gaat de speaker vast aan
static void cntHold(){ auto& q=rt.cnt; sndPlay({}); if(q.n){ q.was=q.n; q.n=0; } else { q.was=0; q.sel=(q.sel+1)%(CNT_SETS+1); } cntUi(); }   // eerst wissen, en op nul de volgende keuze
static void cntUndo(){ auto& q=rt.cnt; sndPlay({}); if(q.n<=1&&q.was){ q.n=q.was; q.was=0; } else if(q.n) q.n--; cntUi(); }
static void cntTap(){ if(scr==S_COUNT){ lastTouch=millis(); cntClick(); } }
static void wxLoad(){ const bool on=castOn&&u.castState==CS_ON; if(!wxCan()||wxRun) return; if(castOn&&!on) castDrop(); wxBegin(on||webSt==WEB_ON?WX_LENT:WX_OWN); wxUi(); dirty=true; }   // op verzoek; met een Chromecast of de webpagina is er al verbinding
static void wxAsk(){ wxLoad(); u.wxMark=wxRun?WXM_BUSY:WXM_FAIL; wxMarkT=millis(); dirty=true; }   // met KEY1: de hond laat zien hoe het gaat, ook als er al een ophaalronde liep
// Eerst tekenen, dan werken. go() zet alleen klaar wat er te zien is. Radio, microfoon, infrarood en opslag kosten tijd en komen in settle(), zodra het nieuwe scherm stil staat. Tot dan loopt de apparatuur van het vorige scherm door.
static Screen work=S_FACE; RTC_DATA_ATTR static bool gtvNew;   // work: voor dit scherm staat de apparatuur aan; gtvNew: er was nog geen tv gekoppeld
static void leave(){
  switch(work){ case S_CAST: if(castOn&&u.castState>=CS_ON&&!castKeep()) castDrop(); break;   /* nog aan het verbinden: dat loopt door tot castUntil, dan staat het klaar bij terugkomen */
    case S_GTV: case S_WIFI: case S_CHAN: case S_GUARD: case S_BLE: case S_TRACK: case S_WDETAIL: radioOff(); break; case S_REMOTE: irPower(false); break; case S_LEARN: irLearnStop(); break; case S_MEMO: case S_SOUND: M5.Mic.end(); break; case S_PAIR: pairStop(); picFree(); break; default: break; }
  if(webEnd){ webStop(); setVals(); dirty=true; } radioBill(); work=S_FACE; todo=false; }
static void go(Screen s){
  if(scr==S_MEMO&&u.memoState) memoStop(); const Screen from=scr; scr=s; rt.cnt.show=s==S_COUNT||(rt.cnt.show&&s==S_ALARM); todo=dirty=true; follow=u.busy=false; if(s!=S_ALARM&&from!=S_ALARM) pairDoor=false; lastTouch=scrT0=millis();
  if(from==S_WEB&&s!=S_WEB&&s!=S_ALARM){ if(webSt==WEB_JOIN) webStop(); else if(webSt==WEB_ON&&(u.webState==WEB_CODE||u.webState==WEB_HELP)) webEnd=true; }   // weg voordat er een telefoon was: verbinden stopt meteen, en de pagina gaat uit. Een wekker telt niet als weggaan: daarna gaat het verder
  setVals();
  switch(s){
    case S_MENU: if(u.hide>>u.menu&1) u.menu=menuStep(u.hide,u.menu,1); break;
    case S_WIFI: if(from!=S_WDETAIL){ u.sel=0; u.netCount=0; u.busy=true; } break;
    case S_CHAN: u.busy=true; u.chanBest=0; memset(u.chanLoad,0,13); memset(u.chanAps,0,13); break;
    case S_GTV: u.gtvState=gtvNew?0:1; u.gtvFlash=0; u.gtvSlow=false; break;
    case S_CAST: u.castFlash=0; if(castOn&&u.castState>=CS_NOWIFI) castEnd=true; if(!castOn||castEnd||u.castState>=CS_NOWIFI){ u.castFn=0; u.castState=CS_WIFI; } break;
    case S_WDETAIL: u.pmf=-1; u.busy=u.nets[u.sel].auth>=2; break;
    case S_GUARD: u.guardStop=false; memset(u.guardHist,0,sizeof u.guardHist); u.guardRate=0; u.guardTotal=0; u.guardAlert=false; u.guardTarget[0]=0; u.guardSecs=0; u.guardCh=1; break;
    case S_BLE: u.sel=0; u.devCount=0; u.busy=true; break;
    case S_TRACK: u.trackRssi=0; trkUi(); break;
    case S_LEARN: capN=0; u.rawLen=0; u.learnState=0; break;
    case S_SOUND: u.db=u.dbPeak=0; micPk=micAvg=0; micSec=millis(); memset(u.dbHist,0,20); break;
    case S_MEMO: u.memoState=0; u.memoMax=MEMO_MAX; u.memoHas=memoLast>>15; u.memoSecs=memoLast&0x7FFF; break;
    case S_BATT: u.batPage=0; break;
    case S_POMO: pomoUi(); break;
    case S_DICE: diceUi(); break;
    case S_COUNT: sndPlay({}); cntUi(); break;
    case S_WEATHER: u.wxPage=WXP_MAIN; if(!wxUi()&&wxCan()) u.wxState=WXS_WAIT; break;
    case S_PAIR: if(from!=S_ALARM) u.pairState=PS_SCAN; break;
    case S_WEB: if(webSt==WEB_OFF&&u.webState!=WEB_NONE) u.webState=WEB_CONN; break;   // de pagina ging uit tijdens een wekker: opnieuw verbinden, niet een dode code laten zien
    default: break; }
}
static void settle(){                                    // het vorige scherm loslaten en het nieuwe laten beginnen
  if(!todo) return; const Screen s=scr;
  switch(s){ case S_WIFI: case S_WDETAIL: case S_GUARD: case S_CHAN: case S_BLE: case S_TRACK: case S_GTV: case S_PAIR: { const bool a=castGone(),b=wxGone(),d=webGone(); if(!a||!b||!d) return; break; }   // de radio is nog bezet: de volgende lus weer kijken
    case S_WEB: if(webSt==WEB_OFF&&u.webState==WEB_CONN){ const bool a=castGone(),b=wxGone(),d=webGone(); if(!a||!b||!d) return; } break;
    case S_CAST: if(!webGone()||(castEnd&&!castGone())) return; if(!castOn&&!wxGone()) return; break; case S_WEATHER: if(!webGone()||(wxEnd&&!wxGone())) return; if(castOn&&(castEnd||u.castState!=CS_ON)&&!castGone()) return; break; default: break; }
  todo=false; if(work==S_PAIR&&(s==S_ALARM||s==S_PAIR)) return; if(!((work==S_WIFI||work==S_WDETAIL)&&(s==S_WDETAIL||(s==S_WIFI&&!u.busy)))) leave(); work=s;   // tussen de lijst en een netwerk blijft de scan staan
  switch(s){ case S_WIFI: case S_WDETAIL: case S_GUARD: case S_CHAN: case S_BLE: case S_TRACK: case S_GTV: case S_PAIR: castDrop(); [[fallthrough]]; case S_CAST: if(webSt!=WEB_OFF){ webStop(); setVals(); } break; default: break; }   // deze schermen hebben de radio zelf nodig
  switch(s){
    case S_WIFI: if(u.busy){ radioStart(); wifiScanStart(); } break;
    case S_CHAN: radioStart(); chanStart(); break;
    case S_GTV: gtvT0=millis(); radioStart(); gtvStart(u); gtvTick(u); gtvNew=!u.gtvState; dirty=true; break;
    case S_CAST: if(!castOn) castBegin(false); else if(u.castState==CS_ON) castUse(); dirty=true; break;
    case S_GUARD: radioStart(); guardStart(); break;
    case S_BLE: radioStart(); bleStart(5000,true); break;
    case S_REMOTE: irPower(true); break;
    case S_LEARN: irLearnStart(); break;
    case S_SOUND: micOn(); M5.Mic.record(mic[0],800,16000); M5.Mic.record(mic[1],800,16000); scrT0=millis(); break;
    case S_MEMO: memoInfo(); dirty=true; break;
    case S_WEATHER: if(!wxUi()||(!nightNow()&&nowS()-wx.at>=wxSecs())) wxLoad(); dirty=true; break;
    case S_WEB: if(webSt==WEB_OFF&&u.webState==WEB_CONN){ castDrop(); webT0=millis(); webSt=WEB_JOIN; homeAsk(); } break;
    case S_PAIR: radioStart(); pairStart(u,pairCfg()); lastTouch=millis(); dirty=true; break;
    default: break; }
}
// ---- Naar de telefoon (S_WEB) ------------------------------------------------------------------
// Wat alleen op de webpagina kan, begint bij de instelling zelf: verbinden, een code die naar de goede plek op de pagina wijst, en daarna staat er wat er bewaard is. Is er geen bekend netwerk, dan eerst koppelen.
// Elke stap is te verlaten zonder dat er iets verandert, ook midden in het verbinden; dan ben je terug waar je begon en is de radio uit.
static void webTo(uint8_t state){ u.webState=state; lastTouch=millis(); dirty=true; }
static void webPair(){ go(S_PAIR); pairDoor=true; }
static void webOpen(int set,Screen from){ webFrom=from; u.webFor=set; u.webLost=webEnd=false; if(webSt!=WEB_ON&&!knownCount){ webPair(); return; } u.webState=webSt==WEB_ON?WEB_CODE:WEB_CONN; if(webSt==WEB_ON){ linkSet(); homeOpened(); homeAdded(u.webNew); } go(S_WEB); }   // wat de telefoon eerder deed telt niet voor deze code
static void webSaved(int set){ if(scr!=S_WEB||webSt!=WEB_ON) return; u.webLast=set; webTo(WEB_SAVED); }
static bool webSeen(){ return u.webState>=WEB_HERE; }      // de telefoon heeft de pagina
static void webKey(int k){ const uint8_t s=u.webState;
  if(k==1){ if(s==WEB_CODE) webTo(WEB_HELP); else if(s==WEB_HELP||s==WEB_NONE) webPair(); else if(webSeen()){ webEnd=webSt==WEB_ON; go(webFrom); } return; }   // tijdens het verbinden is er alleen stoppen
  if(s==WEB_HELP){ webTo(WEB_CODE); return; } const bool next=webSeen()&&webFrom==S_SETTINGS; go(webFrom); if(next) u.setSel=setStep(u.setSel,1,cfg.autoRot); }   // met de pagina op je telefoon blijft hij aan als je verder bladert
static void webStep(uint32_t t){ if(webSt==WEB_ON){ if(homeAdded(u.webNew)) webSaved(SET_NETS); else if(homeOpened()&&!webSeen()) webTo(WEB_HERE); return; }
  if(u.webState!=WEB_CONN) return; if(moving()&&t-lastDraw>=80) dirty=true; if(webSt!=WEB_JOIN) return; const uint8_t r=homePoll(webIp); if(r==HOME_BUSY) return;
  if(r==HOME_OK){ webSt=WEB_ON; linkSet(); webTo(WEB_CODE); } else { webStop(); webTo(WEB_NONE); } setVals(); }
static Screen alarmBack=S_FACE;                          // waar StickDesk na de melding heen gaat
// De Wifi-wacht houdt de radio en StickDesk wakker en maakt een volle accu in 2,5 uur leeg. Na hoe lang zonder druk of melding hij stopt, kies je op de instellingenpagina; 0 is nooit. Aan de lader telt niet mee.
static constexpr uint8_t GUARD_MIN[GUARD_STOPS]={0,30,60,120}; RTC_DATA_ATTR static bool guardDone=false; static uint32_t usbT; static bool guarding(){ return scr==S_GUARD&&!u.guardStop; }   // guardDone: gestopt, en dat moet nog op het scherm
static void alarmNow(const char* t,Screen back=S_FACE){ lightUp(); alarmBack=scr==S_COUNT||scr==S_WEB||guarding()||scr==S_PAIR?scr:back; runSave(false); go(S_ALARM); u.alarmText=t; u.alarmApp=back==S_POMO?MENU_POMO:MENU_TIMER; }   // wie aan het tellen, met de telefoon bezig of op wacht is, gaat daarna verder
static void sendIr(){ bool ok; if(learned[u.fn].n){ ok=true; for(int i=0;i<3;i++){ if(i) delay(46); ok=irSendRaw(learned[u.fn].us,learned[u.fn].n)&&ok; } } else ok=irSendKey(cfg.tv,u.fn); u.irFlash=ok?6:0; }
RTC_DATA_ATTR static uint8_t imuRot;                    // voor deze stand is de sensor ingesteld
static void imuInit(){ rt.imuOk=imuSetup(cfg.wrist,cfg.rot); imuRot=cfg.rot; for(auto& x:rt.trk){ x.steps0-=rt.stepRaw; x.steps1-=rt.stepRaw; } rt.stepRaw=0; }   // de teller begint opnieuw; de trackers tellen door, anders volgt er vals alarm
static void imuRedo(){ imuSoon=false; if(!rt.imuOk){ stepsUpdate(); imuInit(); } }
// Autom. draaien. Bij het draaien meteen op volle snelheid, want het eerste beeld is het zwaarst; de lus zet dat na de beweging weer terug. De sensor opnieuw instellen duurt even en is alleen voor Optillen wekt nodig, dus dat wacht tot het scherm uitgaat, zie imuFit().
static void imuFit(){ if(cfg.wrist&&imuRot!=cfg.rot){ rt.imuOk=false; imuRedo(); } }
static void autoTurn(uint32_t t){ enum { EVERY=50, TIMES=5 }; static uint32_t p; static uint8_t want,n; if(!cfg.autoRot){ n=0; return; } if(t-p<EVERY) return; p=t;   // een kwart seconde dezelfde stand, dan draait het beeld
  const uint8_t r=imuTurn(cfg.rot); if(r!=want){ want=r; n=0; } if(r==cfg.rot){ n=0; return; } if(++n<TIMES) return; n=0; cpuFast(FAST_DRAW,true); cfg.rot=r; turn(); cfgSoon=true; setVals(); dirty=true; }
static void keysPower(){ pwrAwake(cfg.keys!=KEYS_CLASSIC); }   // bij "classic" doet de voedingschip zelf wat de aan/uit-knop doet
static bool wxRedo=false;   // zodra de vorige ronde weg is het weer opnieuw ophalen, zie webTick()
static void pairApply(const PairCfg& c){                   // instellingen van de webpagina overnemen
  const bool had=wxFace(); uint8_t was[SET_COUNT]; memcpy(was,u.setAt,sizeof was); int hit=-1; auto saw=[&](int set,bool yes){ if(yes&&(hit<0||set==u.webFor)) hit=set; };   // hit: wat er veranderde, liefst de instelling waar het om begon
  saw(SET_ATIME,c.alarmH!=cfg.alarmH||c.alarmM!=cfg.alarmM||c.alarmDays!=cfg.alarmDays); saw(SET_HOLD,c.hold!=cfg.hold); saw(SET_PLACE,c.lat!=cfg.lat||c.lon!=cfg.lon||strcmp(c.place,cfg.place));
  bool place=c.lat!=cfg.lat||c.lon!=cfg.lon||c.locSet!=cfg.locSet,every=c.wxEvery!=cfg.wxEvery,rot=c.rot!=cfg.rot,imu=(rot&&!cfg.autoRot)||c.wrist!=cfg.wrist,snd=c.sound!=cfg.sound,style=c.style!=cfg.style,keys=c.keys!=cfg.keys; if(c.theme!=cfg.theme&&redNow()) redPause=true; if(c.nred!=cfg.nred) redPause=false;
#define X(f) cfg.f=c.f;
  PAIR_FIELDS(X)
#undef X
  strlcpy(cfg.tz,c.tz,sizeof cfg.tz); strlcpy(cfg.place,c.place,sizeof cfg.place); u.face=cfg.face; if(rot) turn(); if(imu) rt.imuOk=false; if(keys){ keysPower(); guideSwitch(); } if(style) hear=true; if(snd&&scr!=S_MEMO&&scr!=S_SOUND) beep(1800,60);   // niet door een opname heen
  if(memcmp(u.slot,c.slot,sizeof u.slot)){ memcpy(u.slot,c.slot,sizeof u.slot); slotsSave(); } if(memcmp(&u.cnt,&c.cnt,sizeof u.cnt)){ u.cnt=c.cnt; cntSetsSave(); if(scr==S_COUNT) cntUi(); }
  guideKept.click=c.click; if(c.tips!=(guideKept.tips==TIPS_ON)) tipsSet(c.tips);
  if(place){ wxGone(); wx.at=0; wxBad=0; } if(place||every) wxNext=wx.at?wx.at+wxSecs():0;
  if(webSt==WEB_ON&&(!had||place)&&wxFace()&&(!wx.at||nowS()>=wx.at+wxSecs())) wxRedo=true;   // het weer net op de wijzerplaat gezet: meteen ophalen, de verbinding is er toch
  cfgApply(); if(u.menu<MENU_COUNT-1&&u.hide>>u.menu&1) u.menu=menuStep(u.hide,u.menu,1); imuRedo(); cfgSave(); setVals(); dirty=true; for(int i=0;i<SET_COUNT;i++) saw(i,was[i]!=u.setAt[i]); if(hit>=0) webSaved(hit); }
static void saves(bool all){ if(scr!=S_COUNT||millis()-lastTouch>2000) cntKeep(); if(cfgSoon) cfgSave(); guideSave(all); if(appSoon<0) return; Preferences p; p.begin("watch",false); p.putUChar("app",appSoon); p.end(); appSoon=-1; }
static void calm(){ settle(); if(tvSoon){ tvSoon=false; irPower(true); irSendKey(cfg.tv,0); if(scr!=S_REMOTE) irPower(false); } if(imuSoon) imuRedo(); static uint32_t kept=0; const uint32_t t=millis(); const bool rest=t-lastTouch>3000&&t-kept>5000; if(rest) kept=t; saves(rest); }   // het scherm staat stil: nu alles wat even duurt; hoe ver een label geleerd is loopt steeds op, dus dat gaat pas mee na 3 s rust, hoogstens elke 5 s. Niet pas bij het slapen: aan de kabel slaapt StickDesk niet, en flashen is een herstart
static void setChange(){ const int set=u.setSel; auto step=[&](uint8_t& v){ v=setAfter(set,v); };
  switch(set){ case SET_THEME: nextTheme(); break; case SET_FONT: step(cfg.font); break; case SET_BG: step(cfg.bg); break; case SET_MOTION: step(cfg.motion); break; case SET_NRED: cfg.nred^=1; redPause=false; break;
    case SET_LIGHT: step(cfg.light); break; case SET_OFF: step(cfg.off); break; case SET_WRIST: step(cfg.wrist); rt.imuOk=false; imuSoon=true; break; case SET_AUTO: cfg.autoRot^=1; break; case SET_ROT: if(cfg.autoRot) return; step(cfg.rot); turn(); rt.imuOk=false; imuSoon=true; break;
    case SET_SOUND: step(cfg.sound); beep(1800,60); break; case SET_STYLE: step(cfg.style); hear=true; break; case SET_ALARM: cfg.alarmOn^=1; break; case SET_TRACK: cfg.trackers^=1; break; case SET_SYNC: cfg.sync^=1; break; case SET_NIGHT: cfg.night^=1; break; case SET_TV: step(cfg.tv); tvSoon=true; break; /* stuurt meteen aan/uit, zodat je merkt welk merk past */
    case SET_CLOCK: cfg.h12^=1; break; case SET_TEMP: cfg.fahr^=1; break; case SET_WIND: step(cfg.wind); break; case SET_LANG: step(cfg.lang); break; case SET_KEYS: step(cfg.keys); keysPower(); armed=false; /* bij launcher is KEY1 nu nog ingedrukt: loslaten is geen druk voor de nieuwe set */ guideSwitch(); break;
    case SET_CLICK: guideKept.click^=1; if(guideKept.click&&!cfg.sound) cfg.sound=1; break; case SET_TIPS: tipsSet(guideKept.tips!=TIPS_ON); break;
    case SET_ATIME: case SET_HOLD: case SET_PLACE: case SET_WEB: webOpen(set,S_SETTINGS); return; case SET_PAIR: go(S_PAIR); return; case SET_NETS: u.savedSel=0; go(S_NETS); return; }
  cfgApply(); cfgSoon=true; setVals(); }
static uint32_t swNow(){ return rt.swMs+(rt.swRun?(uint32_t)max<int64_t>(0,nowMs()-rt.swBase):0); }
static void swPress(bool lap,uint32_t late);              // late: zo lang geleden ging de knop echt omlaag
static void lapAdd(){ uint32_t m=swNow(); rt.laps[2]=rt.laps[1]; rt.laps[1]=rt.laps[0]; rt.laps[0]=m-rt.lapFrom; rt.lapFrom=m; if(rt.lapCount<99) rt.lapCount++; }
static void timerStep(int dir){ static const uint16_t p[]={60,120,180,240,300,600,900,1800,2700,3600,5400}; enum { N=sizeof p/sizeof *p }; int i; if(dir>0){ i=0; while(i<N&&p[i]<=timerFull()) i++; } else { i=N-1; while(i>=0&&p[i]>=timerFull()) i--; } downReset(rt.timer); rt.timer.total=p[(i+N)%N]; }
static void learnStep(int dir){ u.learnFn=(u.learnFn+dir+5)%5; capN=0; u.learnState=0; u.rawLen=0; }

static void back(){ switch(scr){ case S_FACE: break; case S_MENU: go(S_FACE); break; case S_WDETAIL: go(S_WIFI); break; case S_LEARN: go(S_REMOTE); break; case S_PAIR: go(pairDoor?webFrom:S_SETTINGS); break; case S_NETS: go(S_SETTINGS); break; case S_WEB: if(u.webState==WEB_HELP) webTo(WEB_CODE); else go(webFrom); break; case S_FORGET: go(S_NETS); break; default: go(S_MENU); } }
static void powerOff(){                                  // aan/uit-knop vastgehouden
  if(u.memoState) memoStop(); leave(); rt.cnt.show=false; cntKeep(); runSave(true); saves(); castDrop(); webStop(); scr=S_FACE; if(rt.pomo.run) pomoStop(); stepsUpdate(); stepsSave(); dark=dim=false; lampTo(LIGHT[cfg.light],0);
  strcpy(u.msg1,TR("Uitschakelen","Turning off","Wyłączanie")); strcpy(u.msg2,TR("laat de knop los","release the button","puść przycisk")); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0);
  pwrOff(); deepSleep(); }                               // komt hier alleen als de voedingschip niet luisterde
static const Screen APPS[]={S_WIFI,S_GUARD,S_CHAN,S_BLE,S_TRACK,S_GTV,S_CAST,S_REMOTE,S_SOUND,S_MEMO,S_WEATHER,S_STEPS,S_STOPW,S_TIMER,S_POMO,S_COUNT,S_DICE,S_BATT,S_SETTINGS};   // in de volgorde van het menu
static_assert(sizeof APPS/sizeof *APPS==MENU_COUNT,"APPS klopt niet met het menu");
// De koppeling is gelukt: de instellingenpagina staat vanaf nu op het adres in het gekozen netwerk.
static void linkUp(uint32_t max){ pairHome(max); strcpy(webIp,u.linkIp); webSt=WEB_ON; webT0=millis(); }
static void pairDone(Screen to){ if(!pairDoor){ linkUp(30000); go(to); return; } linkUp(300000); u.webLost=false; if(u.webFor==SET_NETS){ strcpy(u.webNew,u.linkNet); u.webLast=SET_NETS; u.webState=WEB_SAVED; } else { linkSet(); u.webState=WEB_CODE; } go(S_WEB); }   // begon het bij een instelling, dan door met de code daarvoor; ging het om een netwerk, dan is dat hiermee bewaard
static void openApp(){                                   // het menu begint hierna weer bij deze app, ook na slaap of uit
  appSoon=u.menu; go(APPS[u.menu]); }
static void shortcut(){ u.menu=cfg.hold-1; openApp(); }   // lang KEY2 op de klok, in elke knoppenset
// Knoppenset launcher, zoals bmorcelli/Launcher op de StickS3: KEY1 = volgende, lang KEY1 = kiezen, KEY2 = vorige, lang KEY2 = een scherm terug.
// Valt er op een scherm niets te bladeren, dan doet kort KEY1 hetzelfde als lang, en is KEY2 de tweede actie. Kiezen gaat via key(), met de toets die in "classic"
// hetzelfde doet, zodat elke actie maar een keer bestaat. false: niets meer te doen.
static int turnBy(int i,int n,int dir){ return (i+dir+n)%n; }
static void batTurn(){ u.batPage^=1; if(u.batPage) batVals(); }
static bool launcherKey(int& k,bool& lng){
  if(k==2&&lng){ back(); return false; }                  // terug; op de klok is dat er niet, daar zit de sneltoets
  const bool pick=k==1&&lng; const int dir=k==2?-1:1; u.rev=k==2; auto as=[&](bool l){ k=1; lng=l; return true; };
  switch(scr){
    case S_FACE: if(pick) return as(false); cfg.face=faceStep(cfg.faceHide,cfg.face,dir); u.face=cfg.face; cfgSoon=true; return false;
    case S_MENU: if(pick) return as(false); u.menu=menuStep(u.hide,u.menu,dir); return false;
    case S_SETTINGS: if(pick) return as(false); u.setSel=setStep(u.setSel,dir,cfg.autoRot); return false;
    case S_WIFI: if(u.netCount){ if(pick) return as(true); u.sel=turnBy(u.sel,u.netCount,dir); } else if(k==1&&!u.busy) go(S_WIFI); return false;
    case S_WDETAIL: if(!pick&&u.netCount>1&&!u.busy){ u.sel=turnBy(u.sel,u.netCount,dir); go(S_WDETAIL); } return false;
    case S_NETS: if(pick) return as(true); u.savedSel=turnBy(u.savedSel,u.savedCount+1,dir); return false;
    case S_PAIR: if(k==2) back(); return false;            // KEY2 stopt, zoals op het scherm staat
    case S_WEB: lng=false; return true;
    case S_FORGET: return true;                           // KEY1 vergeet, KEY2 bewaart, zoals op het scherm staat
    case S_BLE: if(!pick&&u.devCount) u.sel=turnBy(u.sel,u.devCount,dir); else if(k==1&&!u.busy) go(S_BLE); return false;
    case S_REMOTE: if(pick) return as(false); u.fn=turnBy(u.fn,6,dir); return false;
    case S_LEARN: if(!pick) learnStep(dir); return false;
    case S_BATT: if(!pick) batTurn(); return false;
    case S_GTV: if(u.gtvState!=2) return pick&&u.gtvSlow&&as(true);   // pas na 8 s: te vroeg doordrukken mag de koppeling niet wissen
      if(pick) return as(false); u.gfn=turnBy(u.gfn,12,dir); return false;
    case S_CAST: if(u.castState!=CS_ON&&u.castState!=CS_LIST) return k==1&&as(false);
      if(pick) return as(false); if(u.castState==CS_ON) u.castFn=turnBy(u.castFn,CAST_FN,dir); else u.castSel=turnBy(u.castSel,u.castCount,dir); return false;
    case S_TIMER: if(pick) return as(false); if(!rt.timer.run) timerStep(dir); return false;   // een andere tijd of voorkeuze wist de stand, dus alleen als hij stilstaat
    case S_POMO: if(pick) return as(false); if(!rt.pomo.run){ pomoNext(dir); pomoUi(); } return false;
    case S_DICE: if(pick) return as(false); diceNext(dir); return false;
    case S_COUNT: if(k==2){ cntUndo(); return false; } return as(pick);   // KEY1 telt altijd, dus hier niet bladeren: KEY2 haalt een klik weg
    case S_WEATHER: if(u.wxState!=WXS_OK) return k==1&&as(false); if(pick) return as(false); u.wxPage=wxStep(u.wx,u.wxPage,dir); return false;
    case S_TRACK: return k==1?as(false):rt.trkAlert>=0&&as(true);
    case S_MEMO: return k==1?as(false):!u.memoState&&as(true);
    case S_STOPW: return as(k==2);
    default: return k==1&&as(false); } }
static void act(int k,bool lng); static View view(); static void nap();
static void key(int k,bool lng){                         // 1 = KEY1, 2 = KEY2, 3 = aan/uit-knop
  lastTouch=millis(); dirty=true; u.rev=false; if(scr==S_CAST&&u.castState==CS_ON) castUse(); if(dark){ lightUp(); if(k==1) cntTap(); return; } if(dim){ undim(); if(k==3) return; }
  if(scr==S_ALARM){ sndStop(); go(alarmBack); return; } if(k==3){ if(cfg.keys==KEYS_GUIDE) nap(); return; } if(scr==S_LINK){ go(S_FACE); return; } if(scr==S_PAIR&&!todo&&u.pairState==PS_OK){ pairDone(S_FACE); return; }   // de aan/uit-knop maakt wakker of stopt de wekker; bij guide laat hij StickDesk anders slapen
  if(cfg.keys==KEYS_GUIDE){ const View v=view(); const Act a=lng?v.hold[k-1]:v.tap[k-1]; if(a.word&&!a.no) a.run(); return; }   // alleen via USB; de knoppen zelf gaan via guideKeys()
  if(k==2&&lng&&cfg.hold&&scr==S_FACE){ shortcut(); return; }   // zonder sneltoets doet lang KEY2 wat de knoppenset zegt
  if(cfg.keys==KEYS_LAUNCHER&&!launcherKey(k,lng)) return;
  act(k,lng); }
static void act(int k,bool lng){                         // wat een toets op dit scherm doet, in de indeling van classic
  if(k==2&&lng){ if(scr==S_FACE){ cfg.font=(cfg.font+1)%fontCount(); cfgSoon=true; look(); } else go(S_FACE); return; }
  if(k==1&&(scr==S_REMOTE||scr==S_MEMO||scr==S_TRACK||(scr==S_WEATHER&&u.wxState!=WXS_PLACE&&u.wxState!=WXS_PAIR))){ settle(); if(todo) return; }   // sneller gedrukt dan de beweging klaar is: deze schermen moeten daarvoor nu al beginnen. Weer zonder plaats of netwerk heeft de radio nog niet nodig
  switch(scr){
    case S_FACE: if(k==1&&lng){ nextTheme(); cfgSoon=true; look(); } else if(k==1) go(S_MENU); else { cfg.face=faceStep(cfg.faceHide,cfg.face); u.face=cfg.face; cfgSoon=true; } break;
    case S_MENU: if(k==2) u.menu=menuStep(u.hide,u.menu,1); else openApp(); break;
    case S_WIFI: if(k==2) go(S_MENU); else if(u.netCount){ if(lng) go(S_WDETAIL); else u.sel=(u.sel+1)%u.netCount; } break;
    case S_WDETAIL: if(k==2) go(S_WIFI); break;
    case S_CHAN: if(k==2) go(S_MENU); else go(S_CHAN); break;
    case S_GTV: if(u.gtvState!=2){ if(k==2) go(S_MENU); else if(lng) gtvForget(); } else if(k==2) u.gfn=(u.gfn+1)%12; else if(lng) go(S_MENU); else if(gtvKey(u.gfn)) u.gtvFlash=2; break;
    case S_CAST: if(lng) go(S_MENU); else if(u.castState==CS_ON){ if(k==2) u.castFn=(u.castFn+1)%CAST_FN; else if((u.castCan>>u.castFn&1)&&castKey(u.castFn)) u.castFlash=2; }
      else if(u.castState==CS_LIST){ if(k==2) u.castSel=(u.castSel+1)%u.castCount; else castPick(u.castSel); } else if(k==2) go(S_MENU); else if(u.castState>=CS_NOWIFI) go(S_CAST); break;
    case S_BLE: if(k==2) go(S_MENU); else if(u.devCount) u.sel=(u.sel+1)%u.devCount; break;
    case S_TRACK: if(k==2){ go(S_MENU); break; } if(lng&&rt.trkAlert>=0){ rt.trk[rt.trkAlert].ignored=true; rt.trkAlert=-1; radioOff(); radioBill(); follow=false; trkUi(); break; } radioStart(); if(rt.trkAlert>=0){ follow=true; bleFollow(rt.trk[rt.trkAlert].addr); } else { u.busy=true; bleStart(5000,false); } break;
    case S_REMOTE: if(k==2) u.fn=(u.fn+1)%6; else if(lng) go(S_MENU); else if(u.fn==5){ u.learnFn=0; go(S_LEARN); } else sendIr(); break;
    case S_LEARN: if(k==2) go(S_REMOTE); else learnStep(1); break;
    case S_MEMO: if(k==2) go(S_MENU); else if(u.memoState) memoStop(); else if(lng) memoPlay(); else memoRec(); break;
    case S_STOPW: if(k==2) go(S_MENU); else if(lng&&!rt.swRun){ rt.swMs=0; rt.lapFrom=0; rt.lapCount=0; } else swPress(lng,0); break;
    case S_TIMER: if(k==2) go(S_MENU); else if(lng) timerStep(1); else if(!downStop(rt.timer,nowS())) downStart(rt.timer,nowS(),timerFull()); break;
    case S_POMO: if(k==2){ go(S_MENU); break; } if(lng) pomoNext(); else if(rt.pomo.run) pomoStop(); else pomoStart(); pomoUi(); break;
    case S_DICE: if(k==2) go(S_MENU); else if(lng) diceNext(); else diceRoll(); break;
    case S_COUNT: if(k==2) go(S_MENU); else if(lng) cntHold(); else cntClick(); break;
    case S_WEATHER: if(k==2){ go(S_MENU); break; } if(u.wxState==WXS_PLACE||u.wxState==WXS_PAIR) webOpen(u.wxState==WXS_PAIR?SET_NETS:SET_PLACE,S_WEATHER); else if(lng&&u.wxState==WXS_OK) u.wxPage=wxStep(u.wx,u.wxPage); else wxAsk(); break;   // meteen naar wat er ontbreekt, en daarna weer hierheen
    case S_SETTINGS: if(k==2) u.setSel=setStep(u.setSel,1,cfg.autoRot); else if(lng) go(S_MENU); else setChange(); break;
    case S_PAIR: if(k==2) back(); break;
    case S_WEB: if(k==1&&lng) back(); else webKey(k); break;
    case S_NETS: if(k==2) go(S_SETTINGS); else if(!lng&&u.savedCount) u.savedSel=(u.savedSel+1)%(u.savedCount+1); else if(u.savedSel) go(S_FORGET); else webOpen(SET_NETS,S_NETS); break;   // de eerste rij is Wifi toevoegen
    case S_FORGET: if(k==1&&u.savedSel&&u.savedSel<=u.savedCount) knownDel(u.saved[u.savedSel-1]); go(S_NETS); break;
    case S_GUARD: if(k==2) go(S_MENU); else go(S_GUARD); break;
    case S_BATT: if(k==2) go(S_MENU); else batTurn(); break;
    default: if(k==2) go(S_MENU); break; }
}
// ---- Knoppenset default (KEYS_GUIDE) --------------------------------------------------------
// KEY1 doet het, KEY2 gaat door naar het volgende. Lang KEY2 is terug, lang KEY1 begint opnieuw, beide samen toont het infoscherm. De aan/uit-knop doet het scherm uit, vastgehouden heel StickDesk.
// Hieronder staat per scherm wat de knoppen doen: de enige plek. De labels, het infoscherm en guide.h lezen dezelfde lijst. De acties zelf staan in act(), met de toets die in "classic" hetzelfde doet.
static bool guided(){ return cfg.keys==KEYS_GUIDE; }
static uint32_t gDownT;                                  // guide handelt bij het loslaten; tijden tellen vanaf het indrukken
static uint32_t gLate(){ return min<uint32_t>(millis()-gDownT,2000); }
static void swPress(bool lap,uint32_t late){ if(lap){ rt.swBase+=late; if(swNow()>=rt.lapFrom) lapAdd(); rt.swBase-=late; } else if(rt.swRun){ rt.swMs=swNow(); rt.swMs-=min(rt.swMs,late); rt.swRun=false; } else { rt.swBase=nowMs()-late; rt.swRun=true; } }
static int holdMs(int k){ return k==1&&scr==S_COUNT&&rt.cnt.n?1000:500; }   // classic en launcher: zo lang vasthouden. Teller wissen vraagt meer, want een stevige klik mag de stand niet kosten
// De woorden voor classic en launcher. Hier staat alleen wat een toets doet, het doen zelf blijft in act() en launcherKey(): deze twee volgen die regel voor regel, dus verandert daar iets, dan ook hier. nullptr = niets.
enum { W_NEXT, W_PREV, W_BACK, W_CLOCK, W_OPEN, W_CHANGE, W_RESET, W_AGAIN, W_SEND, W_LEARN, W_CHOOSE, W_SCAN, W_REDO, W_FIND, W_IGNORE, W_PAIR, W_RECORD, W_PLAY, W_LAP, W_ROLL, W_SETUP, W_UPDATE, W_FORGET, W_KEEP, W_DETAILS, W_THEME, W_DIGITS, W_APP, W_UNDO, W_HELP, W_DONE, W_ADD };
static const char* wd(int i){ static const char* const w[][3]={{"Volgende","Next","Dalej"},{"Vorige","Previous","Poprzedni"},{"Terug","Back","Wstecz"},{"Klok","Clock","Zegar"},{"Open","Open","Otwórz"},{"Wijzig","Change","Zmień"},{"Wissen","Reset","Zeruj"},{"Opnieuw","Try again","Ponów"},{"Stuur","Send","Wyślij"},{"Leer","Learn","Ucz"},{"Kies","Choose","Wybierz"},{"Zoek","Scan","Szukaj"},{"Opnieuw","Restart","Od nowa"},{"Vind","Find","Znajdź"},{"Negeer","Ignore","Pomiń"},{"Koppel","Pair","Sparuj"},{"Opnemen","Record","Nagraj"},{"Speel af","Play","Odtwórz"},{"Ronde","Lap","Okrążenie"},{"Gooi","Roll","Rzuć"},{"Instellen","Set up","Ustaw"},{"Ververs","Update","Odśwież"},{"Vergeet","Forget","Usuń"},{"Bewaar","Keep","Zostaw"},{"Details","Details","Pokaż"},{"Thema","Theme","Motyw"},{"Cijfers","Digits","Cyfry"},{"Sneltoets","Shortcut","Skrót"},{"Herstel","Undo","Cofnij"},{"Hulp","Help","Info"},{"Klaar","Done","Gotowe"},{"Voeg toe","Add","Dodaj"}};
  static_assert(sizeof w/sizeof *w==W_ADD+1,"woorden"); return TR(w[i][0],w[i][1],w[i][2]); }
static const char *wStart="Start",*wStop="Stop";
static const char* webWord(int k){ const uint8_t s=u.webState; return k==1?s==WEB_CODE?wd(W_HELP):s==WEB_HELP||s==WEB_NONE?wd(W_PAIR):webSeen()?wd(W_DONE):nullptr:s==WEB_HELP?wd(W_BACK):!webSeen()?wStop:wd(webFrom==S_SETTINGS?W_NEXT:W_BACK); }   // webKey()
static bool steps(){ int at; return scr==S_FACE?faceStep(cfg.faceHide,cfg.face)!=cfg.face:uiDots(scr,u,at)>1; }   // is er iets om naartoe te gaan?
static const char* actWord(int k,bool lng){              // act()
  if(k==2&&lng) return wd(scr==S_FACE?W_DIGITS:W_CLOCK);
  const char* const back=wd(W_BACK); const bool two=k==2;
  switch(scr){
    case S_FACE: return two?steps()?wd(W_NEXT):nullptr:lng?wd(W_THEME):"Menu";
    case S_MENU: return wd(two?W_NEXT:W_OPEN);
    case S_WIFI: return two?back:!u.netCount?nullptr:lng?wd(W_DETAILS):steps()?wd(W_NEXT):nullptr;
    case S_CHAN: return two?back:wd(W_SCAN);
    case S_GUARD: return two?back:wd(W_REDO);
    case S_GTV: return u.gtvState!=2?two?back:lng?wd(W_PAIR):nullptr:two?wd(W_NEXT):lng?back:wd(W_SEND);
    case S_CAST: if(lng) return back; if(u.castState==CS_ON) return two?wd(W_NEXT):u.castCan>>u.castFn&1?wd(W_SEND):nullptr; if(u.castState==CS_LIST) return !two?wd(W_CHOOSE):u.castCount>1?wd(W_NEXT):nullptr; return two?back:u.castState>=CS_NOWIFI?wd(W_AGAIN):nullptr;
    case S_BLE: return two?back:steps()?wd(W_NEXT):nullptr;
    case S_TRACK: return two?back:rt.trkAlert<0?wd(W_SCAN):wd(lng?W_IGNORE:W_FIND);
    case S_REMOTE: return two?wd(W_NEXT):lng?back:wd(u.fn==5?W_LEARN:W_SEND);
    case S_LEARN: case S_BATT: return two?back:wd(W_NEXT);
    case S_MEMO: return two?back:u.memoState?wStop:!lng?wd(W_RECORD):u.memoHas?wd(W_PLAY):nullptr;
    case S_STOPW: return two?back:!lng?rt.swRun?wStop:wStart:rt.swRun?wd(W_LAP):rt.swMs?wd(W_RESET):nullptr;
    case S_TIMER: return two?back:lng?wd(W_NEXT):rt.timer.run?wStop:wStart;
    case S_POMO: return two?back:lng?wd(W_NEXT):rt.pomo.run?wStop:wStart;
    case S_DICE: return two?back:wd(lng?W_NEXT:W_ROLL);
    case S_COUNT: return two?back:!lng?"+1":wd(rt.cnt.n?W_RESET:W_NEXT);
    case S_WEATHER: { int at; return two?back:u.wxState==WXS_PLACE||u.wxState==WXS_PAIR?wd(W_SETUP):!lng||u.wxState!=WXS_OK?wd(W_UPDATE):uiDots(S_WEATHER,u,at)>1?wd(W_NEXT):nullptr; }
    case S_SETTINGS: return two?wd(W_NEXT):lng?back:wd(setCount(u.setSel)?W_CHANGE:W_OPEN);
    case S_PAIR: return two?wStop:nullptr;
    case S_WEB: return !two&&lng?back:webWord(k);
    case S_NETS: return two?back:!lng&&u.savedCount?wd(W_NEXT):wd(u.savedSel?W_FORGET:W_ADD);
    case S_FORGET: return wd(two?W_KEEP:W_FORGET);
    default: return two?back:nullptr; } }
static const char* stepWord(int k,bool lng){             // launcherKey(), en daarna act()
  if(k==2&&lng) return scr==S_FACE?nullptr:wd(W_BACK);
  const bool pick=lng; const char* const step=wd(k==2?W_PREV:W_NEXT); auto as=[&](bool l){ return actWord(1,l); };
  switch(scr){
    case S_FACE: return pick?as(false):steps()?step:nullptr;
    case S_MENU: case S_SETTINGS: case S_REMOTE: case S_DICE: return pick?as(false):step;
    case S_WIFI: return u.netCount?pick?as(true):u.netCount>1?step:nullptr:k==1&&!u.busy?wd(W_SCAN):nullptr;
    case S_WDETAIL: return !pick&&u.netCount>1&&!u.busy?step:nullptr;
    case S_NETS: return pick?as(true):u.savedCount?step:nullptr;
    case S_PAIR: case S_WEB: return actWord(k,false);
    case S_FORGET: return actWord(k,false);
    case S_BLE: return !pick&&u.devCount?steps()?step:nullptr:k==1&&!u.busy?wd(W_SCAN):nullptr;
    case S_LEARN: case S_BATT: return pick?nullptr:step;
    case S_GTV: return u.gtvState!=2?pick&&u.gtvSlow?as(true):nullptr:pick?as(false):step;
    case S_CAST: return u.castState!=CS_ON&&u.castState!=CS_LIST?k==1?as(false):nullptr:pick?as(false):u.castState==CS_ON||u.castCount>1?step:nullptr;
    case S_TIMER: return pick?as(false):rt.timer.run?nullptr:step;
    case S_POMO: return pick?as(false):rt.pomo.run?nullptr:step;
    case S_COUNT: return k==1?as(pick):rt.cnt.n<=1&&rt.cnt.was?wd(W_UNDO):rt.cnt.n?"−1":nullptr;
    case S_WEATHER: { int at; return u.wxState!=WXS_OK?k==1?as(false):nullptr:pick?as(false):uiDots(S_WEATHER,u,at)>1?step:nullptr; }
    case S_TRACK: return k==1?as(false):rt.trkAlert>=0?as(true):nullptr;
    case S_MEMO: return k==1?as(false):u.memoState?nullptr:as(true);
    case S_STOPW: return as(k==2);
    default: return k==1?as(false):nullptr; } }
static bool live(){ return (scr==S_STOPW&&rt.swRun)||(scr==S_TIMER&&rt.timer.run)||(scr==S_POMO&&rt.pomo.run)||(scr==S_MEMO&&u.memoState); }
static View watchView(){ View v={}; const bool la=cfg.keys==KEYS_LAUNCHER; v.watch=true; v.out=la?2:3; v.live=live();
  for(int k=1;k<=2;k++){ const char *t=la?stepWord(k,false):actWord(k,false),*h=la?stepWord(k,true):actWord(k,true);
    if(k==2&&cfg.hold&&scr==S_FACE) h=wd(W_APP);   // shortcut()
    if(t) v.tap[k-1].word=t; if(h&&(!t||strcmp(h,t))) v.hold[k-1]={h,nullptr,holdMs(k)}; }   // doet vasthouden hetzelfde als drukken, dan staat het er een keer
  if(!la) v.tap[2].word=TR("Herstart","Restart","Restart"); v.hold[2]={TR("Uit","Off","Wyłącz"),nullptr,la&&pwrHolds()?3000:0}; return v; }   // classic: de voedingschip doet dit zelf. 3000: gelijk aan PWR_HOLD_MS in hw.h
static View view(){ if(!guided()) return watchView(); enum { BACK_MS=800, RESET_MS=1200 }; View v={}; v.out=1; Act &a=v.tap[0],&b=v.tap[1],&r=v.hold[1];
  void (*const K1)()=[]{ act(1,false); },(*const K1L)()=[]{ act(1,true); },(*const K2)()=[]{ act(2,false); };
  const char *next=wd(W_NEXT),*start=wStart,*stop=wStop,*send=wd(W_SEND),*scan=wd(W_SCAN),*reset=wd(W_RESET),*wait=u.busy?TR("Even wachten","Wait","Czekaj"):nullptr,*stop1=TR("Eerst stoppen","Stop first","Najpierw stop"),*start1=TR("Eerst starten","Start first","Najpierw start"),*none=TR("Nog niets","Nothing yet","Nic nie ma"),*again=wd(W_AGAIN);
  if(scr!=S_FACE&&scr!=S_ALARM&&scr!=S_LINK) v.hold[0]={wd(W_BACK),back,BACK_MS};
  v.live=live(); v.tap[2]={TR("Slaap","Sleep","Uśpij")}; v.hold[2]={TR("Uit","Off","Wyłącz"),nullptr,pwrHolds()?3000:0};
  switch(scr){
    case S_FACE: a={"Menu",K1}; if(steps()) b={next,K2}; if(cfg.hold) r={wd(W_APP),shortcut,BACK_MS}; break;
    case S_MENU: a={wd(W_OPEN),K1}; b={next,K2}; break;
    case S_WIFI: if(u.netCount&&!u.busy){ a={wd(W_DETAILS),K1L}; if(steps()) b={next,K1}; } else a={scan,[]{ go(S_WIFI); },0,wait}; break;
    case S_WDETAIL: if(u.netCount>1) b={next,[]{ u.sel=turnBy(u.sel,u.netCount,1); go(S_WDETAIL); },0,wait}; break;
    case S_GUARD: a={wd(W_REDO),K1}; break;
    case S_CHAN: a={scan,K1,0,wait}; break;
    case S_BLE: a={scan,[]{ go(S_BLE); },0,wait}; if(u.devCount&&!u.busy&&steps()) b={next,K1}; break;
    case S_TRACK: if(rt.trkAlert<0) a={scan,K1,0,wait}; else { a={wd(W_FIND),K1}; r={wd(W_IGNORE),K1L,RESET_MS}; } break;
    case S_GTV: if(u.gtvState==2){ a={send,K1}; b={next,K2}; } else if(u.gtvSlow) r={wd(W_PAIR),K1L,RESET_MS}; break;
    case S_CAST: if(u.castState==CS_ON){ a={send,K1,0,u.castCan>>u.castFn&1?nullptr:TR("Nu niet","Not now","Nie teraz")}; b={next,K2}; } else if(u.castState==CS_LIST){ a={wd(W_CHOOSE),K1}; if(u.castCount>1) b={next,K2}; } else if(u.castState>=CS_NOWIFI) a={again,K1}; break;
    case S_REMOTE: a={u.fn==5?wd(W_LEARN):send,K1}; b={next,K2}; break;
    case S_LEARN: case S_BATT: b={next,K1}; break;
    case S_MEMO: a={u.memoState?stop:wd(W_RECORD),K1}; b={wd(W_PLAY),K1L,0,u.memoState?stop1:u.memoHas?nullptr:none}; break;
    case S_STOPW: a={rt.swRun?stop:start,[]{ swPress(false,gLate()); }}; b={wd(W_LAP),[]{ swPress(true,gLate()); },0,rt.swRun?nullptr:start1}; if(rt.swRun||rt.swMs) r={reset,K1L,RESET_MS,rt.swRun?stop1:nullptr}; break;
    case S_TIMER: { const char* no=rt.timer.run?stop1:nullptr; a={rt.timer.run?stop:start,K1}; b={next,K1L,0,no}; if(no||rt.timer.left) r={reset,[]{ downReset(rt.timer); runNow(); },RESET_MS,no}; break; }
    case S_POMO: { const char* no=rt.pomo.run?stop1:nullptr; a={rt.pomo.run?stop:start,K1}; b={next,K1L,0,no}; if(no||rt.pomo.left||rt.pomo.brk) r={reset,[]{ auto& q=rt.pomo; q.run=q.brk=false; q.left=0; pomoSave(); pomoUi(); },RESET_MS,no}; break; }
    case S_COUNT: a={"+1",K1}; if(rt.cnt.n) b={"−1",[]{ rt.cnt.was=0; cntUndo(); }}; else b={next,K1L}; if(rt.cnt.n) r={reset,cntHold,RESET_MS}; break;   // nul is hier nul: KEY2 telt terug en haalt een gewiste stand niet terug, want dat lijkt een mislukte reset
    case S_DICE: a={wd(W_ROLL),K1}; b={next,K1L}; break;
    case S_WEATHER: if(u.wxState==WXS_PLACE||u.wxState==WXS_PAIR) a={wd(W_SETUP),K1}; else { a={wd(W_UPDATE),K1,0,u.wxState!=WXS_OK&&wxRun?TR("Even wachten","Wait","Czekaj"):nullptr}; int at; if(u.wxState==WXS_OK&&uiDots(S_WEATHER,u,at)>1) b={next,K1L}; } break;
    case S_SETTINGS: a={wd(setCount(u.setSel)?W_CHANGE:W_OPEN),K1}; b={next,K2}; break;
    case S_PAIR: b={stop,K2}; break;
    case S_WEB: if(webWord(1)) a={webWord(1),K1}; b={webWord(2),K2}; break;
    case S_NETS: a={wd(u.savedSel?W_FORGET:W_ADD),K1L}; if(u.savedCount) b={next,K1}; break;
    case S_FORGET: a={wd(W_FORGET),K1}; b={wd(W_KEEP),K2}; break;
    default: break; }
  return v; }
static bool anyKey(){ return scr==S_ALARM||scr==S_LINK||(scr==S_PAIR&&!todo&&u.pairState==PS_OK); }   // hier is elke knop goed, meteen bij het indrukken
static bool guideQuiet(){ return anyKey()||scr==S_PAIR||scr==S_WEB; }   // die twee zeggen het zelf al
static bool clicky(){ return cfg.sound&&guideKept.click&&u.memoState==0&&scr!=S_MEMO&&scr!=S_SOUND&&scr!=S_LEARN&&!M5.Mic.isRunning(); }   // de versterker stoort de microfoon en het leren van infrarood
// De tikjes. Staat het geluid stil, dan belandt het eerste stuk in een oude buffer en klinkt het op het verkeerde moment. Daarom begint elk tikje met LEAD punten stilte, net meer dan een buffer (SND_BUF).
// Origineel: een toon die zacht begint en uitsterft, dus zonder harde randen. Oldschool: gemeten aan een opname van een telefoon van rond 2000. Elke toets geeft daar dezelfde kale toon van 900 Hz, 94 ms lang, en een melding 1750 Hz, 247 ms. Die melding is hier voor wat niet kan. Vasthouden is de toon van een toets, maar langer.
static const int16_t* tock(int s,size_t& n){ enum { RATE=22050, LEAD=SND_BUF+16 }; static const struct { uint16_t f; uint8_t ms; float fade,amp; } S[2][GS_COUNT]={{{2100,16,3,1},{1250,48,11,.8f},{620,40,9,.9f}},{{900,94,0,.5f},{900,200,0,.5f},{1750,247,0,.3f}}};   // per geluidsstijl, in de volgorde van GS_; fade 0: blijft even hard
  static int16_t* mem[2][GS_COUNT]; const int st=cfg.style; const auto& q=S[st][s]; const int len=RATE*q.ms/1000; n=LEAD+len; int16_t*& m=mem[st][s]; if(m||!(m=(int16_t*)(st?ps_malloc(n*2):malloc(n*2)))) return m; memset(m,0,n*2);
  for(int i=0;i<len;i++){ const float t=i*1000.f/RATE,in=min(1.f,t/(st?4:1)),out=min(1.f,(q.ms-t)/4),w=6.2832f*q.f*i/RATE; m[LEAD+i]=(int16_t)(32000*q.amp*in*in*(3-2*in)*out*(st?.97f*sinf(w)+.03f*sinf(3*w):expf(-t/q.fade)*(.8f*sinf(w)+.2f*sinf(2*w)))); } return m; }
static void guidePlay(int s){ if(!clicky()||!sndReady()) return; size_t n; if(const int16_t* p=tock(s,n)) sndClick(p,n,22050); }   // liever geen geluid dan een te laat geluid
static void goSleep(){ if(u.memoState) memoStop(); leave(); rt.pomoShow=scr==S_POMO; scr=S_FACE; deepSleep(); }
static void nap(){ guideReset(); if(u.memoState) memoStop();
  if(guarding()||scr==S_PAIR||webSt==WEB_ON||castKeep()||usbNow()){ if(cfg.wrist&&castOn){ int16_t v[3]; imuFit(); imuPoll(v); } dark=napping=true; dim=false; lampTo(0,FADE_MS); return; }
  if(fadeOut()) goSleep(); }
static bool ampOn=false;   // er is op een knop gedrukt sinds het scherm aan is, of er staat iets anders dan de klok: dan mag de versterker aan
static void touched(uint32_t t){ lastTouch=t; dirty=true; u.rev=false; if(scr==S_CAST&&u.castState==CS_ON) castUse(); }
static void guideKeys(int pw,uint32_t t){ static bool down=false,skip=false;   // skip: de druk die het scherm aandeed of de wekker stopte, doet verder niets
  // Los is pas los als de knop even los blijft, na lang vasthouden wat langer. M5Unified slaat die controle over als een lus langer dan 10 ms duurt, en dan telt een trillend contact als twee drukken.
  static struct { bool on; uint32_t t0,up; } q[2]; if(!armed) q[0]={},q[1]={};
  else { auto over=[&](auto& s){ return s.up&&t-s.up>=(s.up-s.t0>=400?80u:30u); }; auto off=[&](int k){ auto& s=q[k-1]; s.on=false; if(guideDown()){ touched(t); guideRelease(k,s.up); } };
    for(int k=1;k<=2;k++){ auto& s=q[k-1]; if((k==1?M5.BtnA:M5.BtnB).isPressed()){
        if(s.on&&!over(s)){ s.up=0; continue; } if(s.on) off(k);   // al lang genoeg los: dit is een nieuwe druk, ook als een trage lus het loslaten maar een keer zag
        if(auto& o=q[2-k]; o.on&&o.up) off(3-k);                    // de andere knop was al los: niet op zijn wachttijd wachten, anders valt deze druk weg
        s={true,t,0}; if(dark||anyKey()){ key(k,false); armed=false; return; } touched(t); if(!guideDown()) gDownT=t; guidePress(k,t); }
      else if(s.on){ if(!s.up) s.up=t?t:1; if(over(s)) off(k); } } }
  if(pwrHeld()&&!down){ down=true; skip=dark||dim||anyKey(); if(skip) key(3,false); else { touched(t); guidePress(3,t); } }
  if(pw==PWR_HOLD){ down=false; powerOff(); } else if(pw==PWR_CLICK){ const bool seen=down; down=false; if(seen?skip:dark||dim||anyKey()){ if(!seen) key(3,false); skip=false; } else if(!seen||guideRelease(3,t)) nap(); else touched(t); } }   // niet seen: te kort om te zien, of een oude voedingschip die alleen drukken meldt
// Los is pas los als de knop even los blijft, na lang vasthouden wat langer: een trillend contact is zo een druk.
enum { KEY_UP=1, KEY_DOWN=2, KEY_CLICK=4, KEY_HOLD=8 }; struct Key { bool on,held; uint32_t t0,up; }; static Key wk[2]; static uint8_t wev[2];
static uint8_t keyStep(Key& s,bool raw,uint32_t t){ uint8_t e=0; if(s.on&&!raw&&!s.up) s.up=t?t:1; const bool over=s.up&&t-s.up>=(s.up-s.t0>=400?80u:30u); if(s.on&&raw&&!over) s.up=0; if(s.on&&over){ s.on=false; e=KEY_UP; } if(raw&&!s.on){ s={true,false,t,0}; e|=KEY_DOWN; } return e; }
static void watchStep(uint32_t t){ for(int k=1;k<=2;k++) if((k==1?M5.BtnA:M5.BtnB).isPressed()&&!wk[k-1].on&&wk[2-k].up) wk[2-k].up=t-80;   // de andere knop was al los
  for(int k=1;k<=2;k++){ Key& s=wk[k-1]; uint8_t& e=wev[k-1]; if(!armed){ s={}; e=0; continue; } const bool held=s.held; e=keyStep(s,(k==1?M5.BtnA:M5.BtnB).isPressed(),t); if(e&KEY_UP&&!held) e|=KEY_CLICK; if(s.on&&!s.up&&!s.held&&t-s.t0>=(uint32_t)holdMs(k)){ s.held=true; e|=KEY_HOLD; } } }
// classic en launcher: de knoppen gaan hierna gewoon naar key(); dit laat guide.h meekijken voor de labels, de ring en het infoscherm. false: deze druk is van het infoscherm en doet verder niets.
static bool watchKeys(uint32_t t){ enum { TOGETHER=60 }; static bool eat=false,down=false; static int wait=0; static uint32_t at; bool any=false;   // wait: de tweede knop erbij. Pas na TOGETHER ms samen is dat om het infoscherm; van de ene knop snel op de andere rollen blijft twee gewone drukken
  auto open=[&]{ return !dark&&!dim&&!anyKey(); }; auto press=[&](int k,uint32_t t0){ const bool was=guideInfo(); guidePress(k,t0); if(was||guideInfo()){ eat=true; touched(t); } };
  for(int k=1;k<=2;k++){ any|=wk[k-1].on; if(wev[k-1]&KEY_UP){ if(wait==k) wait=0; guideRelease(k,t); } }
  for(int k=1;k<=2;k++){ if(wev[k-1]&KEY_DOWN&&(armed||eat)&&open()){ if(wk[2-k].on&&guideDown()){ wait=k; at=t; } else press(k,t); } }
  if(wait&&(!guideDown()||(t-at>=TOGETHER&&!wk[2-wait].up))){ const int k=wait; wait=0; if(open()) press(k,at); }
  if(pwrHeld()!=down){ down=!down; if(!down) guideRelease(3,t); else if(open()) guidePress(3,t); }
  const bool mine=eat; if(!any) eat=false; return !mine; }
static uint32_t drawnS; static bool newS(){ return nowS()!=drawnS; }   // staat er nog een oude seconde op het scherm?
static void tick(){
  uint32_t t=millis(); static uint32_t half=0, beepT=0; bool h=t-half>=500; if(h) half=t;
  if(todo) switch(scr){ case S_FACE: case S_STOPW: case S_TIMER: case S_POMO: case S_DICE: case S_COUNT: case S_WEB: break; default: return; }   // de andere schermen zijn nog niet begonnen
  else { castPoll(t); bool l=castOn&&u.castState==CS_ON; if(l!=u.castLink){ u.castLink=l; dirty=true; } }
  switch(scr){
    case S_CHAN: if(chanTick(u)){ u.busy=false; dirty=true; } break;
    case S_GTV: if(gtvTick(u)){ dirty=true; lastTouch=gtvT0=t; } { bool slow=u.gtvState==1&&t-gtvT0>8000; if(slow!=u.gtvSlow){ u.gtvSlow=slow; dirty=true; } } if(h&&u.gtvFlash){ u.gtvFlash--; dirty=true; } break;
    case S_CAST: if(h&&u.castFlash){ u.castFlash--; dirty=true; } break;
    case S_WIFI: if(u.busy&&wifiScanPoll(u)){ u.busy=false; dirty=true; lastTouch=t; radioBill(); WiFi.mode(WIFI_OFF); } break;
    case S_WDETAIL: if(u.busy){ radioStart(); u.pmf=pmfMeasure(u.nets[u.sel]); radioOff(); radioBill(); u.busy=false; dirty=true; } break;
    case S_GUARD: if(guarding()){ bool was=u.guardAlert; if(guardTick(u)){ dirty=true; if(u.guardAlert&&(!was||u.guardSecs%5==0)) beep(2600,120); if(u.guardAlert&&!was){ lastTouch=t; lightUp(); } } } break;
    case S_BLE: if(u.busy&&!bleBusy()){ u.busy=false; bleFill(u); bleStop(); radioBill(); dirty=true; lastTouch=t; } else if(h) dirty=true; break;
    case S_TRACK: if(follow){ int r=bleFollowRssi(4000); u.trackRssi=r>-127?r:0; if(r>-127&&t-beepT>(uint32_t)constrain(map(r,-95,-45,1400,130),130,1400)){ beepT=t; beep(r>-60?2800:2000,40); } if(h) dirty=true; } else if(u.busy&&!bleBusy()){ stepsUpdate(); trkMerge(); trkUi(); bleStop(); radioBill(); u.busy=false; dirty=true; lastTouch=t; } break;
    case S_REMOTE: if(h&&u.irFlash){ u.irFlash=u.irFlash>2?u.irFlash-2:0; dirty=true; } break;
    case S_LEARN: { static uint16_t raw[200]; uint16_t n; if(irLearnPoll(raw,n,131)&&t-lastTouch>60&&u.learnState!=2){ lastTouch=t; dirty=true; auto like=[n](const Learned& c){ if(n!=c.n) return false; for(int i=0;i<n-1;i++) if(abs((int)raw[i]-c.us[i])>150+c.us[i]/4) return false; return true; }; const bool same=like(cap)||like(cap0);   // RC5 en RC6 wisselen bij elke druk een bit: dan lijkt de derde op de eerste
        bool clean=n==67&&raw[2]==560&&raw[1]==4500; if(clean){ cap.n=n; memcpy(cap.us,raw,n*2); } if(clean||(capN&&same)){ learned[u.learnFn]=cap; Preferences p; p.begin("watch",false); p.putBytes("ir",learned,sizeof learned); p.end(); setVals(); u.learnState=2; capN=0; } else { u.learnState=capN?3:1; if(capN) cap0=cap; else cap0.n=0; cap.n=n; memcpy(cap.us,raw,n*2); capN=1; } u.raw=cap.us; u.rawLen=cap.n; } } break;
    case S_SOUND: soundTick(); break; case S_MEMO: memoTick(); break;
    case S_STOPW: u.swMs=swNow(); u.swRun=rt.swRun; memcpy(u.laps,rt.laps,sizeof u.laps); u.lapCount=rt.lapCount; if(rt.swRun&&t-lastDraw>=90) dirty=true; break;
    case S_TIMER: if(newS()) dirty=true; break;
    case S_BATT: if(newS()){ if(u.batPage) batVals(); dirty=true; } break;
    case S_POMO: pomoUi(); if(newS()) dirty=true; break;
    case S_DICE: diceTick(t); if(t-lastDraw>=1000) dirty=true; break;
    case S_COUNT: if(newS()) dirty=true; break;
    case S_PAIR: { PairCfg c=pairCfg(); bool ch=false; uint8_t old=u.pairState; bool more=pairTick(u,c,ch); if(ch) pairApply(c); if(u.pairState==PS_OK&&old!=PS_OK){ setVals(); beep(2000,80); } if(u.pairClock){ u.pairClock=false; clockSynced(); } if(old!=u.pairState||h) dirty=true; if(!more){ if(u.pairState==PS_OK) pairDone(S_LINK); else go(pairDoor?webFrom:S_FACE); } } break;
    case S_WEB: webStep(t); if(newS()) dirty=true; break;
    case S_LINK: if(u.linkNoNet&&pairLate()){ u.linkNoNet=false; clockSynced(); dirty=true; } if(t-scrT0>30000) go(S_FACE); break;
    case S_ALARM: if(t-beepT>1000){ beepT=t; sndPlay({{2200,120},{0,50},{2700,160}}); dirty=true; } if(t-scrT0>60000) go(alarmBack); break;
    case S_WEATHER: wxUi(); if(u.wxMark>WXM_BUSY&&t-wxMarkT>=2000){ u.wxMark=WXM_NONE; dirty=true; } if(moving()&&u.wxState==WXS_OK&&(!u.wxPage||u.wxMark)&&t-lastDraw>=80) dirty=true; if(t-lastDraw>=1000) dirty=true; break;
    case S_FACE: if(const int f=faceMs()) if(animMs()/f!=u.ms/f) dirty=true; [[fallthrough]];
    default: if(newS()) dirty=true; break; }
}
static void webTick(){ if(webSt==WEB_OFF&&!anim) homeHalt(); if(webSt!=WEB_ON) return; PairCfg c=pairCfg(); bool ch=false; bool more=homeTick(webIp,c,ch); if(ch) pairApply(c); if(wxRedo&&!wxRun){ wxRedo=false; wxLoad(); } if(more) return; wxRedo=false; const bool lost=homeLost(); webStop(); setVals(); lastTouch=millis(); dirty=true;
  if(lost&&!todo&&(scr==S_FACE||scr==S_MENU||scr==S_SETTINGS||scr==S_NETS||scr==S_LINK||scr==S_WEB)){ if(scr!=S_WEB){ webFrom=scr==S_LINK?S_FACE:scr; u.webFor=SET_WEB; } u.webState=WEB_CONN; u.webLost=true; go(S_WEB); }   // hij zoekt een ander bekend netwerk en laat dan het nieuwe adres zien. Niet dwars door een opname of een app heen
  else if(scr==S_WEB) go(webFrom); }
static void checkDue(uint8_t d){                         // d: wat agDue() zegt. Er meldt zich er een tegelijk; de rest staat nog in plan() en volgt als deze klaar is
  if(d>>AG_TIMER&1){ downReset(rt.timer); alarmNow(TR("Timer klaar","Timer done","Koniec czasu")); return; }
  if(d>>AG_POMO&1){ pomoDue(nowS()); alarmNow(rt.pomo.brk?TR("Tijd voor pauze","Take a break","Zrób przerwę"):TR("Aan het werk","Back to work","Wróć do pracy"),S_POMO); return; }
  rt.alarmSeen=agSeen(rt.alarmSeen,nowS()); if(d>>AG_ALARM&1) alarmNow(TR("Wekker","Alarm","Budzik"));
}

// ---- Bediening via USB, voor testen: 1 2 3 = knoppen (3 = aan/uit), ! @ = lang, s = schermafdruk, i = info, z = slaap 8 s ---
static uint32_t drawMs, pushMs, frames; static struct { uint16_t n, ms, max; } moved;   // moved: beelden, duur en traagste beeld van de laatste beweging
static void usbCmd(){ while(Serial.available()){ int c=Serial.read(); if(c>='1'&&c<='3') key(c-'0',false); else if(c=='!') key(1,true); else if(c=='@') key(2,true);
  else if(c=='s'){ uint8_t* b=(uint8_t*)canvas.getBuffer(); Serial.print("\nSHOT"); for(int o=0;o<64800;){ int w=Serial.write(b+o,min(512,64800-o)); if(w<=0) delay(2); else o+=w; } Serial.flush(); }
  else if(c=='i'){ Serial.printf("\nINFO bord=%d paneel=%dx%d licht=%d bat=%umV usb=%d imu=%d stappen=%u rtc=%d psram=%u heap=%u scherm=%d rms=%.0f netten=%u ble=%u ppm=%.0f wek=%d irq=%d\n",(int)M5.getBoard(),M5.Display.width(),M5.Display.height(),M5.Display.getBrightness(),batteryMv(),usbPower(),rt.imuOk,(unsigned)rt.steps,M5.Rtc.isEnabled(),(unsigned)ESP.getFreePsram(),(unsigned)ESP.getFreeHeap(),scr,micRms,u.netCount,u.devCount,rt.ppm,(int)esp_sleep_get_wakeup_cause(),digitalRead(PIN_IRQ)); }
  else if(c=='p'){ Serial.print("\nPM1"); for(int a=0;a<0x46;a++) if(a<0x1A||a>0x3F) Serial.printf(" %02X=%02X",a,M5.In_I2C.readRegister8(0x6E,a,100000)); Serial.printf("\nIMU int=%02X feat=%02X ctrl=%02X io=%02X map=%02X pwr=%02X irq=%d vrij=%u\n",M5.In_I2C.readRegister8(0x68,0x1C,400000),M5.In_I2C.readRegister8(0x68,0x21,400000),M5.In_I2C.readRegister8(0x68,0x7D,400000),M5.In_I2C.readRegister8(0x68,0x53,400000),M5.In_I2C.readRegister8(0x68,0x56,400000),M5.In_I2C.readRegister8(0x68,0x7C,400000),digitalRead(PIN_IRQ),(unsigned)uxTaskGetStackHighWaterMark(nullptr)); }
  else if(c=='l'){ for(int q=0;q<5;q++){ Serial.printf("\nCODE%d n=%u:",q,learned[q].n); for(int w=0;w<learned[q].n&&w<132;w++) Serial.printf(" %u",learned[q].us[w]); } Serial.printf("\nSTART %u %u %u %u\n",(unsigned)tm_[0],(unsigned)tm_[1],(unsigned)tm_[2],(unsigned)tm_[3]); }
  else if(c=='f'){ static uint32_t f0,t0; uint32_t n=millis(); Serial.printf("\nBEELD teken=%ums stuur=%ums fps=%.1f wijzerplaat=%d thema=%d letter=%d achtergrond=%d beweging=%d nachtrood=%d pols=%d draai=%d\nOVERGANG %u beelden in %ums, traagste %ums\n",(unsigned)drawMs,(unsigned)pushMs,t0?(frames-f0)*1000.f/(n-t0):0.f,cfg.face,cfg.theme,cfg.font,cfg.bg,cfg.motion,cfg.nred,cfg.wrist,(4-cfg.rot)%4*90,moved.n,moved.ms,moved.max); f0=frames; t0=n; }
  else if(c=='F'||c=='H'||c=='B'||c=='L'){ int v=Serial.parseInt(); if(c=='F') cfg.face=u.face=v%FACE_COUNT; else if(c=='H'){ cfg.theme=v%THEME_COUNT; redPause=true; } else if(c=='B') cfg.bg=v%BG_COUNT; else cfg.font=v%fontCount(); look(); dirty=true; lastTouch=millis(); }   // alleen kijken, wordt niet bewaard
  else if(c=='c') pm1ClearIrq(); else if(c=='g'){ Preferences q; q.begin("diag",true); Serial.printf("\nHERSTART n=%u %s\n",(unsigned)q.getUInt("n",0),q.getString("h","").c_str()); q.end(); for(int i=0;i<24;i++){ WLog& g=wlog_[(wlogN+i)%24]; if(g.t) Serial.printf("WEK %u sliep=%us oorzaak=%u knop1=%u knop2=%u pols=%u | gewapend=%u irq_vooraf=%u pogingen=%u | pm1=%02X %02X %02X bmi=%02X in=%02X | accu=%umV\n",(unsigned)g.t,(unsigned)g.dur,g.why,g.pin&1,g.pin>>1&1,g.pin>>2&1,g.armed,g.irq0,g.tries,g.pm[0],g.pm[1],g.pm[2],g.pm[3],g.pm[4],g.mv); } for(int i=0;i<60;i++){ SLog& g=slog[(slogN+i)%60]; if(g.t) Serial.printf("LOG %u ruw=%u totaal=%u ok=%u wek=%u koud=%u usb=%u\n",(unsigned)g.t,(unsigned)g.raw,(unsigned)g.steps,g.ok,g.why,g.cold,g.usb); } } else if(c=='W'){ stepsUpdate(); for(int m=0;m<2;m++){ uint8_t ra=(cfg.rot+m*2)&3; imuSetup(cfg.wrist,ra); delay(300);
      for(int k=0;k<12;k++){ bool look=k&1; strcpy(u.msg1,look?TR("KIJK","LOOK","PATRZ"):TR("Arm omlaag","Arm down","Ręka w dół")); sprintf(u.msg2,TR("ronde %d van 12","round %d of 12","runda %d z 12"),m*6+k/2+1); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); beep(look?2600:1300,look?250:120); uint32_t e=millis()+3500; int hit=0; while(millis()<e){ sndTick(); int16_t v[3]; if(imuPoll(v)) hit++; Serial.printf("P %d %d %d %d %d %d\n",(int)ra,(int)look,v[0],v[1],v[2],hit); delay(60); } } }
    imuInit(); lastTouch=millis(); dirty=true; Serial.println("KLAAR"); } else if(c=='q'){ uint32_t n=0; bool ok=imuSteps(n); Serial.printf("\nSTAP ok=%d ruw=%u vorige=%u totaal=%u",ok,(unsigned)n,(unsigned)rt.stepRaw,(unsigned)rt.steps); imuDump(); } else if(c=='r') irSelfTest(); else if(c=='M'){ static char mb[40]; uint32_t e=millis()+90000; int good=0,tot=0; while(millis()<e){ uint32_t got=0; int k=irMirror(0xE0E0E01F,&got); tot++; if(k) good++; strcpy(u.msg1,k?TR("Signaal goed!","Signal OK!","Sygnał OK!"):TR("Niets terug","Nothing back","Brak odbicia")); sprintf(u.msg2,TR("houd wit papier voor de led  %d/%d","hold white paper near the LED  %d/%d","biała kartka przy diodzie  %d/%d"),good,tot); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); delay(350); } irPower(false); lastTouch=millis(); dirty=true; Serial.println("KLAAR"); } else if(c=='R'){ strcpy(u.msg1,TR("Infrarood-opname","Infrared capture","Nagrywanie podczerwieni")); strcpy(u.msg2,TR("druk op je afstandsbediening","press a remote button","naciśnij przycisk pilota")); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); irSniff(60000); lastTouch=millis(); dirty=true; }
  else if(c=='k'){ Serial.print("\nKANAAL"); for(int q=0;q<13;q++) Serial.printf(" %d:%u%%/%u",q+1,u.chanLoad[q],u.chanAps[q]); Serial.printf(" gtv=%u bonds=%d boot=%ums wek=%ums letters=%ums, nu %u in %ums\n",u.gtvState,0,(unsigned)bootMs,(unsigned)wakeMs,(unsigned)wakeFont,(unsigned)unpackN,(unsigned)(unpackUs/1000)); }
  else if(c=='T'){ long v=Serial.parseInt(); if(v>1767225600){ timeval q={(time_t)v,0}; settimeofday(&q,nullptr); Serial.println("\nTIJD"); } }
  else if(c=='z'){ rt.timer={nowS()+8,60,60,true,false}; Serial.println("\nSLAAP"); deepSleep(); } } }

static void due(uint8_t d){                              // elke seconde, zolang StickDesk wakker is
  if(scr!=S_ALARM&&u.memoState!=1) checkDue(d);
  if(d&AGB_NET&&onUsb&&!anim&&!todo&&!wxRun&&!castOn&&webSt==WEB_OFF&&webGone()&&(scr==S_FACE||scr==S_WEATHER||scr==S_POMO||(scr==S_COUNT&&millis()-lastTouch>60000))) wxBegin(WX_OWN,d); }   // aan de lader slaapt StickDesk niet

static bool plugged=false;                               // gewekt doordat de lader erin ging: het scherm blijft uit, alleen de led gaat aan
static void wakeLog(int why){ WLog& g=wlog_[wlogN%24]; memset(&g,0,sizeof g); g.t=nowS(); g.dur=rt.sleepAt?(nowMs()-rt.sleepAt)/1000:0; g.why=why; uint64_t e=why==ESP_SLEEP_WAKEUP_EXT1?esp_sleep_get_ext1_wakeup_status():0; g.pin=(e>>PIN_KEY1&1)|(e>>PIN_KEY2&1)<<1|(e>>PIN_IRQ&1)<<2; g.armed=slArmed; g.irq0=slIrq; g.tries=slTries; g.mv=slMv; wakeRead(g.pm); plugged=(g.pm[1]&1)&&!(g.pm[2]&1)&&!(g.pin&3); wlogN=(wlogN+1)%24; }
static void background(){                                // gewekt door de klok: alleen bijwerken, scherm blijft uit
  cpuFast(FAST_BOOT,false); i2cStart(); listen(); stepsUpdate(); knownLoad(); u.bat=batPct(batteryMv());
  auto key=[]{ return cntHit||keyLow(PIN_KEY1)||keyLow(PIN_KEY2); };
  auto stop=[&]{ return key()||(slArmed&&!digitalRead(PIN_IRQ))||agDue(plan(),nowS()+1)&AGB_RING; };   // alles wat uit de slaap wekt, en een melding, gaat voor; ook halverwege
  auto lit=[&]{ if(!stop()) return false; if(!key()&&usbPower()) plugged=true; return true; };   // de lader erin: het scherm blijft uit
  if(lit()) return; if(plugged||usbPower()){ plugged=true; return; }   // voor als het insteken zelf gemist is
  const uint8_t d=agDue(plan(),nowS()+1);
  if(d&AGB_BLE) rt.trkNext=nowS()+TRK_EVERY; if(d&AGB_BLE&&trkWorth()){ uint32_t m=millis(); bleStart(6000,false); while(bleBusy()&&!stop()&&millis()-m<8000) delay(50); trkMerge(); bleStop(); account((millis()-m)/1000.f,85,rt.mRadio); if((rt.trkAlert>=0&&!rt.trkShown)||lit()) return; trkStep=rt.stepRaw; trkScan=nowS(); }
  if(d&AGB_NET){ wxBegin(WX_OWN,d); while(wxRun&&!wxTick()){ if(lit()){ wxGone(); return; } delay(20); } }   // weer en tijd in een keer
  account(millis()/1000.f,30,rt.mScreen); deepSleep();
}
// Opstartscherm, alleen na aanzetten of herstart; wekken uit de slaap gaat zonder. Zonder dit bleef het scherm zwart tot de sensor klaar was, of bij het eerste gebruik tot de netwerken gezocht waren.
static void boot(float p,const char* s){ u.boot=p; strlcpy(u.msg2,s,sizeof u.msg2); uiDraw(canvas,S_BOOT,u); canvas.pushSprite(0,0); lampTo(LIGHT[cfg.light],0); }
static void bootSync(int step,float part){ if(!digitalRead(PIN_KEY1)||!digitalRead(PIN_KEY2)) wifiStop=true;   // een knop slaat het zoeken over
  if(step==SYNC_SCAN) boot(.4f,TR("wifi zoeken…","looking for Wi-Fi…","szukam Wi-Fi…")); else if(step==SYNC_CONN) boot(.6f+.2f*part,TR("verbinden…","connecting…","łączenie…")); else boot(.8f+.2f*part,TR("tijd gelijkzetten…","setting the time…","ustawianie czasu…")); }
RTC_DATA_ATTR static int coldWhy;   // waarom de chip startte; 0 = bij deze koude start nog niet geslapen
void setup(){
  esp_sleep_wakeup_cause_t why=esp_sleep_get_wakeup_cause(); for(int p:{PIN_KEY1,PIN_KEY2,PIN_IRQ}){ rtc_gpio_deinit((gpio_num_t)p); } pinMode(PIN_KEY1,INPUT_PULLUP); pinMode(PIN_KEY2,INPUT_PULLUP); pinMode(PIN_IRQ,INPUT_PULLUP); cfgLoad(); slotsLoad(); cntSetsLoad(); guideLoad(); guideInit(view,guidePlay); cfgApply(); facePic=picDraw;
  bool tap=false,cold=rt.magic!=MAGIC||why==ESP_SLEEP_WAKEUP_UNDEFINED; bootWhy=why; bootCold=cold; if(!cold){ i2cStart(); wakeLog(why); ampOn=wlog_[(wlogN+23)%24].pin&3; drift(); cntWatch(); if(why==ESP_SLEEP_WAKEUP_TIMER&&!rt.cntLate) background(); if(rt.cnt.show) detachInterrupt(PIN_KEY1); tap=cntHit||rt.cntLate||keyLow(PIN_KEY1)||(why==ESP_SLEEP_WAKEUP_EXT1&&(esp_sleep_get_ext1_wakeup_status()>>PIN_KEY1&1)); cntHit=rt.cntLate=false; if(cfg.autoRot){ const uint8_t r=imuTurn(cfg.rot); if(r!=cfg.rot){ cfg.rot=r; cfgSoon=true; } } }   // anders staat het eerste beeld nog zoals voor het slapen
  Serial.begin(115200); Serial.setTxTimeoutMs(50);
  tm_[0]=millis(); i2cStart(); pm1Wake(); bool held=cold&&pwrNow(); if(cold&&!coldWhy) lcdSaid[2]=pwrCause(); M5.In_I2C.release(); tm_[1]=millis();            // voedingschip eerst wekken, anders wordt het scherm niet gevonden
  auto c=M5.config(); c.internal_imu=false; c.pmic_button=false;   /* anders wist M5Unified de klik voordat wij hem zien */
  c.output_power=false; c.clear_display=cold&&!coldWhy;   /* na de slaap hieronder start het scherm precies zoals bij gewoon wakker worden */  c.led_brightness=0; c.fallback_board=m5::board_t::board_M5StickS3; M5.begin(c); sndSetup(); tm_[2]=millis(); displayOn=true; M5.Display.setBrightness(0); M5.BtnA.setHoldThresh(500); M5.BtnB.setHoldThresh(500);
  // Na echt uitzetten bleef het scherm zwart met de verlichting aan, tot StickDesk een keer geslapen had. Een reset van het scherm of een herstart van de chip helpt niet, en 2 seconden slapen alleen niet altijd; geprobeerd op een echte StickS3. Waarschijnlijk was het scherm dan nooit helemaal zonder stroom.
  // Dus bij een koude start: het scherm leegtrekken en dan 2 seconden echt slapen. rt is dan nog leeg, dus daarna is het nog steeds een koude start.
  if(cold) lcdSaid[coldWhy?1:0]=lcdState();
  if(cold&&(held||pwrNow())){ pm1Setup(); keysPower(); pwrAgain(); }   // komt alleen terug als de knop niet losgelaten wordt
  if(cold&&!coldWhy){ coldWhy=max(1,(int)esp_reset_reason()); pm1Setup(); keysPower(); lcdDrain(); pm1BeforeSleep(); esp_sleep_enable_timer_wakeup(2000000); esp_deep_sleep_start(); }
  canvas.setColorDepth(16); turn(); uiInit(); if(cold) boot(.1f,TR("opstarten…","starting…","uruchamianie…")); pm1Setup(); keysPower(); knownLoad(); tm_[3]=millis();
  coldBoot=cold;
  if(cold){ memset(&rt,0,sizeof rt); rt.magic=MAGIC; rt.yday=-1; rt.trkAlert=-1; Preferences p; p.begin("watch",true); uint32_t t=p.getUInt("t",0); rt.ppm=ppmKept=p.getShort("ppm",0);
    struct tm b={}; static const char D[]=__DATE__,K[]=__TIME__; const char mo[4]={D[0],D[1],D[2]}; static const char* MM="JanFebMarAprMayJunJulAugSepOctNovDec"; b.tm_mon=(strstr(MM,mo)-MM)/3; b.tm_mday=atoi(D+4); b.tm_year=atoi(D+7)-1900; b.tm_hour=atoi(K); b.tm_min=atoi(K+3); b.tm_sec=atoi(K+6);   /* vaste plekken: "Jan  1 2026" en "00:00:00". sscanf kost 10 kB */ b.tm_isdst=-1; uint32_t bt=mktime(&b)+25; uint32_t now=nowS(); uint32_t best=max(now>1767225600?now:0,max(t,bt)); if(best!=now){ timeval v={(time_t)best,0}; settimeofday(&v,nullptr); }
    time_t tt=best; tm l; localtime_r(&tt,&l); if(p.getShort("yd",-1)==l.tm_yday){ rt.steps=stSaved=p.getUInt("st",0); rt.yday=l.tm_yday; } else stSaved=0; p.end(); { Preferences q; q.begin("diag",false); q.putUInt("n",q.getUInt("n",0)+1); String h=q.getString("h",""); h+=String(best)+":"+String(coldWhy)+" "; if(h.length()>300) h=h.substring(h.length()-300); q.putString("h",h); q.end(); }
    rt.lastHour=l.tm_hour; imuInit(); }
  u.face=cfg.face; setVals(); refresh(); lastTouch=millis();
  if(cold&&knownCount){ syncStep=bootSync; if(doSync()) boot(1,TR("klaar","ready","gotowe")); syncStep=nullptr; wifiStop=false; refresh(); }
  else if(cold){ go(S_PAIR); uiDraw(canvas,S_PAIR,u); canvas.pushSprite(0,0); settle(); }
  if(rt.trkAlert>=0&&!rt.trkShown&&why==ESP_SLEEP_WAKEUP_TIMER){ rt.trkShown=rt.trk[rt.trkAlert].told=true; const bool cnt=rt.cnt.show; go(S_TRACK); rt.cnt.show=cnt; beep(2400,200); }
  if(cold){ pomoLoad(); cntLoad(); runLoad(); rt.alarmSeen=nowS()-millis()/1000-1; rt.trkNext=nowS()+TRK_EVERY; } if(rt.cnt.show&&scr==S_FACE){ go(S_COUNT); if(tap) cntTap(); }   // tap: gewekt met KEY1. Teller gaat voor Pomodoro: die loopt door en meldt zich vanzelf
  if(rt.pomo.run&&rt.pomoShow&&scr==S_FACE) go(S_POMO); rt.pomoShow=false;
  if(guardDone&&why!=ESP_SLEEP_WAKEUP_TIMER){ if(scr==S_FACE){ scr=S_GUARD; u.guardStop=true; } guardDone=false; }   // vertellen dat de wacht gestopt is; KEY1 begint opnieuw
  if(scr!=S_ALARM) checkDue(agDue(plan(),nowS())); if(wxFace()) wxUi(); uiShow(canvas,scr,u,millis(),false); canvas.pushSprite(0,0); if(plugged&&(scr==S_FACE||scr==S_POMO||scr==S_COUNT)) dark=napping=true; else lampTo(LIGHT[cfg.light],WAKE_MS); lastTouch=bootMs=millis(); cpuFast(FAST_BOOT,false);      /* op volle snelheid opstarten, daarna zuinig */ if(!cold){ wakeMs=bootMs; wakeFont=unpackUs/1000; }
  if(why==ESP_SLEEP_WAKEUP_EXT1&&!plugged&&(scr==S_FACE||scr==S_POMO)&&castLast&&nowS()-castLast<CAST_SOON&&u.bat>=CAST_BAT) castBegin(true);   // pols of knop, kort na het vorige gebruik
}
void loop(){
  static uint32_t awake=0; M5.BtnA.setHoldThresh(holdMs(1)); M5.update(); uint32_t t=millis(); if(!awake) awake=t;
  if(dim&&(M5.BtnA.wasPressed()||M5.BtnB.wasPressed())){ undim(); armed=false; if(M5.BtnA.wasPressed()) cntTap(); } lampTick();
  if(!guided()) watchStep(t); const bool mine=!guided()&&watchKeys(t);
  if(!armed){ if(!M5.BtnA.isPressed()&&!M5.BtnB.isPressed()) armed=true; }           // de knop die StickDesk wekte telt niet mee
  else if(mine) for(int k=1;k<=2;k++){ const uint8_t e=wev[k-1]; if(e&KEY_CLICK) key(k,false); if(e&KEY_HOLD){ guideHeld(k,t); key(k,true); } }
  int pw=pwrPoll(); if(guided()) guideKeys(pw,t); else if(pw==PWR_CLICK) key(3,false); else if(pw==PWR_HOLD) powerOff();
  usbCmd(); clockWatch(); refresh(); { static uint32_t sec; const uint32_t n=nowS(); if(n!=sec){ sec=n; due(agDue(plan(),n)); } } webTick(); { static uint8_t rev=0; if(rev!=knownRev){ rev=knownRev; setVals(); dirty=true; } } tick(); sndTick();   // ook als de webpagina een netwerk toevoegt of vergeet
 
  if(scr!=S_WEATHER) u.wxMark=WXM_NONE;
  if(wxTick()){ dirty=true; if(scr==S_WEATHER){ wxUi(); lastTouch=t; } }
  if(t-awake>=5000){ account((t-awake)/1000.f,(dark?28:28+LIGHT[cfg.light]*0.09f)+(scr==S_FACE?(faceMs()?640.f/faceMs():0):moving()&&scr==S_WEATHER&&u.wxState==WXS_OK&&!u.wxPage?8:0),rt.mScreen); awake=t; }
  if(dark&&anim){ anim=false; cpuFast(FAST_DRAW,false); }
  const bool gd=!dark&&guideTick(scr,t,!anim&&!todo&&!dim,guideQuiet()); static bool gFast=false; if(gd!=gFast){ gFast=gd; if(!anim) cpuFast(FAST_DRAW,gd); }   // labels in beweging: op volle snelheid
  if((dirty||anim)&&!dark){ const uint32_t n=millis(); const bool was=anim; static uint32_t lag=0; if(was||n-lastTouch<100) cpuFast(FAST_DRAW,true); dirty=false; lastDraw=n; drawnS=nowS(); u.ms=moving()?animMs():0;
    if(scr==S_WEATHER||(scr==S_FACE&&wxFace())) wxSaw(); if(scr==S_FACE&&wxFace()) wxUi(); guideClean(canvas); anim=uiShow(canvas,scr,u,n-lag,cfg.motion); guideDraw(canvas,u,cfg.motion); const uint32_t d=millis(); canvas.pushSprite(0,0); const uint32_t e=millis(); drawMs=d-n; pushMs=e-d; frames++;   // kost bijna niets, dus ook op de accu; niet als Beweging uit staat
    if(anim&&!was){ if(e-n>16) lag+=e-n-16; moved={}; } else if(was){ moved.n++; moved.ms+=e-n; if(e-n>moved.max) moved.max=e-n; } if(!anim&&!gd) cpuFast(FAST_DRAW,false); }   // het eerste beeld kost meer: beide schermen tekenen. Die tijd telt niet mee voor de beweging
  else if(gd){ guideClean(canvas); guideDraw(canvas,u,cfg.motion); canvas.pushSprite(0,0); }
  if(dark) ampOn=false; else if(scr!=S_FACE||M5.BtnA.isPressed()||M5.BtnB.isPressed()) ampOn=true;   // wie alleen op de klok kijkt, hoort toch niets
  if(dark){ if(!lamp.now) sndRest(); } else if(ampOn&&!anim&&!todo&&clicky()) sndWarm();   // vast aan, dan komt het tikje bij een druk op tijd
  if(hear){ if(dark||!clicky()) hear=false; else if(!sndReady()) sndWarm(); else { hear=false; guidePlay(GS_TICK); } }
  if(!anim&&(!dirty||dark)) calm(); if(!dark&&!anim&&!todo) autoTurn(t);
  if(dark&&castOn&&cfg.wrist&&!nightNow()){ static uint32_t p=0; int16_t v[3]; if(t-p>=100){ p=t; if(imuPoll(v)){ lightUp(); if(scr==S_CAST) lastTouch-=37000; } } }   // slaapt niet, dus de polsbeweging zelf lezen; Chromecast dan 8 s tonen in plaats van 45
  if(!onUsb&&u.bat<2&&scr!=S_PAIR&&scr!=S_ALARM&&!usbNow()) goSleep();   // een wekker mag eerst uitklinken
  t=millis(); if(onUsb) usbT=t; uint32_t idle=t-lastTouch,lim=OFFS[cfg.off]*1000; bool stay=anim||todo||(!dark&&guideBusy())||(coldBoot&&t<45000&&scr==S_FACE)||scr==S_PAIR||scr==S_ALARM||webSt!=WEB_OFF||u.busy||(scr==S_WEATHER&&wxRun)||pwrHeld()||(scr==S_MEMO&&u.memoState);
  if(scr!=S_FACE) lim=20000; if(scr==S_SOUND||scr==S_CHAN||(scr==S_TRACK&&follow)||(scr==S_GTV&&u.gtvState==0)) lim=120000; if(scr==S_COUNT) lim=CNT_STAY; if((scr==S_GTV&&u.gtvState==2)||scr==S_CAST) lim=45000; if(guideInfo()) lim=max<uint32_t>(lim,60000);
  const uint32_t end=guarding()?max<uint32_t>(lim,30000):lim; static uint32_t noDim=0;   // de wacht blijft wat langer aan
  if(cfg.motion&&!dark&&!stay&&idle+DIM_MS>end&&noDim!=lastTouch&&(guarding()||!onUsb)){ if(!dim){ if(!guarding()&&!castKeep()&&usbNow()) noDim=lastTouch; else { dim=true; lampTo(max(8,LIGHT[cfg.light]*15/100),400); } } }   // net aan de lader: niet dimmen, want hij gaat niet slapen
  else if(dim){ dim=false; if(!dark) lampTo(LIGHT[cfg.light],150); }
  if(!stay&&idle>lim){ if(guideInfo()) guideReset();
    if(guarding()){ if(!dark&&idle>30000){ dark=true; lampTo(0,FADE_MS); } const uint32_t m=GUARD_MIN[cfg.guardStop]*60000u; if(m&&!onUsb&&idle>=m&&t-usbT>=m&&!usbNow()){ guardDone=true; goSleep(); } }     // wacht loopt door met scherm uit, tot de tijd die je koos
    else if(onUsb){ if(!napping) lightUp(); if(scr!=S_FACE&&scr!=S_COUNT&&!(scr==S_POMO&&rt.pomo.run)) go(S_FACE); else if(idle>60000&&!napping) lampTo(20,600); }   // aan de lader: gedimde klok
    else if(castKeep()){ if(!dark){ if(scr!=S_CAST&&scr!=S_FACE&&scr!=S_COUNT&&!(scr==S_POMO&&rt.pomo.run)) go(S_FACE); int16_t v[3]; imuFit(); imuPoll(v); dark=true; lampTo(0,FADE_MS); } }   // verbonden blijven met het scherm uit
    else if(!usbNow()&&fadeOut()) goSleep(); }
  else if(!dark&&!dim) lampTo(LIGHT[cfg.light],WAKE_MS);
  delay(anim?1:lamp.now!=lamp.to?4:scr==S_MEMO||scr==S_SOUND||scr==S_PAIR||scr==S_LEARN||guideBusy()?2:dark&&castOn?40:12);
}
