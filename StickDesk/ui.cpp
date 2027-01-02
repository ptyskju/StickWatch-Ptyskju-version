#include "ui.h"
#include "unpack.h"
#include "fonts.h"
#include "nixie.h"
#include "fonts2.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <initializer_list>

// Kleurenthema's: achtergrond, tekst, gedempt, accent 1 en 2, twee vlakken met tekstkleur, analoge plaat, de vijf menukleuren, en goed en fout.
// De menukleuren vullen ook de zijbalk en grote knoppen van de apps. one: maar een tint, dus grafieken verschillen in helderheid, en goed is lichter en fout donkerder. s: de menukleuren voor tekst en grafieken op de achtergrond, alleen als m daar te licht of te donker voor is.
struct Theme { const char *nl,*en,*pl; uint32_t bg,fg,mut,a1,a2,pa,ia,pb,ib,dial,m[5],ok,bad; bool one; uint32_t s[5]; };
static const Theme THEMES[THEME_COUNT]={
 {"Origineel","Original","Oryginalny",0x101214,0xF4F1EA,0xA9B1B8,0xFF6B4A,0xF2C230,0xF2C230,0x14161A,0xB5330F,0xFFF3D6,0x17395C,{0x7CC4F2,0xBDA9F5,0xF5A9C4,0xF2C230,0xC9D3D6},0x7FE0B0,0xFF6B4A},
 {"Neon","Neon","Neon",0x0B0620,0xF3EDFF,0xA79BD0,0xFF3D9A,0x2BE4FF,0x2BE4FF,0x0B0620,0xE0187C,0xFFFFFF,0x1D0E4A,{0x2BE4FF,0xB18CFF,0xFF7AB8,0xF6F36B,0xCFC6F2},0x4DFFA6,0xFF5C5C},
 {"Zee","Ocean","Ocean",0x04161F,0xE9F8FA,0x86AEB8,0x35D6C4,0x7FD4FF,0x7FE3E0,0x04222B,0x0A5B7D,0xE9F8FA,0x07405A,{0x7FD4FF,0x8FB8FF,0x7FE3D0,0xCDEB9A,0xBCD6DC},0x7DE8A0,0xFF7D66},
 {"Bos","Forest","Las",0x0D150F,0xF1F3E4,0x9DAE98,0xA4D65E,0xE9C46A,0xCFE39B,0x15210F,0x2F6A3D,0xF1F3E4,0x1C4029,{0xA8D8B0,0xCBD98A,0xE8B48A,0xE9C46A,0xCAD2C0},0xA4D65E,0xF27A54},
 {"Vuur","Fire","Ogień",0x150805,0xFFF1E3,0xBF9C8B,0xFF7A1A,0xFFC93C,0xFFC93C,0x220C04,0xC22F0B,0xFFF1E3,0x56170A,{0xFFB36B,0xFF9A8A,0xFF8FA3,0xFFC93C,0xDCC9BE},0xB9D95F,0xFF5238},
 {"Papier","Paper","Papier",0xF1EDE2,0x1A1C1E,0x676B6C,0xCF2E3A,0x1F5FBF,0xFFFFFF,0x1A1C1E,0xCF2E3A,0xFFFFFF,0xE4DECB,{0x9CC7EE,0xC5B6F0,0xF2AFC6,0xF0C94A,0xCFD3D2},0x1C7340,0xC22733,false,{0x1F5FBF,0x6A4BB8,0xB0305F,0xA05000,0x565B5D}},
 {"Nachtrood","Night red","Nocna czerwień",0x000000,0xFF4A3A,0x9C2A20,0xFF4A3A,0xC2362A,0x8E1D14,0x000000,0x1C0504,0xFF4A3A,0x1A0403,{0xB8352A,0xB8352A,0xB8352A,0xB8352A,0xB8352A},0xFF7868,0xC2362A,true,{0xD94033,0xD94033,0xD94033,0xD94033,0xD94033}},
 {"Zwart-wit","Mono","Czarno-biały",0x000000,0xFFFFFF,0x9B9B9B,0xFFFFFF,0xBDBDBD,0xFFFFFF,0x000000,0x262626,0xFFFFFF,0x141414,{0xE8E8E8,0xD6D6D6,0xC4C4C4,0xF4F4F4,0xCCCCCC},0xFFFFFF,0x7A7A7A,true},
 {"LCARS","LCARS","LCARS",0x000000,0xFFF3E0,0xB8A08C,0xE8674A,0xFFB65C,0xFF9A2E,0x000000,0x9A5B8F,0xFFFFFF,0x1E1830,{0x99B4FF,0xCC99CC,0xFFBF99,0xFF9A2E,0xDDCCBB},0x9FD98A,0xFF5A4A},
 {"Oldschool","Oldschool","Oldschool",0x9DC51C,0x0F1508,0x0F1508,0x0F1508,0x0F1508,0x9DC51C,0x0F1508,0x0F1508,0x9DC51C,0x9DC51C,{0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C},0x0F1508,0x0F1508,true,{0x0F1508,0x0F1508,0x0F1508,0x0F1508,0x0F1508}}};   // twee tinten, zie pixel.h
static Theme oldInv;                                     // Oldschool omgekeerd, voor een gekozen rij
static const Theme* th=&THEMES[0]; static uint8_t zf=0;
static bool old(){ return th==&THEMES[THEME_OLD]||th==&oldInv; }
const char* themeName(int i){ const Theme& t=THEMES[i%THEME_COUNT]; return TR(t.nl,t.en,t.pl); }
static uint32_t mix(uint32_t a,uint32_t b,int p){ uint32_t o=0; for(int k=0;k<24;k+=8) o|=(uint32_t)((((a>>k)&255)*(100-p)+((b>>k)&255)*p)/100)<<k; return o; }
// De kleuren van het menu en de apps, afgeleid van het thema. De wijzerplaten gebruiken th zelf.
static struct { uint32_t s[5],line,dim,btn,d[3]; } pal;   // d: drie reeksen in een grafiek
#define BG (th->bg)
#define FG (th->fg)
#define MUT (th->mut)
#define OK (th->ok)
#define CRED (th->bad)
#define LINE (pal.line)
#define DIM (pal.dim)
#define BTN (pal.btn)
#define CBLU (pal.s[0])
#define LIL (pal.s[1])
#define PNK (pal.s[2])
#define YEL (pal.s[3])
#define GRY (pal.s[4])
static void setTheme(const Theme* n){ th=n; for(int i=0;i<5;i++) pal.s[i]=th->s[i]?th->s[i]:th->m[i]; LINE=mix(BG,FG,14); BTN=mix(BG,FG,13); DIM=mix(BG,FG,28);
  pal.d[0]=th->one?FG:YEL; pal.d[1]=th->one?mix(BG,FG,75):CBLU; pal.d[2]=th->one?mix(BG,FG,50):MUT; }
static float lum(uint32_t v){ float o=0; static const float f[3]={.0722f,.7152f,.2126f}; for(int k=0;k<3;k++){ float q=(v>>k*8&255)/255.f; o+=f[k]*q*q; } return o+.05f; }   // bij benadering
static uint32_t on(uint32_t v){ float l=lum(v),a=lum(BG),b=lum(FG); auto q=[&](float x){ return x>l?x/l:l/x; }; return q(a)>=q(b)?BG:FG; }   // leesbaar op vlak v: achtergrond- of tekstkleur
enum Ico { I_WIFI, I_SHIELD, I_BARS, I_BT, I_TAG, I_REMOTE, I_EAR, I_MIC, I_SHOE, I_SW, I_TIMER, I_BAT, I_SET, I_POWER, I_VP, I_VM, I_MUTE, I_BRON, I_LEER, I_HOME, I_BACK, I_OK, I_PLAY, I_LEFT, I_UP, I_DOWN, I_RIGHT, I_GTV, I_POMO, I_CAST, I_DICE, I_WEATHER, I_COUNT };   // de laatste vijf staan niet in het lettertype, zie tomato(), castIcon(), die(), wxIcon() en clicker()

uint8_t gLang=0;
const char* fontName(int i){ return ZNAME[gLang][i%ZCOUNT]; }
int fontCount(){ return ZCOUNT; }
const char* faceName(int i){ static const char* const n[LANG_COUNT][FACE_COUNT]={{"Rev counter","Block","Analog","Nixie","Horizon","Digital","Rings","Sunset","Words","Twin console","Systems","Standby"},{"Toeren","Blok","Analoog","Nixie","Horizon","Digitaal","Ringen","Zonsondergang","Woorden","Dubbele console","Systemen","Stand-by"},{"Obrotomierz","Bloki","Analogowa","Nixie","Horyzont","Cyfrowa","Pierścienie","Zachód słońca","Słowa","Podwójna konsola","Systemy","Czuwanie"}}; return n[gLang][i%FACE_COUNT]; }
static const char* const MENU_T[LANG_COUNT][MENU_COUNT]={{"Wi-Fi scan","Wi-Fi guard","Channels","BT scan","Trackers","Google TV","Chromecast","Infrared","Sound","Memo","Weather","Steps","Stopwatch","Timer","Pomodoro","Counter","Dice","Battery","Settings"},{"Wifi-scan","Wifi-wacht","Kanalen","BT-scan","Trackers","Google TV","Chromecast","Infrarood","Geluid","Memo","Weer","Stappen","Stopwatch","Timer","Pomodoro","Teller","Dobbelen","Batterij","Instellingen"},{"Skan Wi-Fi","Wi-Fi guard","Kanały","Skan BT","Trackery","Google TV","Chromecast","Podczerwień","Hałas","Memo","Pogoda","Kroki","Stoper","Minutnik","Pomodoro","Licznik","Kości","Bateria","Ustawienia"}};
static const char* const SET_T[LANG_COUNT][SET_COUNT]={{"Theme","Digits","Background","Motion","Brightness","Screen off after","Auto rotate","Rotate screen","Raise to wake","Red at night","Night mode","Sound","Sound style","Alarm","Alarm time","Clock","Time sync","Language","Trackers","TV brand","Temperature","Wind speed","Buttons","Shortcut","Key sounds","Button tips","Location","Web","Pair Wi-Fi","Saved Wi-Fi"},{"Thema","Cijfers","Achtergrond","Beweging","Licht","Scherm uit na","Autom. draaien","Scherm draaien","Optillen wekt","Nachtrood","Nachtrust","Geluid","Geluidsstijl","Wekker","Wektijd","Klok","Tijdsync","Taal","Trackers","Tv-merk","Temperatuur","Windsnelheid","Knoppen","Sneltoets","Knopgeluid","Knoppenuitleg","Plaats","Web","Wifi koppelen","Bewaarde wifi"},{"Motyw","Cyfry","Tło","Animacja","Jasność","Wygaszanie po","Autoobrót","Obrót ekranu","Budzenie gestem","Czerwień nocą","Tryb nocny","Dźwięk","Styl dźwięku","Budzik","Godzina budzika","Zegar","Synchr. czasu","Język","Trackery","Marka TV","Temperatura","Wiatr","Przyciski","Skrót","Dźwięk klawiszy","Podpowiedzi","Położenie","Web","Połącz z Wi-Fi","Zapisane Wi-Fi"}};
#define MENU_NAMES MENU_T[gLang]
#define SET_NAMES SET_T[gLang]
const char* menuName(int i){ return MENU_NAMES[i%MENU_COUNT]; }
const char* setName(int i){ return SET_NAMES[i%SET_COUNT]; }
const char* tvBrand(int i){ static const char* const n[TV_BRANDS]={"Samsung","LG","Sony","Philips","Panasonic","Toshiba","Hisense"}; return n[i%TV_BRANDS]; }
int menuStep(uint32_t hide,int from,int dir){ int i=from; do i=(i+dir+MENU_COUNT)%MENU_COUNT; while(i!=MENU_COUNT-1&&(hide>>i&1)); return i; }
int faceStep(uint16_t hide,int from,int dir){ for(int n=1;n<FACE_COUNT;n++){ int i=(from+n*dir+FACE_COUNT)%FACE_COUNT; if(!(hide>>i&1)) return i; } return from; }
uint32_t themeWeb(int i,int k){ const Theme& t=THEMES[i%THEME_COUNT]; const uint32_t c[4]={t.bg,t.fg,t.a1,t.a2}; return k<4?c[k]:k<9?t.m[k-4]:t.one?t.m[3]:t.a1; }
const char* setOpt(int set,int v){                        // de tekst bij stand v van een instelling met meer dan aan/uit
  static const char* const MOT[LANG_COUNT][3]={{"off","on","on charger"},{"uit","aan","aan de lader"},{"wył.","wł.","przy ładowaniu"}}; static const char* const LI[4]={"20%","40%","70%","100%"}; static const char* const OF[3]={"5 s","10 s","20 s"};
  static const char* const WR[LANG_COUNT][4]={{"off","normal","sensitive","extra"},{"uit","normaal","gevoelig","extra"},{"wył.","normalne","czułe","maks."}}; static const char* const SN[LANG_COUNT][3]={{"off","soft","normal"},{"uit","zacht","normaal"},{"wył.","cichy","normalny"}};
  switch(set){ case SET_THEME: return themeName(v); case SET_FONT: return fontName(v); case SET_BG: return bgName(v); case SET_MOTION: return MOT[gLang][v%3]; case SET_LIGHT: return LI[v&3]; case SET_OFF: return OF[v%3];
    case SET_WRIST: return WR[gLang][v&3]; case SET_ROT: { static const char* const RO[4]={"0°","270°","180°","90°"};   /* de stand telt linksom, de naam rechtsom */ return RO[v&3]; } case SET_SOUND: return SN[gLang][v%3]; case SET_STYLE: return v?"Oldschool":themeName(0); case SET_CLOCK: return v?TR("12 uur","12 h","12 h"):TR("24 uur","24 h","24 h"); case SET_TEMP: return v?"°F":"°C"; case SET_WIND: return v==WU_MPH?"mph":v==WU_MS?"m/s":TR("km/u","km/h","km/h"); case SET_LANG: return v==LANG_PL?"Polski":v==LANG_NL?"Nederlands":"English"; case SET_KEYS: return v==KEYS_GUIDE?"default":v==KEYS_LAUNCHER?"launcher":"classic"; case SET_HOLD: return !v?TR("geen","none","brak"):MENU_MISSING>>(v-1)&1?"":menuName(v-1); default: return ""; } }
enum { COL_ACC=5 };
static const uint8_t MENU_COL[MENU_COUNT]={0,0,0,1,1,2,2,2,2,2,3,3,3,3,COL_ACC,COL_ACC,3,4,4};   // menukleur van het thema, of COL_ACC: accentkleur 1. Gelijk aan MC in web/settings.html
static uint32_t menuCol(int i){ const int k=MENU_COL[i]; return k<COL_ACC?th->m[k]:th->one?th->m[3]:th->a1; }   // tegel in het menu en balk van de app: altijd dezelfde kleur, want de een vouwt open tot de ander. Een thema van een kleur houdt al zijn tegels gelijk
static const uint8_t MENU_ICO[MENU_COUNT]={I_WIFI,I_SHIELD,I_BARS,I_BT,I_TAG,I_GTV,I_CAST,I_REMOTE,I_EAR,I_MIC,I_WEATHER,I_SHOE,I_SW,I_TIMER,I_POMO,I_COUNT,I_DICE,I_BAT,I_SET};
static const char* const DAY_T[LANG_COUNT][7]={{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"},{"zo","ma","di","wo","do","vr","za"},{"nd","pn","wt","śr","cz","pt","sb"}};
#define DAY DAY_T[gLang]
static const char* const MON_T[LANG_COUNT][12]={{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},{"jan","feb","mrt","apr","mei","jun","jul","aug","sep","okt","nov","dec"},{"sty","lut","mar","kwi","maj","cze","lip","sie","wrz","paź","lis","gru"}};
#define MON MON_T[gLang]

struct Fnt { lgfx::VLWfont f; lgfx::PointerWrapper w; const uint8_t* z; uint32_t zn,n; bool ok;
  const lgfx::IFont* get(){ if(!ok){ uint8_t* b=unpack(z,zn,n); if(!b) return &fonts::Font0; w.set(b,n); ok=f.loadFont(&w); if(!ok) return &fonts::Font0; } return &f; } };   // pas uitpakken als hij nodig is
#define FONTS(X) X(F16) X(F18) X(F20) X(F25) X(D23) X(M36) X(D56) X(D102) X(IC20) X(IC28) X(IC25) X(IC70)
#define X(n) static Fnt n;
FONTS(X)
ZFONTS(X)
#undef X
#define X(n) &n,
static Fnt& D66=Z0M;                      // zelfde cijfers
static Fnt* const ZF[]={ ZFONTS(X) };
#undef X
enum Al { L, C_, R_ };
static int T(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col=FG,Al a=L); static uint32_t K(Cv& c,uint32_t v); static void R(Cv& c,int x,int y,int w,int h,uint32_t v); static void hhmm(char* h,char* m,const Ui& u);
struct Val { const char* name; char v[20], full[32]; float p; bool dim; }; static Val val(const Ui& u,uint8_t p); static uint8_t sl(const Ui& u,int i); static bool hasIcon(uint8_t p);
#include "pixel.h"
static Fnt& Zn(int i){ return old()?OZ[i]:*ZF[zf*4+i]; }
static Fnt& Zs(){ return Zn(0); }
static Fnt& Zm(){ return Zn(1); }
static Fnt& Zx(){ return Zn(2); }
static Fnt& Zb(){ return Zn(3); }
static int zh(int i){ return old()?OZH[i]:ZH[zf][i]; }   // hoogte van de cijfers
void uiInit() {
#define X(q) q.z=q##_z; q.zn=sizeof q##_z; q.n=q##_n;
  FONTS(X)
  ZFONTS(X)
#undef X
}
static int wrap(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col,int w,int lh,Al a=L,int maxL=9,bool draw=true);   // in portrait.h
static Fnt& fit(Cv& c,const char* s,int w,std::initializer_list<Fnt*> f);   // de eerste letter waarin s past; in portrait.h
static int T(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col,Al a) { if(old()) return otext(c,x,y,s,f,col,a);
  c.setFont(f.get()); c.setTextColor(c.color888(col>>16,col>>8&255,col&255));
  c.setTextDatum(a==L?lgfx::baseline_left:a==C_?lgfx::baseline_center:lgfx::baseline_right);
  return c.drawString(s,x,y);
}
static int W(Cv& c,const char* s,Fnt& f){ if(old()) return owid(s,f); c.setFont(f.get()); return c.textWidth(s); }
// Kort een tekst in tot hij past.
static void TF(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col,int maxW,Al a=L) {
  char b[48]; strncpy(b,s,47); b[47]=0; for(char* q=b;(q=strstr(q,"’"));){ *q++='\''; memmove(q,q+2,strlen(q+2)+1); }   // de krul in "Jan’s iPhone" zit niet in de lettertypen
  if (W(c,b,f)>maxW) { int n=strlen(b);
    while(n>1){ do{ n--; }while(n>0 && (b[n]&0xC0)==0x80); b[n]=0; char t[52]; snprintf(t,52,"%s…",b); if(W(c,t,f)<=maxW){ T(c,x,y,t,f,col,a); return; } } }
  T(c,x,y,b,f,col,a);
}
static uint32_t K(Cv& c,uint32_t v){ return c.color888(v>>16,v>>8&255,v&255); }
static void R(Cv& c,int x,int y,int w,int h,uint32_t v){ if(w>0&&h>0) c.fillRect(x,y,w,h,K(c,v)); }
static void tomato(Cv& c,float x,float y,float s,uint32_t v){ uint32_t k=K(c,v); auto p=[&](float q){ return s*q/70; };   // s = hoogte en breedte
  c.fillSmoothCircle((int)(x+p(25)),(int)(y+p(44)),(int)p(21),k); c.fillSmoothCircle((int)(x+p(45)),(int)(y+p(44)),(int)p(21),k); c.fillRect((int)(x+p(25)),(int)(y+p(25)),(int)p(21),(int)p(40),k);
  auto leaf=[&](float dx,float dy){ c.fillTriangle((int)(x+p(35-dy/3)),(int)(y+p(20+dx/6)),(int)(x+p(35+dy/3)),(int)(y+p(20-dx/6)),(int)(x+p(35+dx)),(int)(y+p(20-dy)),k); }; leaf(-19,8); leaf(19,8); leaf(3,17); }
static void castIcon(Cv& c,float x,float y,float s,uint32_t v){ uint32_t k=K(c,v); auto p=[&](float q){ return s*q/70; }; float w=p(2.6f);   // scherm met golven linksonder
  auto l=[&](float a,float b,float d,float e){ c.drawWideLine(x+p(a),y+p(b),x+p(d),y+p(e),w,k); }; l(6,22,6,13); l(6,13,64,13); l(64,13,64,57); l(64,57,43,57); c.fillSmoothCircle((int)(x+p(8)),(int)(y+p(55)),(int)(p(4)+.5f),k);
  for(int r=16;r<=28;r+=12) for(int i=0;i<8;i++){ float a=i*(float)M_PI/16,b=(i+1)*(float)M_PI/16; l(6+r*sinf(a),57-r*cosf(a),6+r*sinf(b),57-r*cosf(b)); } }
static void die(Cv& c,int x,int y,int s,int n,uint32_t col,uint32_t hole){   // dobbelsteen met n ogen, linksboven op x,y
  static const uint8_t P[7]={0,1,2,3,6,7,14}; c.fillSmoothRoundRect(x,y,s,s,(s*13+50)/100,K(c,col)); int m=s/2,d=(s*27+50)/100,r=(s*19+100)/200; if(r<1) r=1;   // bit 0 midden, 1 en 2 de twee diagonalen, 3 de zijkanten
  auto dot=[&](int a,int b){ c.fillSmoothCircle(x+m+a*d,y+m+b*d,r,K(c,hole)); }; if(P[n%7]&1) dot(0,0); if(P[n%7]&2){ dot(-1,-1); dot(1,1); } if(P[n%7]&4){ dot(1,-1); dot(-1,1); } if(P[n%7]&8){ dot(-1,0); dot(1,0); } }
static void wxIcon(Cv& c,float x,float y,float s,uint8_t code,bool night,uint32_t ink,uint32_t bg){ if(old()&&s>20){ oico(c,(int)(x+s/2),(int)(y+s/2),pxWx(code,night),s>60?3:1,ink); return; } const uint32_t k=K(c,ink),b=K(c,bg); auto p=[&](float q){ return s*q/70; };   // het weer buiten
  auto disc=[&](float X,float Y,float r,uint32_t v){ c.fillSmoothCircle((int)(x+p(X)+.5f),(int)(y+p(Y)+.5f),(int)(p(r)+.5f),v); };
  auto sun=[&](float X,float Y,float r){ disc(X,Y,r,k); for(int i=0;i<8;i++){ float a=i*(float)M_PI/4,q=r*1.42f,e=r*1.85f; c.drawWideLine(x+p(X+cosf(a)*q),y+p(Y+sinf(a)*q),x+p(X+cosf(a)*e),y+p(Y+sinf(a)*e),p(2.6f),k); } };
  auto moon=[&](float X,float Y,float r){ disc(X,Y,r,k); disc(X+r*.52f,Y-r*.38f,r*.86f,b); };
  auto cloud=[&](float X,float Y,float g,uint32_t v){ disc(X+15,Y+25,11+g,v); disc(X+30,Y+17,15+g,v); disc(X+45,Y+26,10+g,v); c.fillRect((int)(x+p(X+15)),(int)(y+p(Y+20)),(int)p(30),(int)(p(16+g)+.5f),v); };
  if(code==WX_CLEAR){ if(night) moon(35,35,25); else sun(35,35,16); return; }
  if(code==WX_PARTLY){ if(night) moon(47,24,17); else sun(47,24,12); cloud(4,25,4,b); cloud(4,25,0,k); return; }
  if(code==WX_CLOUDY){ cloud(5,16,0,k); return; } cloud(5,4,0,k);
  if(code==WX_FOG){ for(int i=0;i<2;i++) c.drawWideLine(x+p(8+i*6),y+p(50+i*10),x+p(62-i*6),y+p(50+i*10),p(2.6f),k); return; }
  if(code==WX_STORM){ auto tri=[&](float a,float d,float e,float f,float g,float h){ c.fillTriangle((int)(x+p(a)),(int)(y+p(d)),(int)(x+p(e)),(int)(y+p(f)),(int)(x+p(g)),(int)(y+p(h)),k); }; tri(38,44,24,58,36,58); tri(46,54,33,54,30,70); return; }
  for(int i=0;i<3;i++){ const float X=19+i*16,Y=i==1?58:51; if(code==WX_SNOW) disc(X,Y+2,4,k); else c.drawWideLine(x+p(X+2),y+p(Y-3),x+p(X-3),y+p(Y+(code==WX_RAIN?9:3)),p(2.8f),k); } }
static void clicker(Cv& c,int x,int y,bool big,uint32_t col,uint32_t hole){ auto box=[&](int X,int Y,int w,int h,int r,uint32_t v){ c.fillSmoothRoundRect(x+X,y+Y,w,h,r,K(c,v)); };   // handteller: knop voor de duim en een venster met de stand
  if(big){ box(22,1,26,9,4,col); R(c,x+30,y+8,10,9,col); box(3,15,64,52,17,col); box(9,21,52,40,11,hole); T(c,x+35,y+53,"07",M36,col,C_); }
  else { box(8,0,12,3,1,col); R(c,x+12,y+3,4,3,col); box(1,5,26,22,7,col); box(3,7,22,18,5,hole); T(c,x+14,y+22,"07",F18,col,C_); } }
static void I(Cv& c,int x,int y,Ico i,Fnt& f,uint32_t col){ if(old()&&&f!=&IC20) if(const int k=pxAny(i); k>=0){ const int s=&f==&IC70?35:&f==&IC25?12:14; oico(c,x+s,y+s,k,s==35?3:1,col); return; } if(i==I_COUNT){ auto b=c.readPixelRGB(x,y); clicker(c,x,y,&f==&IC70,col,b.r<<16|b.g<<8|b.b); return; } if(i==I_WEATHER){ auto b=c.readPixelRGB(x,y); wxIcon(c,x,y,&f==&IC70?70:28,WX_PARTLY,false,col,b.r<<16|b.g<<8|b.b); return; } if(i==I_DICE){ bool big=&f==&IC70; auto b=c.readPixelRGB(x,y); die(c,x+(big?6:3),y+(big?6:3),big?58:22,5,col,b.r<<16|b.g<<8|b.b); return; } if(i==I_CAST){ castIcon(c,x,y,&f==&IC70?70:28,col); return; } if(i==I_POMO){ tomato(c,x,y,&f==&IC70?70:28,col); return; } char s[2]={(char)(65+i),0}; c.setFont(f.get()); c.setTextColor(K(c,col)); c.setTextDatum(lgfx::top_left); c.drawString(s,x,y); }
static void bar(Cv& c,int x,int y,int w,int h,float p,uint32_t col){ if(p<0)p=0; if(p>1)p=1; if(old()){ if(h<5){ y-=1; h=5; } R(c,x,y,w,h,FG); const int g=h>6?2:1; R(c,x+1,y+1,w-2,h-2,BG); R(c,x+g,y+g,(int)((w-2*g)*p+.5f),h-2*g,FG); return; } R(c,x,y,w,h,LINE); R(c,x,y,(int)(w*p+.5f),h,col); }
static void seg(Cv& c,float x0,float y0,float x1,float y1,float r,uint32_t col){ c.drawWideLine(x0,y0,x1,y1,r,K(c,col)); }
static void thou(char* b,uint32_t v){ if(v>=1000) sprintf(b,TR("%u.%03u","%u,%03u","%u %03u"),(unsigned)(v/1000),(unsigned)(v%1000)); else sprintf(b,"%u",(unsigned)v); }
static int H12(const Ui& u,int h){ return u.h12?(h+11)%12+1:h; }
static void hhmm(char* h,char* m,const Ui& u){ if(u.timeOk){ sprintf(h,u.h12?"%d":"%02d",H12(u,u.now.tm_hour)); sprintf(m,"%02d",u.now.tm_min);} else { strcpy(h,"--"); strcpy(m,"--"); } }
static void date(char* b,const Ui& u){ if(u.timeOk) sprintf(b,"%s %d %s",DAY[u.now.tm_wday%7],u.now.tm_mday,MON[u.now.tm_mon%12]); else strcpy(b,TR("geen tijd","no time","brak godziny")); }
static void railBar(Cv& c,const Ui& u,Ico i,uint32_t col){ if(old()){ const int k=pxIcon(i); orail(c,u,k<0?-2:k,col==CRED&&i!=I_SET); if(k<0) I(c,4,4,i,IC28,FG); return; } char h[4],m[4]; hhmm(h,m,u); uint32_t k=on(col); R(c,0,0,36,135,col); I(c,4,7,i,IC28,k); T(c,18,106,h,D23,k,C_); T(c,18,127,m,D23,k,C_); }
static void rail(Cv& c,const Ui& u,Ico i,uint32_t col){ c.fillScreen(K(c,BG)); railBar(c,u,i,col); }
static void sig(Cv& c,int x,int y,int rssi){ int n=rssi>-55?4:rssi>-67?3:rssi>-78?2:1; for(int j=0;j<4;j++){ int h=6+j*5; if(old()&&j>=n) h=2; R(c,x+(int)(j*6.5f),y-h,5,h,j<n||old()?FG:DIM);} }
static void batTxt(char* b,const Ui& u){ sprintf(b,"%u%%",u.bat); }
static uint32_t batCol(const Ui& u,uint32_t n){ return th==&THEMES[THEME_RED]||old()?n:u.charging?0x7FE0B0:u.bat<=15?0xFF6B4A:n; }

const char* bgName(int i){ static const char* const n[LANG_COUNT][BG_COUNT]={{"Off","Stars","Waves","Snow","Code rain","Aurora"},{"Uit","Sterren","Golven","Sneeuw","Coderegen","Noorderlicht"},{"Brak","Gwiazdy","Fale","Śnieg","Deszcz kodu","Zorza"}}; return n[gLang][i%BG_COUNT]; }
static bool bgFace(uint8_t f){ return f==FACE_TOEREN||f==FACE_DIGI||f==FACE_RINGEN||f==FACE_WOORD; }
int uiAnimated(const Ui& u,bool tall){ if(u.face==FACE_HORIZON||u.face==FACE_RETRO||(u.bg&&bgFace(u.face))) return 80;
  if(u.wxState==WXS_OK) for(int i=0;i<SLOTS;i++){ const Slot& s=SLOT[u.face][i]; if((tall?s.tall:s.land).w&&u.slot[u.face][i]==P_DOG) return DOG_STEP; } return 0; }   // de hond alleen heeft maar twee standen: vaker tekenen kost voor niets stroom
static uint32_t rnd(uint32_t x){ x^=x>>15; x*=0x2C1B3C6Du; x^=x>>12; x*=0x297A2D39u; return x^(x>>15); }
// Bewegende achtergrond in de kleuren van het thema. Alles volgt uit u.ms, er wordt niets onthouden.
static void backdrop(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->bg)); const float t=u.ms/1000.f; const int w=c.width(),h=c.height(); const bool tall=h>w;
  switch(u.bg){
    case BG_STERREN: for(int i=0;i<46;i++){ uint32_t q=rnd(i*77+5); int d=i%3,span=(tall?h:w)+20; const float at=(q%(span*10))/10.f,go=fmodf(t*(6+d*9),span); float x,y; if(tall){ x=(q>>12)%w; y=fmodf(at+go,span)-10; } else { x=fmodf(at+span-go,span)-10; y=(q>>12)%h; }   /* liggend drijven ze naar links, staand vallen ze */ uint32_t k=K(c,mix(th->bg,i%7?th->fg:th->a2,24+d*17)); if(d==2) c.fillRect((int)x,y,2,2,k); else c.drawPixel((int)x,y,k); } break;
    case BG_GOLVEN: { const float f1=tall?.034f:.026f,f2=tall?.015f:.011f,a1=tall?11:9,a2=tall?8:7; const int y0=tall?130:62,dy=tall?36:25; for(int n=0;n<3;n++){ uint32_t k=K(c,mix(th->bg,n==1?th->a2:th->a1,10+n*7)); for(int x=0;x<w;x+=2){ int y=(int)(y0+n*dy+sinf(x*f1+t*(.9f+n*.35f)+n*2)*a1+sinf(x*f2-t*.6f+n)*a2); c.fillRect(x,y,2,h-y,k); } } break; }
    case BG_SNEEUW: for(int i=0;i<42;i++){ uint32_t q=rnd(i*131+9); int d=i%3,span=h+15; float y=fmodf((q>>8)%span+t*(12+d*9),span)-8,x=q%w+sinf(t*(.7f+d*.2f)+i)*6; uint32_t k=K(c,mix(th->bg,th->fg,20+d*14)); if(d) c.fillSmoothCircle((int)x,(int)y,d,k); else c.fillRect((int)x,(int)y,2,2,k); } break;
    case BG_CODE: { const int l0=tall?9:6,x0=(w%10+4)/2,rows=h/8; for(int i=0;i<w/10;i++){ uint32_t q=rnd(i*53+3); float v=24+q%34; int len=l0+(q>>9)%l0,span=h+len*8,head=(int)fmodf((q>>14)%span+t*v,span)/8; for(int j=0;j<len;j++){ int row=head-j; if(row<0||row>rows) continue; uint32_t g=rnd(i*97+row*31+(j?0:(uint32_t)(t*6))); uint32_t k=K(c,mix(th->bg,j?th->a1:th->fg,j?28*(len-j)/len:30)); int x=i*10+x0,y=row*8; for(int b=0;b<6;b++) if(g>>b&1||b==(int)(g>>8)%6) c.fillRect(x+(b&1)*3,y+(b>>1)*2,2,2,k); } } break; }
    case BG_LICHT: { const float f1=tall?.028f:.021f,f2=tall?.06f:.047f,f3=tall?.08f:.06f,f4=tall?.022f:.015f; const int fade=tall?14:10; for(int x=0;x<w;x+=3){ float a=sinf(x*f1+t*.5f)+sinf(x*f2-t*.8f)*.6f,g=.55f+.45f*sinf(x*f3+t*1.1f+a); int top=(int)(tall?56+a*18:34+a*14),hh=tall?104+(int)(a*14):58+(int)(a*10); uint32_t col=mix(th->a1,th->m[1],(int)(50+45*sinf(x*f4+t*.4f))); for(int j=0;j<hh;j+=4){ float f=j<fade?j/(float)fade:1-(j-fade)/(float)hh; int y=top+hh-10-j; if(y>-4) c.fillRect(x,y,3,4,K(c,mix(th->bg,col,(int)(34*f*g)))); } } break; }
  }
}
// De eerstvolgende zonsopkomst of -ondergang: het tijdstip in minuten en wat het is.
static int sunNext(const Ui& u,const char*& name){ int l=u.now.tm_hour*60+u.now.tm_min; bool set=l>=u.sunriseMin&&l<u.sunsetMin; name=set?TR("Zon onder","Sunset","Zachód"):TR("Zon op","Sunrise","Wschód"); return ((set?u.sunsetMin:u.sunriseMin)+1440)%1440; }

// ---- Vakken en stukjes ------------------------------------------------------
const Slot SLOT[FACE_COUNT][SLOTS]={
 /* Toeren */ {{K_GAUGE,P_SEC,{4,10,120,118},{5,4,125,118}},{K_DOG,P_DATE,{134,59,103,26},{6,168,123,26}},{K_TEXT,P_BAT,{132,82,105,25},{4,190,127,23}},{K_TEXT,P_STEPS,{132,107,105,25},{4,214,127,24}}},
 /* Blok */ {{K_DOG,P_DATE,{4,108,112,25},{4,94,127,24}},{K_DOG,P_BAT,{124,108,112,25},{4,214,127,24}}},
 /* Analoog */ {{K_DOG,P_WDAY,{26,56,72,24},{20,172,95,23}},{K_DOG,P_MON,{142,56,72,24},{20,40,95,23}},{K_TEXT,P_NONE,{84,90,72,20},{20,196,95,20}}},
 /* Nixie */ {},
 /* Horizon */ {{K_TEXT,P_DATE,{4,64,130,24},{4,59,80,22}},{K_DOG,P_SUN,{4,113,130,21},{4,214,127,24}},{K_TEXT,P_BAT,{142,113,94,21},{84,59,48,22}}},
 /* Digitaal */ {{K_DOG,P_DM,{162,4,74,24},{4,30,76,22}},{K_GAUGE,P_SEC,{5,103,230,11},{4,207,127,10}},{K_TEXT,P_STEPS,{4,115,70,19},{3,218,66,20}},{K_TEXT,P_SUN,{76,115,110,19},{70,218,62,20}},{K_TEXT,P_BAT,{187,115,49,19},{79,30,53,22}}},
 /* Ringen */ {{K_GAUGE,P_STEPS,{130,76,107,19},{4,187,127,17}},{K_GAUGE,P_DAY,{130,95,107,19},{4,204,127,17}},{K_GAUGE,P_BAT,{130,114,107,19},{4,221,127,17}},{K_DOG,P_DATE,{132,53,105,22},{4,167,127,20}}},
 /* Zonsondergang */ {{K_DOG,P_DATE,{0,112,118,23},{0,215,86,25}},{K_DOG,P_BAT,{122,112,118,23},{87,215,48,25}}},
 /* Woorden */ {{K_DOG,P_DATE,{6,112,112,22},{4,215,78,23}},{K_DOG,P_BAT,{122,112,114,22},{79,215,53,23}}},
 /* Dubbele console */ {{K_DOG,P_STEPS,{52,84,62,50},{35,175,99,21}},{K_DOG,P_SUN,{115,84,62,50},{35,197,99,21}},{K_DOG,P_ALARM,{178,84,62,50},{35,219,99,21}},{K_SMALL,P_SEC,{0,86,42,24},{0,140,34,26}},{K_SMALL,P_BAT,{0,111,42,24},{0,0,34,29}}},
 /* Systemen */ {{K_GAUGE,P_STEPS,{99,0,141,25},{0,120,135,29}},{K_GAUGE,P_BAT,{99,27,141,26},{0,150,135,29}},{K_GAUGE,P_DAY,{99,55,141,26},{0,180,135,29}},{K_GAUGE,P_SEC,{99,83,141,26},{0,210,135,29}},{K_DOG,P_DATE,{99,112,141,23},{0,0,0,0}},{K_DOG,P_SUN,{0,0,0,0},{84,73,51,36}}},
 /* Standby */ {{K_GAUGE,P_STEPS,{0,0,26,135},{0,30,25,140}},{K_GAUGE,P_BAT,{214,0,26,135},{110,30,25,140}},{K_TEXT,P_NONE,{33,0,174,28},{0,2,135,30}},{K_TEXT,P_DATE,{33,82,174,26},{26,160,83,50}},{K_TEXT,P_NONE,{33,109,174,26},{0,212,135,28}}},
};
bool pieceFits(uint8_t p,uint8_t k){ if(k==K_GAUGE) return (p>=P_STEPS&&p<=P_TEMP)||p==P_RAIN; if(k==K_SMALL) return p==P_NONE||p==P_BAT||p==P_DAY||p==P_SEC||p==P_TEMP||p==P_MON||p==P_LEFT||p==P_WEEK||p==P_FEEL||p==P_RAIN; return p<P_COUNT&&(p!=P_DOG||k==K_DOG); }
bool pieceWx(uint8_t p){ return p==P_TEMP||p==P_HILO||p==P_FEEL||p==P_WIND||p==P_RAIN||p==P_DOG; }
uint8_t pieceGroup(uint8_t p){ return p==P_NONE?PG_NONE:p==P_SUN||pieceWx(p)?PG_WX:p==P_STEPS||p==P_ALARM?PG_APPS:p==P_BAT||p==P_LEFT?PG_BAT:PG_TIME; }
const char* pieceName(uint8_t p){ static const char* const N[LANG_COUNT][P_COUNT]={{"Empty","Steps","Battery","Day","Seconds","Sun","Temperature","Date","Weekday","Day and month","Month","Alarm","High and low","Battery days","Week","Feels like","Wind","Chance of rain","Weather dog"},{"Leeg","Stappen","Accu","Dag","Seconden","Zon","Temperatuur","Datum","Weekdag","Dag en maand","Maand","Wekker","Hoog en laag","Accudagen","Week","Voelt als","Wind","Kans op regen","Weerhond"},{"Puste","Kroki","Bateria","Doba","Sekundy","Słońce","Temperatura","Data","Dzień tygodnia","Dzień i miesiąc","Miesiąc","Budzik","Maks. i min.","Dni baterii","Tydzień","Odczuwalna","Wiatr","Szansa opadów","Pies pogodowy"}}; return N[gLang][p%P_COUNT]; }
void slotsReset(uint8_t s[FACE_COUNT][SLOTS]){ for(int f=0;f<FACE_COUNT;f++) for(int i=0;i<SLOTS;i++) s[f][i]=SLOT[f][i].def; }
static uint8_t sl(const Ui& u,int i){ const uint8_t p=u.slot[u.face][i]; const Slot& s=SLOT[u.face][i]; return pieceFits(p,s.kind)?p:s.def; }   // een stukje dat hier niet past, wordt het standaardstukje
static bool timerOrAlarm(char* b,const Ui& u,const char*& name);
static void degTxt(char* b,const Ui& u,int t); static int windIn(const Ui& u,int kmh);
static void dog(Cv& c,const Ui& u,int mid,int foot,uint32_t none);
static bool wxHas(const Ui& u,int page){ return u.wxState==WXS_OK&&u.wx.has>>page&1; }
// Val: korte waarde, tekst die zonder naam te begrijpen is, en 0 t/m 1 voor een meter
static Val val(const Ui& u,uint8_t p){ Val o={"","","",0,false}; const tm& n=u.now; const int l=n.tm_hour*60+n.tm_min;
  switch(p){
    case P_STEPS: o.name=TR("Stappen","Steps","Kroki"); thou(o.v,u.steps); o.p=u.goal?(float)u.steps/u.goal:0; break;
    case P_BAT: o.name=u.charging?u.bat>=99?TR("Vol","Full","Pełna"):TR("Laden","Charging","Ładuje"):TR("Accu","Battery","Bateria"); batTxt(o.v,u); o.p=u.bat/100.f; break;
    case P_DAY: o.name=TR("Dag","Day","Doba"); o.p=l/1440.f; sprintf(o.v,"%d%%",(int)(o.p*100)); sprintf(o.full,"%s %s",o.name,o.v); break;
    case P_SEC: o.name=TR("Sec","Sec","Sek."); sprintf(o.v,"%02d",n.tm_sec); o.p=n.tm_sec/59.f; sprintf(o.full,"%s %s",o.v,TR("sec","sec","sek.")); break;
    case P_SUN: { const int v=sunNext(u,o.name); sprintf(o.v,"%d:%02d",H12(u,v/60),v%60); sprintf(o.full,"%s %s",o.name,o.v); const int day=u.sunsetMin-u.sunriseMin,len=l>=u.sunriseMin&&l<u.sunsetMin?day:1440-day; o.p=1-(float)((v-l+1440)%1440)/(len>0?len:1440); break; }   // hoe ver de dag of de nacht is
    case P_TEMP: o.name=TR("Buiten","Outside","Na dworze"); if(u.wxState!=WXS_OK){ strcpy(o.v,"--°"); o.dim=true; break; } degTxt(o.v,u,u.wx.t); o.p=u.wx.hi>u.wx.lo?(float)(u.wx.t-u.wx.lo)/(u.wx.hi-u.wx.lo):.5f; break;   // tussen laagste en hoogste van vandaag
    case P_HILO: o.name=TR("Max/min","Hi/lo","Maks/min"); if(u.wxState!=WXS_OK){ strcpy(o.v,"--/--°"); o.dim=true; break; } { char q[10]; degTxt(o.v,u,u.wx.hi); degTxt(q,u,u.wx.lo); strcpy(strstr(o.v,"°"),"/"); strcat(o.v,q); } break;
    case P_FEEL: o.name=TR("Voelt","Feels","Odczuw."); if(!wxHas(u,WXP_FEEL)){ strcpy(o.v,"--°"); o.dim=true; break; } degTxt(o.v,u,u.wx.feel); break;
    case P_WIND: o.name=TR("Wind","Wind","Wiatr"); if(!wxHas(u,WXP_WIND)){ strcpy(o.v,"--"); o.dim=true; break; } sprintf(o.v,"%d %s",windIn(u,u.wx.wind),setOpt(SET_WIND,u.windUnit)); break;
    case P_RAIN: { const bool sn=u.wx.c==WX_SNOW||(u.wx.c<WX_DRIZZLE&&u.wx.t<5); const bool ok=wxHas(u,WXP_RAIN); o.name=ok&&sn?TR("Sneeuw","Snow","Śnieg"):TR("Regen","Rain","Deszcz"); if(!ok){ strcpy(o.v,"--%"); o.dim=true; break; } sprintf(o.v,"%d%%",u.wx.rain); o.p=u.wx.rain/100.f; break; }   // zelfde keus tussen regen en sneeuw als in de app Weer
    case P_DOG: o.name=TR("Hond","Dog","Pies"); break;
    case P_DATE: o.name=TR("Datum","Date","Data"); date(o.v,u); break;
    case P_WDAY: o.name=TR("Datum","Date","Data"); if(u.timeOk) sprintf(o.v,"%s %d",DAY[n.tm_wday%7],n.tm_mday); break;
    case P_DM: o.name=TR("Datum","Date","Data"); if(u.timeOk) sprintf(o.v,"%d %s",n.tm_mday,MON[n.tm_mon%12]); break;
    case P_MON: o.name=TR("Maand","Month","Mies."); if(u.timeOk) strcpy(o.v,MON[n.tm_mon%12]); break;
    case P_ALARM: o.dim=!timerOrAlarm(o.v,u,o.name); break;
    case P_LEFT: o.name=TR("Nog","Left","Zostało"); sprintf(o.v,"%d d",(int)(u.daysLeft+.5f)); break;
    case P_WEEK: { o.name=TR("Week","Week","Tydz."); const int w0=(n.tm_wday+6)%7; int w=(n.tm_yday-w0+10)/7; if(w<1){ const int j=(n.tm_wday-n.tm_yday%7+7)%7,y=n.tm_year+1899; w=j==5||(j==6&&y%4==0&&(y%100||y%400==0))?53:52; } else if(w==53&&n.tm_mday-w0>=29) w=1; if(u.timeOk) sprintf(o.v,"%d",w); sprintf(o.full,"%s %s",o.name,o.v); break; }
    default: break; }
  if(!o.full[0]) strcpy(o.full,o.v); return o; }
// Icoontje van ongeveer 15 pixels met zijn midden op cx,cy, op achtergrond back.
static bool hasIcon(uint8_t p){ return p==P_STEPS||p==P_SUN||p==P_TEMP||p==P_ALARM||p==P_FEEL||p==P_WIND||p==P_RAIN; }
static void pico(Cv& c,const Ui& u,uint8_t p,int x,int y,uint32_t col,uint32_t back){   // x links, y grondlijn van de tekst
  if(old()&&p==P_STEPS){ oshoe(c,x+1,y-12,col); return; } if(old()&&p==P_SUN){ osun(c,x+10,y-4,5,col); return; }
  if(p==P_STEPS) I(c,x,y-17,I_SHOE,IC20,col);
  else if(p==P_SUN){ c.setClipRect(x+1,y-14,18,9); c.fillSmoothCircle(x+10,y-5,5,K(c,col)); for(int i=0;i<5;i++){ float a=(float)M_PI*i/4; c.drawWideLine(x+10-cosf(a)*7,y-5-sinf(a)*7,x+10-cosf(a)*8.6f,y-5-sinf(a)*8.6f,.8f,K(c,col)); } c.clearClipRect(); R(c,x+2,y-4,17,2,col); }
  else if(p==P_TEMP) wxIcon(c,x,y-17,20,u.wxState==WXS_OK?u.wx.c:WX_CLOUDY,u.wx.night,col,back);
  else if(p==P_FEEL){ c.fillSmoothRoundRect(x+7,y-16,7,13,3,K(c,col)); c.fillSmoothCircle(x+10,y-4,5,K(c,col)); R(c,x+9,y-13,3,5,back); }   // thermometer
  else if(p==P_WIND){ static const uint8_t W3[3][3]={{2,13,13},{2,9,17},{5,5,14}}; for(auto& l:W3) seg(c,x+l[0],y-l[1],x+l[2],y-l[1],1,col); seg(c,x+13,y-13,x+14,y-15,1,col); seg(c,x+14,y-5,x+15,y-3,1,col); }
  else if(p==P_RAIN){ c.fillSmoothCircle(x+10,y-5,5,K(c,col)); c.fillTriangle(x+10,y-16,x+6,y-7,x+14,y-7,K(c,col)); }   // druppel
  else if(p==P_ALARM){ c.fillSmoothCircle(x+10,y-6,7,K(c,col)); c.fillSmoothCircle(x+10,y-6,5,K(c,back)); seg(c,x+10,y-6,x+10,y-9,.8f,col); seg(c,x+10,y-6,x+12,y-6,.8f,col); } }
// Een stukje als losse tekst: liefst voluit, anders icoon met waarde, in het eerste lettertype dat past. De hond is geen tekst: die staat met zijn poten net onder de grondlijn y.
static void tag(Cv& c,const Ui& u,uint8_t p,int x,int y,int w,std::initializer_list<Fnt*> f,uint32_t col,uint32_t back,Al a=L,uint32_t icol=0,bool words=false){
  if(!p) return; if(p==P_DOG){ dog(c,u,a==L?x+12:a==R_?x-12:x,y+4,mix(back,col,40)); return; }
  if(p==P_BAT) col=batCol(u,col); Fnt& last=**(f.end()-1);
  if(p==P_DATE&&u.timeOk){ char q[16]; date(q,u); if(W(c,q,last)>w) p=P_WDAY; }   // te smal voor de hele datum: dan zonder maand
  Val v=val(u,p); if(!v.v[0]) return; if(p==P_WIND&&W(c,v.v,last)>w) if(char* e=strchr(v.v,' ')){ *e=0; strcpy(v.full,v.v); }   // en een storm in een smal vak zonder eenheid
  const char* s=v.full; bool ic=false;
  if(hasIcon(p)&&!(words&&strcmp(v.full,v.v)&&W(c,v.full,**f.begin())<=w)){ s=v.v; ic=W(c,s,last)+23<=w; } else if(W(c,s,last)>w) s=v.v;   // eerst de naam weg, dan het icoon
  const int iw=ic?23:0;
  Fnt* g=nullptr; for(auto* q:f){ g=q; if(W(c,s,*q)+iw<=w) break; } const int n=W(c,s,*g)+iw; if(!ic){ T(c,x,y,s,*g,col,a); return; }
  const int x0=a==L?x:a==R_?x-n:x-n/2; pico(c,u,p,x0-(a==L?2:0),y,icol?icol:col,back); T(c,x0+iw-(a==L?2:0),y,s,*g,col); }
struct Sm { char s[24]; }; static Sm small(uint8_t p,const char* v){ Sm o; sprintf(o.s,"%s%s",p==P_WEEK?TR("w","w","t"):"",v); return o; }   // een weeknummer zonder titel krijgt een letter
static int tagW(Cv& c,const Ui& u,uint8_t p,Fnt& f,int m=999){ const Val v=val(u,p); const int n=hasIcon(p)?W(c,v.v,f)+23:W(c,v.full,f); return n<m?n:m; }
static const char* pieceShort(uint8_t p){ return p==P_BAT?TR("Accu","Battery","Bateria"):p==P_TEMP?TR("Buiten","Temp","Temp."):p==P_SUN?TR("Zon","Sun","Słońce"):pieceName(p); }
static void ringTxt(Cv& c,const Ui& u,uint8_t p,int cx,int cy,int yl){ const Val v=val(u,p); const uint32_t col=p==P_BAT?batCol(u,th->a1):th->a1;   // midden van de toerenteller
  if(p==P_SEC){ T(c,cx,cy+zh(0)/2-(zf?3:1),v.v,Zs(),col,C_); T(c,cx,yl,TR("sec","sec","sek."),F18,th->mut,C_); return; }
  Fnt& f=!strstr(v.v,"°")&&W(c,v.v,M36)<=76?M36:F25; T(c,cx,cy+(&f==&M36?12:8),v.v,f,col,C_); T(c,cx,yl,v.name,F18,th->mut,C_); }
static int dialLevel(const Ui& u,uint8_t p){ if(p==P_SEC) return u.now.tm_sec; const float v=val(u,p).p; return (int)((v>1?1:v)*60+.5f); }
static uint32_t dialCol(uint8_t p,float v,bool o){ return (p==P_BAT?v<=10:v>=50)?(o?th->a1:mix(th->bg,th->a1,50)):(o?th->fg:mix(th->bg,th->fg,22)); }   // de rode zone van de accu zit onderaan
static void toeren(Cv& c,const Ui& u){
  backdrop(c,u); const float cx=64,cy=70,r=60; const uint8_t dp=sl(u,0); int s=dialLevel(u,dp); char b[16],h[4],m[4]; uint32_t track=mix(th->bg,th->fg,14);
  for(int i=0;i<=40;i++){ float v=i*1.5f,a=(-135+v*4.5f)*(float)M_PI/180; bool on=v<=s; uint32_t col=dialCol(dp,v,on); float r1=r-(i%5==0?14:9); if(old()&&!on){ r1=r-3.5f; col=FG; }
    seg(c,cx+sinf(a)*r1,cy-cosf(a)*r1,cx+sinf(a)*(r-1),cy-cosf(a)*(r-1),1.3f,col); }
  ringTxt(c,u,dp,(int)cx,70,121);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,34+(zh(0)+1)/2,b,Zs(),th->fg,R_); tag(c,u,sl(u,1),233,sl(u,1)==P_DOG?76:78,99,{&F20,&F18},th->mut,th->bg,R_,0,true);   // de hond twee punten hoger, los van de rij eronder
  for(int i=0;i<2;i++){ const uint8_t p=sl(u,2+i); if(!p) continue; const int y=98+i*24; const Val v=val(u,p); const uint32_t vc=p==P_BAT?batCol(u,th->fg):v.dim?th->mut:th->fg,bc=p==P_BAT?vc:th->a1; if(W(c,v.name,F18)+W(c,v.v,F20)<=100||!hasIcon(p)) TF(c,136,y,v.name,F18,th->mut,100-W(c,v.v,F20)); else pico(c,u,p,134,y,th->mut,th->bg); T(c,233,y,v.v,W(c,v.v,F20)>97?F18:F20,vc,R_);
    R(c,136,y+4,97,4,track); if(pieceFits(p,K_GAUGE)) R(c,136,y+4,(int)(97*(v.p>1?1:v.p)),4,bc); }
}
static void blok(Cv& c,const Ui& u){ char h[4],m[4],b[16]; hhmm(h,m,u); int y=54+(zh(3)+1)/2; R(c,0,0,120,135,th->pa); R(c,120,0,120,135,th->pb); T(c,60,y,h,Zb(),th->ia,C_); T(c,180,y,m,Zb(),th->ib,C_); const uint8_t p0=sl(u,0),p1=sl(u,1); tag(c,u,p0,10,127,104,{&F20,&F18},th->ia,th->pa,L,0,true); if(p1==P_BAT){ batTxt(b,u); T(c,230,127,b,F20,th->ib,R_); } else tag(c,u,p1,230,127,104,{&F20,&F18},th->ib,th->pb,R_,0,true); }
static void analoog(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->dial)); const float cx=120,cy=67.5f; char b[16]; uint32_t fine=old()?FG:mix(th->dial,th->fg,50),lab=mix(th->a2,th->fg,10);
  for(int i=0;i<60;i++){ if(i<2||(i>28&&i<32)||i==59||i==15||i==45) continue; float a=i*6*(float)M_PI/180,dx=sinf(a),dy=-cosf(a);
    float k=fminf(fabsf(dx)>1e-4f?116/fabsf(dx):1e9f,fabsf(dy)>1e-4f?63/fabsf(dy):1e9f),l=i%5==0?13:5;
    seg(c,cx+dx*k,cy+dy*k,cx+dx*(k-l),cy+dy*(k-l),i%5==0?1.4f:.55f,i%5==0?th->fg:fine); }
  T(c,120,22,"12",F25,th->fg,C_); T(c,120,130,"6",F25,th->fg,C_); T(c,6,76,"9",F25,th->fg); T(c,234,76,"3",F25,th->fg,R_);
  tag(c,u,sl(u,0),62,74,70,{&F20,&F18,&F16},lab,th->dial,C_); tag(c,u,sl(u,1),182,74,70,{&F20,&F18,&F16},lab,th->dial,C_); tag(c,u,sl(u,2),120,106,72,{&F18,&F16},lab,th->dial,C_);
  auto hand=[&](float deg,float l,float w,uint32_t col,float bk){ float a=deg*(float)M_PI/180; seg(c,cx-sinf(a)*bk,cy+cosf(a)*bk,cx+sinf(a)*l,cy-cosf(a)*l,w,col); };
  hand((u.now.tm_hour%12+u.now.tm_min/60.f)*30,34,4,th->fg,9); hand(u.now.tm_min*6+u.now.tm_sec*.1f,54,2.5f,th->fg,9); hand(u.now.tm_sec*6,58,1,th->a1,15); c.fillSmoothCircle(120,67,6,K(c,th->a1));
}
// Grote tijd met weekbalk; bij het segmentlettertype zie je de uitgeschakelde segmenten, net als op een echt lcd.
static const char* const W7[LANG_COUNT][7]={{"M","T","W","T","F","S","S"},{"M","D","W","D","V","Z","Z"},{"P","W","Ś","C","P","S","N"}};
static void digi(Cv& c,const Ui& u){ backdrop(c,u); char b[32],h[4],m[4];
  int wd=(u.now.tm_wday+6)%7; for(int i=0;i<7;i++){ int x=9+i*21; bool on=u.timeOk&&i==wd; if(on) R(c,x,6,19,20,th->a1); T(c,x+10,22,W7[gLang][i],F18,on?th->bg:th->mut,C_); } tag(c,u,sl(u,0),232,23,72,{&F20,&F18,&F16},th->fg,th->bg,R_,th->a2);
  int y=66+(zh(2)+1)/2; hhmm(h,m,u); sprintf(b,"%s:%s",h,m); if(zf==1){ int x=120+W(c,"88:88",Zx())/2; T(c,x,y,"88:88",Zx(),mix(th->bg,th->fg,8),R_); T(c,x,y,b,Zx(),th->fg,R_); } else T(c,120,y,b,Zx(),th->fg,C_);
  const uint8_t bp=sl(u,1); const float bv=val(u,bp).p; int sx=bp==P_SEC?u.now.tm_sec*222/59:(int)(222*(bv>1?1:bv)); R(c,9,111,222,2,mix(th->bg,th->fg,16)); R(c,9,110,sx,4,th->a1);
  tag(c,u,sl(u,2),8,130,66,{&F18,&F16},th->fg,th->bg,L,th->a2); tag(c,u,sl(u,3),134,130,108,{&F18,&F16},th->mut,th->bg,C_,th->a2,true); tag(c,u,sl(u,4),232,130,44,{&F18,&F16},th->fg,th->bg,R_,th->a2); }
static void ringDot(Cv& c,int x,int y,int i){ c.fillSmoothCircle(x,y,i?i==1?4:2:5,K(c,FG)); if(i<2) c.fillSmoothCircle(x,y,i?2:3,K(c,BG)); else R(c,x,y,1,1,BG); }   // Oldschool: geen kleuren, dus groot, middel en klein
static void ringen(Cv& c,const Ui& u){ backdrop(c,u); char b[16],h[4],m[4]; const int cx=63,cy=67; float p[3]; uint32_t col[3]={th->a1,th->a2,full(th->m[1])}; Val v3[3]; for(int i=0;i<3;i++){ v3[i]=val(u,sl(u,i)); p[i]=v3[i].p; if(sl(u,i)==P_BAT) col[i]=batCol(u,col[i]); }
  for(int i=0;i<3;i++){ int ro=62-i*16,ri=ro-12; float v=p[i]>1?1:p[i]; c.fillArc(cx,cy,ri,ro,0,360,K(c,mix(th->bg,col[i],20))); if(v>.004f){ c.fillArc(cx,cy,ri,ro,-90,-90+360*v,K(c,col[i])); float a=v*2*(float)M_PI,rm=(ro+ri)/2.f; c.fillSmoothCircle(cx,(int)(cy-rm+.5f),6,K(c,col[i])); c.fillSmoothCircle((int)(cx+sinf(a)*rm+.5f),(int)(cy-cosf(a)*rm+.5f),6,K(c,col[i])); } }
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,28+(zh(0)+1)/2,b,Zs(),th->fg,R_); tag(c,u,sl(u,3),233,70,99,{&F18,&F16},th->mut,th->bg,R_,0,true);
  for(int i=0;i<3;i++){ int y=92+i*19; const uint8_t q=sl(u,i); const Val& v=v3[i]; if(old()) ringDot(c,134,y-6,i); else c.fillSmoothCircle(134,y-6,4,K(c,col[i])); if(W(c,v.name,F18)+W(c,v.v,F18)<87) T(c,143,y,v.name,F18,th->mut); else if(hasIcon(q)) pico(c,u,q,143,y,th->mut,th->bg); T(c,233,y,v.v,F18,th->fg,R_); } }
static void retro(Cv& c,const Ui& u){ uint32_t top=mix(th->bg,th->a1,old()?0:8),low=mix(th->bg,th->a1,old()?0:45); char b[16],h[4],m[4]; bool light=th==&THEMES[5]||old();
  for(int y=0;y<92;y+=4) R(c,0,y,240,4,mix(top,low,y));
  float t=u.ms/1000.f; if(!light) for(int i=0;i<26;i++){ uint32_t q=rnd(i*41+7); int p=(int)(28+24*sinf(t*(1.2f+i%4*.5f)+i)); c.fillRect(q%240,(q>>10)%62,1+i%5/4,1+i%5/4,K(c,mix(top,0xFFFFFF,p))); }
  const int SR=old()?56:40; for(int y=-SR;y<=SR;y++){ int Y=60+y; if(Y>=92) break; if(y>2){ float q=fmodf(y+90-fmodf(t*5,9),9); if(q<(y-2)/8.f) continue; } int w=(int)sqrtf(SR*SR-y*y); c.drawFastHLine(120-w,Y,2*w,K(c,old()?mix(BG,FG,20):mix(th->a2,th->a1,(y+40)*100/80))); }
  uint32_t fl=old()?BG:light?mix(th->bg,th->a1,14):mix(0x000000,th->bg,70),ln=th->a1; R(c,0,92,240,43,fl); R(c,0,91,240,2,ln); for(int i=0;i<9;i++){ float z=1+i-fmodf(t*1.4f,1); if(z<.5f) z=.5f; int y=(int)(92+26/z); if(y<135) c.drawFastHLine(0,y,240,K(c,mix(fl,ln,z>6?30:66-(int)(z*6)))); } for(int i=-9;i<=9;i++) c.drawLine(120+i*9,93,120+i*34,134,K(c,mix(fl,ln,60)));
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); int y=54+(zh(2)+1)/2; uint32_t sh=light?th->bg:mix(0x000000,th->bg,60); if(old()) halo(c,120,y,b,Zx()); else { T(c,122,y+2,b,Zx(),sh,C_); T(c,119,y-1,b,Zx(),sh,C_); } T(c,120,y,b,Zx(),light||th==&THEMES[THEME_RED]?th->fg:0xFFFFFF,C_);
  for(int i=0;i<2;i++) if(const uint8_t p=sl(u,i)){ if(p!=P_DOG){ const int w=tagW(c,u,p,F20); R(c,i?224-w:0,113,w+16,22,fl); } tag(c,u,p,i?232:8,130,108,{&F20},th->fg,fl,i?R_:L,th->a2); } }
// De tijd in woorden, op vijf minuten nauwkeurig. De puntjes rechts tellen de minuten ertussen.
struct Words { const char *a,*b; char h[16]; bool za; };    // twee regels en het uur; za: in het Pools "za kwadrans piąta", dan is za het kleine woord
static Words words(const Ui& u){ static const char* const NLH[12]={"twaalf","een","twee","drie","vier","vijf","zes","zeven","acht","negen","tien","elf"}; static const char* const ENH[12]={"twelve","one","two","three","four","five","six","seven","eight","nine","ten","eleven"};
  const int q=u.now.tm_min/5,H=u.now.tm_hour; Words o={"","",{0},false}; const char *&a=o.a,*&b=o.b; char* l3=o.h; bool& za=o.za;
  if(gLang==LANG_NL){ static const char* const A[12]={"het is","vijf","tien","kwart","tien","vijf","half","vijf","tien","kwart","tien","vijf"}; static const char* const B2[12]={"","over","over","over","voor half","voor half","","over half","over half","voor","voor","voor"}; a=A[q]; b=B2[q]; strcpy(l3,NLH[(H+(q>=4?1:0))%12]); }
  else if(gLang==LANG_PL){ static const char* const PLH[2][12]={{"dwunasta","pierwsza","druga","trzecia","czwarta","piąta","szósta","siódma","ósma","dziewiąta","dziesiąta","jedenasta"},{"dwunastej","pierwszej","drugiej","trzeciej","czwartej","piątej","szóstej","siódmej","ósmej","dziewiątej","dziesiątej","jedenastej"}};   // eerste en tweede naamval
    static const char* const A[12]={"jest","pięć","dziesięć","kwadrans","dwadzieścia","za pięć","wpół do","pięć po","za","za","za","za"}; static const char* const B2[12]={"","po","po","po","po","wpół do","","wpół do","dwadzieścia","kwadrans","dziesięć","pięć"}; a=A[q]; b=B2[q]; za=q>=8; strcpy(l3,PLH[q&&!za][(H+(q>=5?1:0))%12]); }
  else { static const char* const A[12]={"it is","five","ten","quarter","twenty","twenty-five","half","twenty-five","twenty","quarter","ten","five"}; a=A[q]; b=q==0?"":q<=6?"past":"to"; strcpy(l3,ENH[(H+(q>6?1:0))%12]); }
  if(!u.timeOk){ a=TR("geen","no","brak"); b=TR("tijd","time","godziny"); l3[0]=0; } return o; }
static void woord(Cv& c,const Ui& u){ backdrop(c,u); const Words w=words(u); const char *a=w.a,*b=w.b,*l3=w.h; const bool za=w.za; const int rest=u.now.tm_min%5;
  if(b[0]){ T(c,12,35,a,M36,za?th->mut:th->fg); T(c,12,69,b,M36,za?th->fg:th->mut); T(c,12,103,l3,M36,th->a1); } else { T(c,12,54,a,M36,th->mut); T(c,12,92,l3,M36,th->a1); }
  if(u.timeOk) for(int i=0;i<4;i++){ c.fillSmoothCircle(226,24+i*20,5,K(c,i<rest||old()?th->a2:mix(th->bg,th->fg,16))); if(old()&&i>=rest) c.fillSmoothCircle(226,24+i*20,3,K(c,BG)); }
  tag(c,u,sl(u,0),12,130,106,{&F18},th->mut,th->bg,L,0,true); tag(c,u,sl(u,1),232,130,106,{&F18},th->mut,th->bg,R_,0,true); }
// Hoekstuk voor de LCARS-platen: een kolom links met een balk bovenaan, of onderaan als onder waar is. ro en ri zijn de ronding buiten en binnen.
static void elbow(Cv& c,int x,int y,int w,int h,int col,int balk,int ro,int ri,bool onder,uint32_t v){ int by=onder?y+h-balk:y,iy=onder?by-ri:y+balk,oy=onder?y+h-ro:y;
  R(c,x,y,col,h,v); R(c,x,by,w,balk,v); R(c,x+col,iy,ri,ri,v); R(c,x,oy,ro,ro,th->bg);
  c.setClipRect(x,oy,ro,ro); c.fillSmoothRoundRect(x,onder?y+h-2*ro:y,2*ro,2*ro,ro,K(c,v)); c.setClipRect(x+col,iy,ri,ri); c.fillSmoothRoundRect(x+col,onder?by-2*ri:iy,2*ri,2*ri,ri,K(c,th->bg)); c.clearClipRect(); }
static void pil(Cv& c,int x,int y,int w,int h,int r,bool rechts,uint32_t v){ c.fillSmoothRoundRect(x,y,w,h,r,K(c,v)); R(c,rechts?x:x+w-r,y,r,h,v); }   // blok met een ronde kant
// Twee panelen: boven de tijd, onder drie waarden met hun titel op de balk. Altijd dezelfde lettermaat, want de grootste past alleen bij smalle tijden.
static void Tz(Cv& c,int cx,int y,const char* s,Fnt& f,uint32_t col,float z,uint32_t back);
// Titel van het derde vak: past hij niet (Pomodoro), dan kleiner.
static void Tsmall(Cv& c,int x,int y,const char* s,int maxW,uint32_t col,uint32_t back){ const int w=W(c,s,F16); if(w<=maxW) T(c,x,y,s,F16,col); else Tz(c,x+maxW/2,y,s,F16,col,(float)maxW/w,back); }
// Het derde vak van Twin console: eerst een lopende timer, dan een lopende Pomodoro, anders de wekker. Zet de titel in name en de waarde in b; false als er niets aan staat.
static bool timerOrAlarm(char* b,const Ui& u,const char*& name){
  if(u.timerRun){ name=TR("Timer","Timer","Minutnik"); sprintf(b,"%u:%02u",(unsigned)(u.timerLeft/60),(unsigned)(u.timerLeft%60)); return true; }
  if(u.pomoRun){ name="Pomodoro"; strcpy(b,u.pomoBrk?TR("pauze","break","pauza"):TR("werk","work","praca")); return true; }
  name=TR("Wekker","Alarm","Budzik"); if(u.alarmOn) sprintf(b,"%d:%02d",H12(u,u.alarmH),u.alarmM); else strcpy(b,TR("uit","off","wył.")); return u.alarmOn; }
static void console_(Cv& c,const Ui& u){ c.fillScreen(K(c,th->bg)); char b[16],h[4],m[4]; const uint32_t ink=old()?BG:th->ia; static const uint32_t ok_[5]={THEMES[THEME_OLD].fg,ok_[0],ok_[0],ok_[0],ok_[0]}; const uint32_t* k=old()?ok_:th->m;
  R(c,0,0,40,24,k[0]); elbow(c,0,27,113,55,40,9,20,10,true,k[1]); R(c,116,73,60,9,k[3]); R(c,179,73,14,9,th->a1); pil(c,196,73,44,9,4,true,k[1]);
  elbow(c,0,85,50,24,40,16,20,8,false,th->a1); const uint8_t r0=sl(u,3),r1=sl(u,4); R(c,0,112,40,23,r1==P_BAT?batCol(u,k[3]):k[3]); R(c,53,85,60,17,k[3]); R(c,116,85,60,17,k[0]); pil(c,179,85,61,17,8,true,k[2]);
  if(u.timeOk){ T(c,35,18,DAY[u.now.tm_wday%7],F18,ink,R_); sprintf(b,"%d",u.now.tm_mday); T(c,35,65,b,D23,ink,R_); } { const Val a=val(u,r0),z=val(u,r1); T(c,35,103,small(r0,a.v).s,F18,ink,R_); T(c,r1==P_BAT&&u.bat>99?37:35,130,small(r1,z.v).s,F18,ink,R_); }
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,141,36+(zh(1)+1)/2,b,Zm(),th->fg,C_);
  static const uint8_t px[3]={57,118,182},pv[3]={56,119,182},pm[3]={83,146,209}; const uint32_t pk[3]={k[3],k[0],k[2]};
  for(int i=0;i<3;i++){ uint8_t p=sl(u,i); if(!p) continue; if(p==P_DATE) p=P_WDAY; const Val v=val(u,p); Tsmall(c,px[i],98,v.name,56,ink,pk[i]); if(p==P_DOG){ dog(c,u,pm[i],130,mix(th->bg,th->mut,60)); continue; } Fnt& f=!old()&&W(c,v.v,F25)<=(i?57:58)?F25:W(c,v.v,F20)<=58?F20:F18; const int w=W(c,v.v,f); T(c,i==2&&w>56?238-w:pv[i],127,v.v,f,v.dim?th->mut:i?th->fg:th->a2); } }
// Tekst rond cx verkleind tot z, op de achtergrond van het thema. Elke pixel is het gemiddelde van wat eronder valt; setTextSize slaat rijen over en geeft rafels.
static void Tz(Cv& c,int cx,int y,const char* s,Fnt& f,uint32_t col,float z,uint32_t back){ enum { SW=144, SH=96, SB=88 }; static Cv g; static bool ok=false; if(!ok){ g.setColorDepth(lgfx::grayscale_8bit); g.setPsram(true); ok=g.createSprite(SW,SH); }
  if(z>=1||!ok){ c.setTextSize(z); T(c,cx,y,s,f,col,C_); c.setTextSize(1); return; }
  g.fillScreen(0); T(g,8,SB,s,f,0xFFFFFF); const uint8_t* p=(const uint8_t*)g.getBuffer(); const float q=1/z; const int n=(int)(W(g,s,f)*z+.5f),x=cx-n/2;
  for(int j=-(int)(SB*z);(j+1)*q<=SH-SB;j++) for(int i=-(int)(8*z);i<n+2&&8+(i+1)*q<=SW;i++){ const float x0=8+i*q,x1=x0+q,y0=SB+j*q,y1=y0+q; float a=0;
    for(int v=(int)y0;v<y1&&v<SH;v++){ const float h=fminf(v+1,y1)-fmaxf(v,y0); for(int k=(int)x0;k<x1&&k<SW;k++) if(p[v*SW+k]) a+=p[v*SW+k]*h*(fminf(k+1,x1)-fmaxf(k,x0)); }
    const int m=(int)(a*z*z*100/255+.5f); if(m>0) c.drawPixel(x+i,y+j,K(c,mix(back,col,m>100?100:m))); } }
// Uren boven minuten, zo groot als past in een vak van w x h linksboven, met de zichtbare cijfers in het midden. De maat erboven is te breed, dus die wordt verkleind. Pixel niet: die moet hele pixels houden.
static void digits(Cv& c,const Ui& u,int w,int h){ if(old()){ char a[4],b[4]; hhmm(a,b,u); const int g=(h-2*54)/3,y=g<0?0:g; Fnt& f=h<120?OZ[1]:OZ[4]; const int d=h<120?45:54,q=(h-2*d)/3; T(c,w/2,q+d,a,f,FG,C_); T(c,w/2,h-q,b,f,FG,C_); return; } static const uint8_t GW[ZCOUNT]={115,92,75,96,94,98,92,99}; const bool px=zf==2,race=zf==0; Fnt& f=race?Zb():Zx(); const int H=px?35:zh(race?3:2);   // GW: breedste twee cijfers; Race is alleen in deze maat niet schuin
  const float z=px?1:fminf(1,fminf((w-6.f)/GW[zf],(h-15)/2.f/H)); const int d=(int)(H*z+.5f),q=(h-2*d)/3,g=q<14?q:14,y=(h-g)/2+(px?5:0),x=w/2+(px?2:0); char a[4],b[4]; hhmm(a,b,u);
  Tz(c,x,y,a,f,th->fg,z,th->bg); Tz(c,x,y+g+d,b,f,th->a2,z,th->bg); }
// Uren boven minuten, met vier meters ernaast.
static void systeem(Cv& c,const Ui& u){ c.fillScreen(K(c,th->bg)); char b[16]; const uint32_t ink=old()?BG:th->ia; static const uint32_t ok_[5]={THEMES[THEME_OLD].fg,ok_[0],ok_[0],ok_[0],ok_[0]}; const uint32_t* k=old()?ok_:th->m;
  digits(c,u,91,135); R(c,91,0,6,40,k[1]); R(c,91,43,6,60,k[3]); R(c,91,106,6,29,th->a1);
  uint32_t col[4]={k[3],k[0],k[1],th->a1}; Val v4[4]; for(int i=0;i<4;i++){ v4[i]=val(u,sl(u,i)); if(sl(u,i)==P_BAT) col[i]=batCol(u,col[i]); if(strcmp(v4[i].name,"Charging")==0||W(c,v4[i].name,F16)>46) v4[i].name=pieceShort(sl(u,i)); }
  for(int i=0;i<4;i++){ int y=i*28,on=(int)(v4[i].p*8+.5f); pil(c,101,y,50,24,12,false,col[i]); T(c,149,y+18,v4[i].name,F16,ink,R_); for(int j=0;j<8;j++) R(c,154+j*5,y,4,24,j<on?col[i]:mix(th->bg,col[i],22));
    strcpy(b,v4[i].v); T(c,238,y+19,b,W(c,b,F20)>43?F16:F20,th->fg,R_); }
  c.fillSmoothRoundRect(101,113,139,22,11,K(c,mix(th->bg,k[1],old()?13:30))); tag(c,u,sl(u,4),170,130,125,{&F18},th->fg,mix(th->bg,k[1],30),C_,0,true); }
static const uint16_t* nixiePx(){ static uint8_t* px=nullptr; if(!px) px=unpack(nixie_z,sizeof nixie_z,nixie_n); return (const uint16_t*)px; }
static void tube(Cv& c,int x,int y,int n){ const int w=NIXIE_W-2,h=NIXIE_H-2; static const PxD d={3,9,21,2}; c.fillSmoothRoundRect(x+1,y+1,w,h,w/2-1,K(c,FG)); c.fillSmoothRoundRect(x+3,y+3,w-4,h-4,w/2-3,K(c,BG)); bigDigit(c,x+1+(w-27+(n==1?-3:0))/2,y+1+(h-63)/2,'0'+n,d,FG); c.fillArc(x+w/2,y+w/2,w/2-7,w/2-6,195,245,K(c,FG)); }   // Oldschool: een buis van glas met de cijfers van dit thema
static void nixie(Cv& c,const Ui& u){ const uint32_t glow=old()?FG:0xFFB066;
  c.fillScreen(K(c,old()?BG:0x120C09)); int nh=H12(u,u.now.tm_hour); int d[4]={nh/10,nh%10,u.now.tm_min/10,u.now.tm_min%10}; const int x[4]={5,59,130,184}; char b[16];
  const uint16_t* px=old()?nullptr:nixiePx(); if(old()) for(int i=0;i<4;i++) tube(c,x[i],4,u.timeOk?d[i]:0);
  c.setSwapBytes(true); for(int i=0;px&&i<4;i++) c.pushImage(x[i],4,NIXIE_W,NIXIE_H,px+NIXIE_W*NIXIE_H*(u.timeOk?d[i]:0)); c.setSwapBytes(false);
  for(int y=42;y<=70;y+=28){ if(old()){ block(c,117,y-3,2,2,3,FG); continue; } c.fillSmoothCircle(120,y,7,K(c,0x4A2310)); c.fillSmoothCircle(120,y,3,K(c,0xFFB066)); }
  date(b,u); T(c,8,128,b,F20,glow); batTxt(b,u); T(c,232,128,b,F20,glow,R_);
}
enum { HZ_DAG, HZ_SCHEMER, HZ_NACHT };
static int hzMode(const Ui& u){ int t=u.now.tm_hour*60+u.now.tm_min; return abs(t-u.sunsetMin)<50||abs(t-u.sunriseMin)<50?HZ_SCHEMER:t>u.sunriseMin&&t<u.sunsetMin?HZ_DAG:HZ_NACHT; }
static void hzSun(char* b,const Ui& u){ int t=u.now.tm_hour*60+u.now.tm_min; bool nextSet=t<u.sunsetMin&&t>=u.sunriseMin; int v=nextSet||(hzMode(u)==HZ_SCHEMER&&abs(t-u.sunsetMin)<50)?u.sunsetMin:u.sunriseMin; v=(v+1440)%1440;   // vlak na zonsondergang blijft die nog even staan
  sprintf(b,"%s %d:%02d",nextSet||v==(u.sunsetMin+1440)%1440?TR("Zon onder","Sunset","Zachód"):TR("Zon op","Sunrise","Wschód"),H12(u,v/60),v%60); }
static const uint32_t HZ_SKY[3][5]={{0x2F7FC1,0x4F9BD6,0x77B6E3,0xA3CFEC,0xCFE6F3},{0x27305F,0x4B3C78,0x8B4A7C,0xCF5F5B,0xF2A25A},{0x0C1230,0x121A3E,0x19234C,0x202C58,0x293764}},HZ_LAND[3]={0x3F6B3A,0x2A2340,0x0A0E22},HZ_MILL[3]={0x3A2C28,0x1B1730,0x1B1730};
static void star(Cv& c,int x,int y,uint32_t v){ if(!old()){ c.fillRect(x,y,2,2,K(c,v)); return; } c.drawFastHLine(x-1,y+1,5,K(c,FG)); c.drawFastVLine(x+1,y-1,5,K(c,FG)); }
static uint32_t hz(uint32_t v,int p){ return old()?mix(BG,FG,p):v; }   // vaste kleur, of in Oldschool zoveel procent zwart
static void horizon(Cv& c,const Ui& u){ const int t=u.now.tm_hour*60+u.now.tm_min,mode=hzMode(u); static uint32_t sky[5]; for(int i=0;i<5;i++) sky[i]=hz(HZ_SKY[mode][i],0); char b[24],h[4],m[4];
  static const int yy[6]={0,44,66,83,96,112}; for(int i=0;i<5;i++) R(c,0,yy[i],240,yy[i+1]-yy[i],sky[i]);
  if(mode) for(int i=0;i<5;i++){ static const uint8_t sx[5]={150,172,228,188,140},sy[5]={12,26,14,8,34}; star(c,sx[i],sy[i],mix(sky[0],hz(0xF4F1EA,100),(int)(72+28*sinf(u.ms/500.f+i*2)))); }
  float p=(float)(t-u.sunriseMin)/(float)(u.sunsetMin-u.sunriseMin); 
  if(mode==0) c.fillSmoothCircle(180,(int)(104-72*sinf((float)M_PI*p)),13,K(c,hz(0xFFE9A8,100))); else if(mode==1) c.fillSmoothCircle(158,106,18,K(c,hz(0xFFE0A0,100))); else { c.fillSmoothCircle(204,22,12,K(c,hz(0xF4F1EA,100))); c.fillSmoothCircle(210,18,11,K(c,sky[0])); }
  for(int i=0;i<2;i++){ int x=(int)fmodf((i?150:20)+u.ms/1000.f*(i?5:3),300)-40,y=i?30:92; if(old()&&i&&x<138) continue; uint32_t k=K(c,mix(sky[i?0:3],hz(0xFFFFFF,100),old()?34:mode==0?70:mode==1?22:10)); c.fillSmoothRoundRect(x,y,40,7,3,k); c.fillSmoothRoundRect(x+9,y-5,20,9,4,k); }
  const uint32_t land=hz(HZ_LAND[mode],45),mill=hz(HZ_MILL[mode],100);
  for(int x=0;x<240;x++){ static const int px[5]={0,50,110,180,240},py[5]={105,102,106,101,104}; int i=0; while(x>=px[i+1]) i++; int y=py[i]+(py[i+1]-py[i])*(x-px[i])/(px[i+1]-px[i]); c.drawFastVLine(x,y,113-y,K(c,land)); }
  c.fillTriangle(196,107,199,72,211,72,K(c,mill)); c.fillTriangle(196,107,211,72,214,107,K(c,mill)); c.fillSmoothCircle(205,71,6,K(c,mill));
  float wa=(float)M_PI/4+fmodf(u.ms/1000.f*.55f,2*(float)M_PI); for(int i=0;i<2;i++){ float a=wa+i*(float)M_PI/2,dx=cosf(a)*30,dy=sinf(a)*30; seg(c,205-dx,68-dy,205+dx,68+dy,1.4f,mill); } R(c,0,112,240,23,hz(0x1B1730,0));
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,35+(zh(1)+1)/2,b,Zm(),hz(0xFFFFFF,100)); tag(c,u,sl(u,0),10,82,122,{&F20},mode==0?hz(0x10304A,100):hz(0xFFE0A0,100),sky[2],L,0,true);
  if(sl(u,1)==P_SUN){ hzSun(b,u); T(c,9,130,b,F18,hz(0xFFE0A0,100)); } else tag(c,u,sl(u,1),9,130,124,{&F18},hz(0xFFE0A0,100),hz(0x1B1730,0),L,0,true); tag(c,u,sl(u,2),231,130,90,{&F20,&F18},hz(0xFFFFFF,100),hz(0x1B1730,0),R_,0,true);
}
static const char* const AUTH_T[LANG_COUNT][8]={{"open","WEP","WPA","WPA2","WPA2/3","WPA3","enterprise","unknown"},{"open","WEP","WPA","WPA2","WPA2/3","WPA3","bedrijf","onbekend"},{"otwarta","WEP","WPA","WPA2","WPA2/3","WPA3","firmowa","nieznana"}};
#define AUTH AUTH_T[gLang]
static uint32_t authCol(uint8_t a){ return a<=2?CRED:a==4||a==5?OK:MUT; }
static void wait(Cv& c,const char* a,const char* b){ T(c,138,64,a,F25,FG,C_); TF(c,138,90,b,F18,MUT,187,C_); }
template<class Fn> static void rows(Cv& c,int count,int sel,uint32_t hi,Fn fn){ const int off=sel/3*3; for(int r=0;r<3&&r+off<count;r++){ int y=r*45; const bool s=r+off==sel,in=s&&old(); if(s) R(c,36,y,204,45,in?FG:hi); else if(r) R(c,45,y,187,1,LINE); if(in) flip(true); fn(r+off,y); if(in) flip(false); } }
static const char* ssidName(const Net& n){ return n.ssid[0]?n.ssid:TR("(verborgen)","(hidden)","(ukryta)"); }
static const char* savedTxt(){ return TR("bewaard","saved","zapisana"); }
static void wifi(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("een paar seconden","a few seconds","kilka sekund")); return; } if(!u.netCount){ wait(c,TR("Geen netwerken","No networks","Brak sieci"),TR("alleen 2,4 GHz","2.4 GHz only","tylko 2,4 GHz")); return; }
  rows(c,u.netCount,u.sel,mix(BG,CBLU,22),[&](int i,int y){ const Net& n=u.nets[i]; char b[40]; TF(c,45,y+20,ssidName(n),F20,FG,156); if(n.saved) sprintf(b,"%s · %s",savedTxt(),AUTH[n.auth]); else sprintf(b,TR("kanaal %d · %s","channel %d · %s","kanał %d · %s"),n.ch,AUTH[n.auth]); T(c,45,y+38,b,F18,authCol(n.auth)); sig(c,207,y+26,n.rssi); sprintf(b,"−%d",-n.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static int pmfOf(const Ui& u){ return u.nets[u.sel].auth==5?2:u.pmf; }
static const char* pmfText(const Ui& u){ int pmf=pmfOf(u); return u.busy?TR("meten…","checking…","pomiar…"):pmf==2?TR("verplicht","required","wymagane"):pmf==1?TR("optioneel","optional","opcjonalne"):pmf==0?TR("uit","off","wył."):TR("onbekend","unknown","nieznane"); }
static uint32_t verdict(const Ui& u,const char*& a,const char*& d){ const Net& n=u.nets[u.sel]; const int pmf=pmfOf(u);   // het oordeel over een netwerk: kleur, kop en uitleg
  if(n.auth==0){a=TR("Niet veilig","Not secure","Niezabezpieczona");d=TR("Geen wachtwoord nodig","No password needed","Nie wymaga hasła");} else if(n.auth<=2){a=TR("Niet veilig","Not secure","Słabo zabezpieczona");d=TR("Verouderde beveiliging","Outdated security","Przestarzałe zabezpieczenia");} else if(pmf==2){a=TR("Goed beveiligd","Well secured","Dobrze zabezpieczona");d=TR("Nep-deauth geblokkeerd","Fake deauth blocked","Fałszywy deauth blokowany");} else if(n.auth==4||pmf==1){a=TR("Goed beveiligd","Well secured","Dobrze zabezpieczona");d=TR("Deauth-bescherming deels","Partial deauth protection","Deauth: ochrona częściowa");} else if(pmf==0){a=TR("Redelijk beveiligd","Fairly secure","Średnio zabezpieczona");d=TR("Gevoelig voor deauth","Vulnerable to deauth","Podatna na ataki deauth");} else {a=TR("Redelijk beveiligd","Fairly secure","Średnio zabezpieczona");d=TR("PMF niet gemeten","PMF not measured","PMF nie zmierzono");}
  return n.auth<=2?CRED:pmf==2||n.auth==4||n.auth==5?OK:th->one?mix(BG,FG,th==&THEMES[THEME_RED]||old()?100:75):YEL; }
static void macText(char* b,const Net& n){ sprintf(b,"%02X:%02X:%02X:%02X:%02X:%02X",n.bssid[0],n.bssid[1],n.bssid[2],n.bssid[3],n.bssid[4],n.bssid[5]); }
static void wdetail(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); const Net& n=u.nets[u.sel]; char b[24]; const char *a,*d; const uint32_t col=verdict(u,a,d);
  TF(c,45,25,ssidName(n),F25,FG,190); R(c,36,34,204,43,col); T(c,45,54,a,F20,on(col)); T(c,45,71,d,F18,on(col));
  T(c,45,94,TR("Slot","Lock","Sieć"),F18,MUT); T(c,82,94,AUTH[n.auth],F18); T(c,45,112,"PMF",F18,MUT); T(c,82,112,pmfText(u),F18);
  T(c,160,94,TR("Kanaal","Channel","Kanał"),F18,MUT); sprintf(b,"%d",n.ch); T(c,232,94,b,F18,FG,R_); T(c,160,112,"dBm",F18,MUT); sprintf(b,"−%d",-n.rssi); T(c,232,112,b,F18,FG,R_);
  macText(b,n); T(c,45,130,"MAC",F18,MUT); T(c,82,130,b,F18); }
static void guard(Cv& c,const Ui& u){ uint32_t col=u.guardAlert?CRED:th->m[0]; rail(c,u,I_SHIELD,col); char b[40]; if(u.guardStop){ T(c,45,48,TR("Wacht gestopt","Guard stopped","Straż zatrzymana"),F25); T(c,45,74,TR("om de accu te sparen","to save the battery","aby oszczędzać baterię"),F18,MUT); T(c,45,127,TR("KEY1: opnieuw","KEY1: start again","KEY1: od nowa"),F18,YEL); return; }
  T(c,45,24,u.guardAlert?TR("Mogelijke aanval","Possible attack","Możliwy atak"):TR("Alles rustig","All quiet","Jest spokojnie"),F25,u.guardAlert?CRED:OK); sprintf(b,"%u",u.guardRate); int w=T(c,44,79,b,D56); T(c,50+w,58,"deauth",F18); T(c,50+w,77,TR("per sec","per sec","na sek."),F18);
  uint16_t mx=20; for(int i=0;i<13;i++) if(u.guardHist[i]>mx) mx=u.guardHist[i]; for(int i=0;i<13;i++){ int h=u.guardHist[i]*48/mx; if(h<2)h=2; R(c,155+i*6,79-h,4,h,u.guardHist[i]>=5?CRED:mix(BG,FG,th->one?25:42)); } if(old()) R(c,155,77,76,2,FG);
  R(c,45,88,187,1,LINE); if(u.guardAlert||u.guardTotal){ T(c,45,108,TR("Doel","Target","Cel"),F18,MUT); TF(c,232,108,u.guardTarget[0]?u.guardTarget:TR("onbekend","unknown","nieznany"),F18,FG,140,R_); } else { T(c,45,108,TR("Luistert op","Listening on","Nasłuch"),F18,MUT); sprintf(b,TR("kanaal %u","channel %u","kanał %u"),u.guardCh); T(c,232,108,b,F18,FG,R_); }
  T(c,45,128,TR("Actief","Active","Działa"),F18,MUT); sprintf(b,TR("%u:%02u · %u totaal","%u:%02u · %u total","%u:%02u · łącznie %u"),(unsigned)(u.guardSecs/60),(unsigned)(u.guardSecs%60),(unsigned)u.guardTotal); T(c,232,128,b,F18,FG,R_); }
static uint32_t chanMine(){ return th->one?pal.d[1]:YEL; } static uint32_t chanRest(){ return mix(BG,th->one?FG:CBLU,th->one?42:65); }   // de rest gedempt, zodat jouw kanaal en het rustigste opvallen
static void chan(Cv& c,const Ui& u){ rail(c,u,I_BARS,th->m[0]); if(u.busy){ wait(c,TR("Meten…","Measuring…","Pomiar…"),TR("alle 13 kanalen","all 13 channels","wszystkie 13 kanałów")); return; } char b[24]; int best=u.chanBest; const uint32_t mine=chanMine(),rest=chanRest();
  sprintf(b,TR("Rustigst: %d","Quietest: %d","Najlepszy: %d"),best+1); T(c,45,24,b,F20,OK); if(u.myChan>0){ sprintf(b,TR("jij: %d","you: %d","Twój: %d"),u.myChan); T(c,232,24,b,F20,mine,R_); } else { sprintf(b,TR("%u%% bezet","%u%% busy","ruch: %u%%"),u.chanLoad[u.chanNow]); T(c,232,24,b,F18,MUT,R_); }
  int mx=8; for(int i=0;i<13;i++) if(u.chanLoad[i]>mx) mx=u.chanLoad[i];
  for(int i=0;i<13;i++){ int x=45+(int)(i*14.5f),h=u.chanLoad[i]*62/mx; if(h<2)h=2; bool k=i==best||i+1==u.myChan; R(c,x,112-h,12,h,i==best?OK:i+1==u.myChan?mine:rest); if(u.chanAps[i]){ sprintf(b,"%u",u.chanAps[i]); T(c,x+6,109-h,b,F16,MUT,C_); } sprintf(b,"%d",i+1); T(c,x+6,129,b,F16,k?FG:MUT,C_); if(i==u.chanNow){ if(old()){ R(c,x-1,117,14,15,FG); T(c,x+6,129,b,F16,BG,C_); } else R(c,x,132,12,2,FG); } } R(c,45,113,187,1,DIM); }
static void ble(Cv& c,const Ui& u){ rail(c,u,I_BT,th->m[1]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("ongeveer 5 seconden","about 5 seconds","około 5 sekund")); return; } if(!u.devCount){ wait(c,TR("Niets gevonden","Nothing found","Nic nie znaleziono"),TR("alleen Bluetooth LE","Bluetooth LE only","tylko Bluetooth LE")); return; }
  rows(c,u.devCount,u.sel,mix(BG,LIL,22),[&](int i,int y){ const Dev& d=u.devs[i]; char b[8]; TF(c,45,y+20,d.name,F20,FG,156); TF(c,45,y+38,d.kind,F18,d.warn?YEL:MUT,156); sig(c,207,y+26,d.rssi); sprintf(b,"−%d",-d.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static void trackSeen(char* b,const Ui& u){ if(u.trackRssi) sprintf(b,"%u min · −%d dBm",u.trackMin,-u.trackRssi); else sprintf(b,TR("al %u min gezien","seen for %u min","widziany od %u min"),u.trackMin); }
static void track(Cv& c,const Ui& u){ char b[40]; if(!u.trackFound){ rail(c,u,I_TAG,th->m[1]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("naar tags in de buurt","for tags nearby","trackerów w pobliżu")); return; } T(c,45,48,TR("Geen tag","No tag","Żaden tracker"),F25,OK); T(c,45,74,TR("die met je meereist","following you","Cię nie śledzi"),F25,OK); T(c,45,106,!u.trackOn?TR("Controle staat uit","Background check is off","Kontrola w tle wyłączona"):TR("Controle terwijl je loopt","Checks while you walk","Sprawdza, gdy chodzisz"),F18,MUT); T(c,45,127,TR("KEY1: nu zoeken","KEY1: scan now","KEY1: szukaj teraz"),F18,YEL); return; }
  char h[4],m[4]; const uint32_t ink=on(CRED); c.fillScreen(K(c,CRED)); c.fillSmoothCircle(56,54,43,K(c,ink)); c.fillSmoothCircle(56,54,41,K(c,CRED)); c.fillSmoothCircle(56,54,30,K(c,ink)); c.fillSmoothCircle(56,54,27,K(c,CRED)); c.fillSmoothCircle(56,54,15,K(c,ink));
  Fnt& tf=old()?F20:F25; T(c,110,36,TR("Een tag reist","A tag is","Śledzi Cię"),tf,ink); T(c,110,61,TR("met je mee","following you","tracker"),tf,ink); trackSeen(b,u); T(c,110,82,b,F18,ink); T(c,110,99,u.trackKind,F18,ink);
  R(c,0,104,240,31,BG); hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,126,b,F20); T(c,231,126,u.busy?TR("zoeken…","searching…","szukam…"):TR("KEY1: zoek hem","KEY1: find it","KEY1: znajdź go"),F20,CRED,R_); }
static const char* const FN_T[LANG_COUNT][6]={{"Power","Volume +","Volume −","Mute","Source","Learn"},{"Aan/uit","Volume +","Volume −","Dempen","Bron","Leren"},{"Zasilanie","Głośniej","Ciszej","Wycisz","Źródło","Nauka"}};
#define FN FN_T[gLang]
static void remote(Cv& c,const Ui& u){ rail(c,u,I_REMOTE,th->m[2]); char b[32]; sprintf(b,TR("Tv: %s","TV: %s","TV: %s"),u.tvName?u.tvName:""); T(c,45,22,b,F20); if(u.irFlash) T(c,232,22,TR("verstuurd","sent","wysłano"),F18,OK,R_);
  for(int i=0;i<6;i++){ int x=44+i%3*64,y=31+i/3*51; bool s=i==u.fn; uint32_t f=s?on(PNK):FG; c.fillSmoothRoundRect(x,y,61,48,6,K(c,s?PNK:BTN)); I(c,x+18,y+4,(Ico)(I_POWER+i),IC25,f); T(c,x+30,y+43,FN[i],F16,f,C_); if(i<5&&(u.learned>>i&1)) c.fillSmoothCircle(x+53,y+8,3,K(c,s?on(PNK):OK)); } }
#if DESK_GTV
static const char* const GFN_T[LANG_COUNT][12]={{"Power","Volume +","Volume −","Mute","Home","Back","OK","Play/pause","Left","Up","Down","Right"},{"Aan/uit","Volume +","Volume −","Dempen","Home","Terug","OK","Start/pauze","Links","Omhoog","Omlaag","Rechts"},{"Zasilanie","Głośniej","Ciszej","Wycisz","Ekran główny","Wstecz","OK","Start/pauza","W lewo","W górę","W dół","W prawo"}};
#define GFN GFN_T[gLang]
static const uint8_t GTV_ICO[12]={I_POWER,I_VP,I_VM,I_MUTE,I_HOME,I_BACK,I_OK,I_PLAY,I_LEFT,I_UP,I_DOWN,I_RIGHT};
static const char* gtvAgain(const Ui& u){ return u.keys==KEYS_GUIDE?TR("Lang KEY2: opnieuw koppelen","Hold KEY2: pair again","Przytrzymaj KEY2: sparuj"):TR("Lang KEY1: opnieuw koppelen","Hold KEY1: pair again","Przytrzymaj KEY1: sparuj"); }
static void gtv(Cv& c,const Ui& u){ rail(c,u,I_GTV,th->m[2]);
  if(u.gtvState==0){ T(c,45,24,TR("Google TV koppelen","Pair Google TV","Sparuj Google TV"),F20,PNK); T(c,45,48,TR("Op je tv: Instellingen","On your TV: Settings","Na TV: Ustawienia,"),F18); T(c,45,67,TR("Afstandsbedieningen en","Remotes & accessories","Piloty i akcesoria,"),F18); T(c,45,86,TR("accessoires, Koppelen.","Pair accessory.","Sparuj akcesorium."),F18); T(c,45,109,TR("Kies daar:","Then pick:","Potem wybierz:"),F18,MUT); T(c,45,130,DESK_NAME,F18,YEL); return; }
  if(u.gtvState==1){ T(c,45,48,TR("Verbinden…","Connecting…","Łączenie…"),F25); T(c,45,74,TR("met je Google TV","to your Google TV","z Twoim Google TV"),F18,MUT); if(!u.keys||u.gtvSlow){ T(c,45,107,TR("Lukt het niet?","Not working?","Nie działa?"),F18,MUT); T(c,45,126,gtvAgain(u),F16,YEL); } return; }
  T(c,45,21,"Google TV",F18,MUT); T(c,232,22,GFN[u.gfn%12],F20,u.gtvFlash?OK:PNK,R_);
  for(int i=0;i<12;i++){ int x=44+i%4*48,y=30+i/4*35; bool s=i==u.gfn; c.fillSmoothRoundRect(x,y,45,32,5,K(c,s?PNK:BTN)); I(c,x+10,y+4,(Ico)GTV_ICO[i],IC25,s?on(PNK):FG); } }
#endif
#if DESK_CAST
static void mmss(char* b,uint32_t s){ if(s>=3600) sprintf(b,"%u:%02u:%02u",(unsigned)(s/3600),(unsigned)(s/60%60),(unsigned)(s%60)); else sprintf(b,"%u:%02u",(unsigned)(s/60),(unsigned)(s%60)); }
static const char* castFail(const Ui& u){ return u.castState==CS_NOWIFI?TR("Geen wifi","No Wi-Fi","Brak Wi-Fi"):u.castState==CS_NONE?TR("Niets gevonden","Nothing found","Nic nie znaleziono"):TR("Geen verbinding","No connection","Brak połączenia"); }
static const char* castOn(const Ui& u){ static char b[56]; if(u.castState==CS_NONE) sprintf(b,TR("op %u netwerken","on %u networks","w %u sieciach"),u.castNets); else sprintf(b,TR("op %s","on %s","w sieci %s"),u.castNet); return b; }   // waar hij zoekt of gezocht heeft
static const char* castWhy(const Ui& u){ return u.castState==CS_LOST?u.castDev:u.castState==CS_NONE?u.castNets>1?castOn(u):TR("Zelfde wifi als de tv?","Same Wi-Fi as the TV?","To samo Wi-Fi co TV?"):TR("Instellingen, Wifi koppelen","See Settings, Pair Wi-Fi","Ustawienia, Połącz z Wi-Fi"); }
static const char* castFnName(const Ui& u){ static const char* const FT[LANG_COUNT][CAST_FN]={{"Play","Back 10 s","Forward 30 s","Stop casting","Device"},{"Start","10 s terug","30 s verder","Stop casten","Apparaat"},{"Odtwórz","10 s wstecz","30 s naprzód","Zakończ przesył","Urządzenie"}}; int f=u.castFn%CAST_FN; return f==CAST_PLAY&&u.castPlaying?TR("Pauze","Pause","Pauza"):FT[gLang][f]; }
static const char* castAppName(const Ui& u){ return u.castApp[0]?u.castApp:TR("Er speelt niets","Nothing playing","Nic nie jest odtwarzane"); }
static void castBtn(Cv& c,const Ui& u,int i,int x,int y,int w,int h,int r){ const bool s=i==u.castFn%CAST_FN,can=u.castCan>>i&1; const uint32_t k=can?s?on(PNK):FG:s?mix(PNK,on(PNK),old()?100:45):old()?mix(BG,FG,50):DIM; c.fillSmoothRoundRect(x,y,w,h,r,K(c,s?PNK:BTN)); const int m=x+w/2; y+=h/2;   // een knop; gedimd als hij nu niets doet
  switch(i){ case CAST_PLAY: if(u.castPlaying){ R(c,m-8,y-9,6,19,k); R(c,m+2,y-9,6,19,k); } else c.fillTriangle(m-6,y-10,m-6,y+10,m+10,y,K(c,k)); break;
    case CAST_BACK: T(c,m,y+7,"−10",F20,k,C_); break; case CAST_FWD: T(c,m,y+7,"+30",F20,k,C_); break; case CAST_STOP: c.fillSmoothRoundRect(m-9,y-9,18,18,2,K(c,k)); break; default: I(c,m-14,y-14,I_CAST,IC28,k); } }
static void cast(Cv& c,const Ui& u){ rail(c,u,I_CAST,th->m[2]); char b[48];
  switch(u.castState){
    case CS_WIFI: wait(c,TR("Verbinden…","Connecting…","Łączenie…"),TR("met je wifi","to your Wi-Fi","z Twoim Wi-Fi")); return;
    case CS_SEARCH: wait(c,TR("Zoeken…","Searching…","Szukam…"),""); TF(c,138,90,castOn(u),F18,MUT,187,C_); return;
    case CS_CONNECT: T(c,45,64,TR("Verbinden…","Connecting…","Łączenie…"),F25); TF(c,45,90,u.castDev,F18,MUT,187); return;
    case CS_NOWIFI: case CS_NONE: case CS_LOST: T(c,45,48,castFail(u),F25);
      if(u.castState==CS_LOST) TF(c,45,74,castWhy(u),F18,MUT,187); else T(c,45,74,castWhy(u),F18,MUT); T(c,45,110,TR("KEY1: opnieuw","KEY1: try again","KEY1: spróbuj ponownie"),F18,YEL); return;
    case CS_LIST: { int n=u.castCount,a=u.castSel/3*3; T(c,45,22,TR("Kies een apparaat","Choose a device","Wybierz urządzenie"),F20,PNK);
      for(int i=a;i<n&&i<a+3;i++){ int y=32+(i-a)*34; bool s=i==u.castSel; c.fillSmoothRoundRect(44,y,188,31,5,K(c,s?PNK:BTN)); TF(c,53,y+22,u.castList[i],F20,s?on(PNK):FG,170); } return; }
    default: break; }
  const char* fn=castFnName(u); T(c,232,21,fn,F20,!(u.castCan>>u.castFn%CAST_FN&1)?MUT:u.castFlash?OK:PNK,R_); TF(c,45,21,u.castDev,F18,MUT,180-W(c,fn,F20));
  const char* app=castAppName(u); TF(c,45,47,u.castMedia&&u.castTitle[0]?u.castTitle:app,F20,FG,187);
  if(u.castMedia){ char p[12],d[12]; mmss(p,u.castPos); mmss(d,u.castDur); if(u.castDur) sprintf(b,"%s / %s",p,d); else strcpy(b,p); T(c,232,67,b,F18,MUT,R_); if(u.castTitle[0]) TF(c,45,67,app,F18,MUT,180-W(c,b,F18)); if(u.castDur) bar(c,45,74,187,3,(float)u.castPos/u.castDur,PNK); }
  for(int i=0;i<CAST_FN;i++) castBtn(c,u,i,44+i*38,86,36,42,5); }
#endif
static uint32_t learnText(const Ui& u,const char*& a,const char*& d){ a=TR("Druk op de knop","Press the button","Naciśnij przycisk"); d=TR("Vanaf 30 cm, kort drukken","From 30 cm, short press","Z 30 cm, krótko"); uint32_t col=FG; if(u.learnState==1){a=TR("Code ontvangen","Code received","Kod odebrany");d=TR("Druk nog 1 keer","Press once more","Naciśnij jeszcze raz");col=OK;} else if(u.learnState==2){a=TR("Opgeslagen","Saved","Zapisano");d=u.keys==KEYS_GUIDE?TR("KEY2: volgende knop","KEY2: next button","KEY2: następny przycisk"):TR("KEY1: volgende knop","KEY1: next button","KEY1: następny przycisk");col=OK;} else if(u.learnState==3){a=TR("Klopt niet, opnieuw","No match, try again","Nie pasuje, jeszcze raz");d=TR("Druk op dezelfde knop","Press the same button","Naciśnij ten sam przycisk");col=CRED;} return col; }
static void learn(Cv& c,const Ui& u){ rail(c,u,I_LEER,th->m[2]); char b[40]; sprintf(b,TR("Leren: %s","Learn: %s","Nauka: %s"),FN[u.learnFn%5]); T(c,45,24,b,F20,PNK);
  if(u.rawLen){ uint32_t tot=0; for(int i=0;i<u.rawLen;i++) tot+=u.raw[i]; float x=45; if(!tot)tot=1; for(int i=0;i<u.rawLen;i++){ float x2=x+187.f*u.raw[i]/tot; if(!(i&1)) R(c,(int)x,44,x2-x<1?1:(int)(x2-x),30,FG); x=x2; } R(c,45,74,187,1,DIM); } else R(c,45,60,187,1,DIM);
  const char *a,*d; const uint32_t col=learnText(u,a,d);
  T(c,45,101,a,F20,col); T(c,45,124,d,F18,MUT); }
static void sound(Cv& c,const Ui& u){ rail(c,u,I_EAR,th->m[2]); char b[16]; sprintf(b,"%u",u.db); int w=T(c,44,51,b,D56); T(c,48+w,51,"dB",F25,MUT); sprintf(b,TR("piek %u","peak %u","maks. %u"),u.dbPeak); T(c,232,26,b,F20,th->one?FG:YEL,R_); T(c,232,49,TR("schatting","estimate","szacunkowo"),F18,MUT,R_);
  for(int i=0;i<20;i++){ int h=(u.dbHist[i]-30)*52/65; if(h<2)h=2; if(h>52)h=52; R(c,45+(int)(i*9.45f),114-h,7,h,u.dbHist[i]>75?(th->one?FG:YEL):th->one?mix(BG,FG,65):PNK); } T(c,45,131,TR("20 sec geleden","20 sec ago","20 s temu"),F16,MUT); T(c,232,131,TR("nu","now","teraz"),F16,MUT,R_); }
static const char* memoTitle(const Ui& u){ const char* const t[4]={TR("Spraakmemo","Voice memo","Memo głosowe"),TR("Opname","Recording","Nagrywanie"),TR("Afspelen","Playing","Odtwarzanie"),TR("Opslaan…","Saving…","Zapisywanie…")}; return t[u.memoState&3]; }
static const char* memoHint(const Ui& u){ return u.memoHas?(u.keys?TR("KEY2: afspelen","KEY2: play","KEY2: odtwórz"):TR("Lang KEY1: afspelen","Hold KEY1: play","Przytrzymaj KEY1: odtwórz")):TR("Nog geen opname","No recording yet","Brak nagrania"); }
static void memo(Cv& c,const Ui& u){ bool rec=u.memoState==1; uint32_t col=rec?CRED:PNK,fill=rec?CRED:th->m[2]; rail(c,u,I_MIC,fill); char b[24]; int x=45; if(rec){ c.fillSmoothCircle(52,17,6,K(c,CRED)); x=64; } T(c,x,24,memoTitle(u),F20,col);
  if(rec){ uint32_t l=u.memoMax-u.memoSecs; sprintf(b,TR("nog %u:%02u","%u:%02u left","zostało %u:%02u"),(unsigned)(l/60),(unsigned)(l%60)); T(c,232,24,b,F18,MUT,R_); }
  if(u.memoState==1||u.memoState==2) for(int i=0;i<24;i++){ int h=2+u.memoHist[i]*38/255; R(c,45+(int)(i*7.85f),56-h/2,5,h,FG); } else { T(c,45,52,memoHint(u),F18,MUT); T(c,45,72,TR("Nieuwe opname wist de oude","A new memo replaces the old","Nowe nagranie zastąpi stare"),F16,MUT); }
  sprintf(b,"%u:%02u",(unsigned)(u.memoSecs/60),(unsigned)(u.memoSecs%60)); T(c,44,123,b,D56); if(u.memoState!=3){ R(c,160,82,80,42,full(fill)); T(c,200,111,u.memoState?"Stop":TR("Opnemen","Record","Nagraj"),u.memoState&&!old()?F25:F20,on(full(fill)),C_); } }
static void steps(Cv& c,const Ui& u){ rail(c,u,I_SHOE,th->m[3]); char b[16]; thou(b,u.steps); T(c,44,46,b,D56); T(c,232,28,TR("doel","goal","cel"),F18,MUT,R_); thou(b,u.goal); T(c,232,46,b,F20,FG,R_); bar(c,45,55,187,9,u.goal?(float)u.steps/u.goal:0,YEL);
  int last=u.now.tm_hour,first=last>10?last-10:0; uint16_t mx=200; for(int i=0;i<11;i++) if(u.hist[first+i>23?23:first+i]>mx) mx=u.hist[first+i]; for(int i=0;i<11;i++){ int v=u.hist[first+i],h=v*42/mx; if(h<2)h=2; R(c,45+(int)(i*17.2f),114-h,14,h,v>mx*2/3?YEL:mix(BG,YEL,50)); }
  sprintf(b,TR("%d uur","%d h","%d:00"),first); T(c,45,130,b,F16,MUT); sprintf(b,TR("%d uur","%d h","%d:00"),first+10); T(c,232,130,b,F16,MUT,R_); }
static void lap(char* b,uint32_t ms){ sprintf(b,TR("%u:%02u,%u","%u:%02u.%u","%u:%02u,%u"),(unsigned)(ms/60000),(unsigned)(ms/1000%60),(unsigned)(ms/100%10)); }
static const char* swHint(const Ui& u){ return !u.swRun&&!u.swMs&&u.keys!=KEYS_GUIDE?"":u.keys==KEYS_GUIDE&&!u.swRun?u.swMs?TR("Lang KEY2: wissen","Hold KEY2: reset","Przytrzymaj KEY2:\nwyzeruj"):"":u.keys?(u.swRun?TR("KEY2: ronde","KEY2: lap","KEY2: okrążenie"):TR("KEY2: wissen","KEY2: reset","KEY2: wyzeruj")):u.swRun?TR("Lang KEY1: ronde","Hold KEY1: lap","Przytrzymaj KEY1:\nokrążenie"):TR("Lang KEY1: wissen","Hold KEY1: reset","Przytrzymaj KEY1:\nwyzeruj"); }
static void stopw(Cv& c,const Ui& u){ rail(c,u,I_SW,th->m[3]); char b[16]; uint32_t m=u.swMs/60000; sprintf(b,"%02u:%02u",(unsigned)m,(unsigned)(u.swMs/1000%60)); T(c,44,58,b,D66); sprintf(b,TR(",%u",".%u",",%u"),(unsigned)(u.swMs/100%10)); if(m<1000) T(c,232,58,b,M36,YEL,R_);
  for(int i=0;i<3&&i<u.lapCount;i++){ sprintf(b,TR("Ronde %u","Lap %u","Okr. %u"),u.lapCount-i); T(c,45,86+i*20,b,F18,MUT); lap(b,u.laps[i]); T(c,168,86+i*20,b,F20,FG,R_); } if(!u.lapCount){ const char* k=swHint(u); const char* n=strchr(k,'\n'); if(n){ char l[32]; snprintf(l,sizeof l,"%.*s",(int)(n-k),k); T(c,45,90,l,F18,MUT); T(c,45,110,n+1,F18,MUT); } else T(c,45,90,k,F18,MUT); }
  R(c,184,76,56,48,full(th->m[3])); T(c,212,107,u.swRun?"Stop":"Start",F20,on(full(th->m[3])),C_); }
static const char* timerState(const Ui& u){ return u.timerRun?TR("loopt","active","trwa"):u.timerLeft<u.timerTotal?TR("pauze","paused","pauza"):TR("timer","timer","czas"); }
static const char* alarmDayText(const Ui& u){ return u.alarmDays==0x3E?TR("ma–vr","Mon–Fri","pn–pt"):u.alarmDays==0x7F?TR("elke dag","every day","codziennie"):u.alarmDays==0x41?TR("za–zo","Sat–Sun","sb–nd"):TR("dagen","days","wybrane"); }
static void timer_(Cv& c,const Ui& u){ rail(c,u,I_TIMER,th->m[3]); char b[24]; sprintf(b,"%02u:%02u",(unsigned)(u.timerLeft/60),(unsigned)(u.timerLeft%60)); T(c,44,56,b,D66); T(c,232,31,timerState(u),F18,MUT,R_); sprintf(b,"%u min",(unsigned)(u.timerTotal/60)); T(c,232,54,b,F20,YEL,R_);
  bar(c,45,62,187,9,u.timerTotal?(float)u.timerLeft/u.timerTotal:0,YEL); T(c,45,97,TR("Wekker","Alarm","Budzik"),F18,MUT); if(u.alarmOn){ sprintf(b,"%02u:%02u",u.alarmH,u.alarmM); T(c,45,122,b,F25); T(c,176,97,alarmDayText(u),F18,MUT,R_); } else T(c,45,122,TR("uit","off","wył."),F25,MUT);
  R(c,184,76,56,48,full(th->m[3])); T(c,212,107,u.timerRun?"Stop":"Start",F20,on(full(th->m[3])),C_); }
// Pomodoro. Werk heeft accentkleur 1 van het thema, pauze accentkleur 2.
static void pomoTime(char* b,uint32_t s){ sprintf(b,"%02u:%02u",(unsigned)(s/60),(unsigned)(s%60)); }
static const char* pomoState(const Ui& u){ return u.pomoRun?(u.pomoBrk?TR("Pauze","Break","Przerwa"):TR("Werken","Focus","Praca")):u.pomoLeft<u.pomoTotal?TR("Gestopt","Stopped","Pauza"):TR("Klaar","Ready","Gotowe"); }
static bool pomoTill(char* b,const Ui& u){ if(!u.pomoRun||!u.timeOk) return false; int e=(u.now.tm_hour*60+u.now.tm_min+(int)((u.pomoLeft+u.now.tm_sec)/60))%1440; sprintf(b,TR("tot %d:%02d","till %d:%02d","do %d:%02d"),H12(u,e/60),e%60); return true; }
// De ring: een lijst met ronde hoeken van w x h, RING dik, die bovenaan in het midden begint en met de klok meegaat. ringPart() kleurt hem van a tot b, langs de lijst gemeten.
enum { RING=11, RING_R=26 };
static float ringLen(int w,int h){ return 2*(w+h-4*RING_R)+4*(RING_R-RING/2.f)*(float)M_PI/2; }
static void ringPart(Cv& c,int x,int y,int w,int h,float a,float b,uint32_t col){ static constexpr int RO=RING_R,T_=RING; const float q=(RO-T_/2.f)*(float)M_PI/2,sx=w-2*RO,sy=h-2*RO,len[9]={sx/2,q,sy,q,sx,q,sy,q,sx/2}; const int X=x+w,Y=y+h;
  float o=0; for(int i=0;i<9;o+=len[i++]){ float f=fmaxf(a-o,0),t=fminf(b-o,len[i]); if(t<=f) continue;   // stuk voor stuk: recht, hoek, recht...
    if(i&1){ static const int8_t kx[4]={1,1,0,0},ky[4]={0,1,1,0}; int k=i/2; float d=-90+k*90; c.fillArc(kx[k]?X-1-RO:x+RO,ky[k]?Y-1-RO:y+RO,RO-T_+1,RO,d+90*f/q,d+90*t/q,K(c,col)); continue; }
    int m=(int)(f+.5f),n=(int)(t+.5f)-m; if(n<1) n=1;
    switch(i){ case 0: R(c,x+w/2+m,y,n,T_,col); break; case 2: R(c,X-T_,y+RO+m,T_,n,col); break; case 4: R(c,X-RO-m-n,Y-T_,n,T_,col); break; case 6: R(c,x,Y-RO-m-n,T_,n,col); break; default: R(c,x+RO+m,y,n,T_,col); } } }
// Eerst het werk, dan de pauze; gevuld is wat al voorbij is.
static void pomoRing(Cv& c,const Ui& u,int x,int y,int w,int h){ static constexpr int GAP=3; const float P=ringLen(w,h); auto part=[&](float a,float b,uint32_t col){ ringPart(c,x,y,w,h,a,b,col); };
  float p=u.pomoTotal?1-(float)u.pomoLeft/u.pomoTotal:0; if(p<0) p=0; const int wk=u.pomo.work[u.pomoSel],br=u.pomo.brk[u.pomoSel]; const float s=P*fmaxf(.12f,fminf(.88f,(float)wk/(wk+br))),a0=GAP/2.f,a1=s-a0,b0=s+a0,b1=P-a0;
  part(a0,a1,mix(th->bg,th->a1,28)); part(b0,b1,mix(th->bg,th->a2,28)); if(u.pomoBrk) part(b0,b0+(b1-b0)*p,th->a2); part(a0,u.pomoBrk?a1:a0+(a1-a0)*p,th->a1); }
static void pomodoro(Cv& c,const Ui& u){ const uint32_t top=menuCol(MENU_POMO),col=u.pomoBrk?th->a2:th->a1; char b[24]; rail(c,u,I_POMO,top); pomoRing(c,u,44,3,190,88); T(c,66,31,pomoState(u),F18,col); if(pomoTill(b,u)) T(c,212,31,b,F18,th->mut,R_); pomoTime(b,u.pomoLeft); T(c,139,75,b,D56,th->fg,C_);
  for(int i=0;i<POMO_SETS;i++){ int x=45+i*63; bool s=i==u.pomoSel; c.fillSmoothRoundRect(x,96,61,30,6,K(c,s?full(top):mix(th->bg,th->fg,14))); sprintf(b,"%u/%u",u.pomo.work[i],u.pomo.brk[i]); T(c,x+30,118,b,F20,s?on(full(top)):th->mut,C_); } }
// Teller: gewoon doortellen, of herhalingen in sets. Alles volgt uit het aantal klikken. De ring heeft een vak per set; gewoon tellen vult tien vakken, en elk volgend tiental gaat er in een andere tint overheen, zie cntTint().
struct CntNow { bool plain, next, done; int n, set, rep; };   // next: de set is vol en er komt er nog een. set telt vanaf 0
static CntNow cntNow(const Ui& u){ CntNow q={!u.cntSel,false,false,(int)u.cntN,0,0}; if(q.plain) return q; const int r=u.cntReps?u.cntReps:1; if(q.n){ q.set=(q.n-1)/r; q.rep=(q.n-1)%r+1; } if(q.rep==r) (q.set+1<u.cntSets?q.next:q.done)=true; return q; }
static uint32_t cntTint(int i){ i%=3; if(th->one) return mix(BG,th->a1,i==0?48:i==1?72:100); return i==0?mix(BG,th->a1,58):i==1?th->a1:mix(th->a1,FG,60); }   // drie tinten van accent 1: gedempt, vol, en richting de tekstkleur. Bij een thema van een kleur is het accent de tekstkleur, dus daar alleen gedempt
static void cntRing(Cv& c,const Ui& u,const CntNow& q,int x,int y,int w,int h){ const int n=q.plain?10:u.cntSets?u.cntSets:1,ten=q.plain&&q.n?(q.n-1)%10+1:0; const float L_=ringLen(w,h)/n,gap=n==1?0:n>8?4:6; const uint32_t k=q.done?OK:th->a1;
  if(ten) for(int i=0;i<n;i++){ const int lap=(q.n-1)/10-(i>=ten); ringPart(c,x,y,w,h,i*L_+gap/2,(i+1)*L_-gap/2,lap<0?mix(BG,k,26):cntTint(lap)); }   // voorbij ten ligt nog de tint van het vorige tiental
  else for(int i=0;i<n;i++){ const float a=i*L_+gap/2,b=(i+1)*L_-gap/2,p=q.plain?0:i<q.set?1:i==q.set?(float)q.rep/u.cntReps:0; const bool up=q.next&&i==q.set+1; ringPart(c,x,y,w,h,a,b,up?mix(BG,th->a2,60):mix(BG,k,26)); if(p>0) ringPart(c,x,y,w,h,a,a+(b-a)*p,k); } }
static const char* cntOpt(char* b,const Ui& u,int i){ if(!i) strcpy(b,"+1"); else sprintf(b,"%u×%u",u.cnt.reps[i-1],u.cnt.sets[i-1]); return b; }
static void cntPill(Cv& c,const Ui& u,int i,int x,int y,int w,int h,Fnt& f){ const bool s=i==u.cntSel; const uint32_t top=menuCol(MENU_COUNTER); char b[12]; cntOpt(b,u,i); Fnt& g=fit(c,b,w-4,{old()?&F20:&f,&F20,&F18,&F16}); c.fillSmoothRoundRect(x,y,w,h,6,K(c,s?full(top):mix(BG,FG,14))); T(c,x+w/2,y+h/2+(&g==&F25?9:7),b,g,s?on(full(top)):MUT,C_); }
static void tick_(Cv& c,float x,float y,float s,float w,uint32_t col){ seg(c,x-s*.5f,y,x-s*.12f,y+s*.38f,w,col); seg(c,x-s*.12f,y+s*.38f,x+s*.55f,y-s*.42f,w,col); }   // vinkje
static void counter(Cv& c,const Ui& u){ rail(c,u,I_COUNT,menuCol(MENU_COUNTER)); const CntNow q=cntNow(u); char b[32]; cntRing(c,u,q,44,3,190,88);
  if(q.next){ T(c,139,34,TR("Nu","Next","Teraz"),F20,MUT,C_); sprintf(b,TR("Set %d van %d","Set %d of %d","Seria %d z %d"),q.set+2,u.cntSets); T(c,139,70,b,fit(c,b,160,{&M36,&F25}),th->a2,C_); }
  else if(q.done){ const char* s=TR("Klaar!","Done!","Koniec!"); const int w=W(c,s,M36),x=139-(w+38)/2; tick_(c,x+13,48,26,3.6f,OK); T(c,x+38,58,s,M36,FG); sprintf(b,"%u×%u",u.cntReps,u.cntSets); T(c,x+38+w/2,76,b,F18,MUT,C_); }   // vinkje en tekst samen in het midden
  else { if(q.plain) strcpy(b,menuName(MENU_COUNTER)); else sprintf(b,TR("Set %d/%d","Set %d/%d","Seria %d/%d"),q.set+1,u.cntSets); T(c,66,31,b,F18,th->a1); if(!q.plain){ sprintf(b,TR("van %d","of %d","z %d"),u.cntReps); T(c,212,31,b,F18,MUT,R_); } sprintf(b,"%d",q.plain?q.n:q.rep); T(c,139,75,b,D56,FG,C_); }
  for(int i=0;i<=CNT_SETS;i++) cntPill(c,u,i,44+i*48,96,46,30,F20); }
// Dobbelen: steen, twee stenen, munt of 1-100. Gedimd zolang hij rolt en tot de eerste worp.
static void letter(Cv& c,float x,float y,char ch,float k,uint32_t col){   // letter op de munt, k = hoe breed je hem ziet; in lijnen, want lettertypes zijn niet in te drukken
  static const struct { char ch; int8_t n; int8_t p[8][4]; } LT[]={{'H',3,{{-12,-18,-12,18},{12,-18,12,18},{-12,0,12,0}}},{'T',2,{{-14,-18,14,-18},{0,-18,0,18}}},{'K',3,{{-11,-18,-11,18},{12,-18,-9,3},{-4,-1,13,18}}},{'O',8,{{-6,-18,6,-18},{6,-18,14,-9},{14,-9,14,9},{14,9,6,18},{6,18,-6,18},{-6,18,-14,9},{-14,9,-14,-9},{-14,-9,-6,-18}}},{'R',6,{{-11,18,-11,-18},{-11,-18,5,-18},{5,-18,12,-9},{12,-9,5,0},{5,0,-11,0},{0,0,13,18}}},{'M',4,{{-16,18,-16,-18},{16,18,16,-18},{-16,-18,0,8},{16,-18,0,8}}}};
  for(auto& l:LT) if(l.ch==ch) for(int i=0;i<l.n;i++) seg(c,x+l.p[i][0]*k,y+l.p[i][1],x+l.p[i][2]*k,y+l.p[i][3],4.5f*(.5f+k/2),col); }
// Een dobbelsteen van het spel. In Oldschool is hij voor en tijdens de worp een omtrek met grijze ogen, want een heel vlak in grijs leidt af.
static void gdie(Cv& c,const Ui& u,int x,int y,int s,int n,uint32_t col){ if(!old()||u.diceLit){ die(c,x,y,s,n,col,th->bg); return; } c.fillSmoothRoundRect(x,y,s,s,(s*13+50)/100,K(c,FG)); die(c,x+2,y+2,s-4,n,BG,mix(BG,FG,50)); }
static void coin(Cv& c,const Ui& u,int x,int y,int r,uint32_t col){ float k=fabsf(u.diceTurn); bool head=(u.diceVal[0]==1)==(u.diceTurn>=0); int w=(int)(r*k+.5f); if(w>r-2) c.fillSmoothCircle(x,y,r,K(c,col)); else c.fillEllipse(x,y,w<2?2:w,r,K(c,col)); const bool thin=old()&&!u.diceLit; if(thin&&w>4) c.fillEllipse(x,y,w-2,r-2,K(c,BG)); if(k>.35f) letter(c,x,y,head?TR('K','H','O'):TR('M','T','R'),k,thin?mix(BG,FG,50):th->bg); }
static void dice(Cv& c,const Ui& u){ rail(c,u,I_DICE,th->m[3]); uint32_t col=u.diceLit||old()?th->fg:mix(th->bg,th->fg,52),pill=mix(th->bg,th->fg,14); char b[8]; const int x=138,y=52;
  if(u.dice==DICE_1) gdie(c,u,x-44,y-44,88,u.diceVal[0],col);
  else if(u.dice==DICE_2){ gdie(c,u,47,y-42,84,u.diceVal[0],col); gdie(c,u,145,y-42,84,u.diceVal[1],col); }
  else if(u.dice==DICE_COIN) coin(c,u,x,y,44,col);
  else { sprintf(b,"%u",u.diceVal[0]); T(c,x,y+36,b,D102,col,C_); }
  for(int i=0;i<DICE_MODES;i++){ int px=43+i*49; bool s=i==u.dice; uint32_t bg=s?YEL:pill,fg=s?on(YEL):th->mut; c.fillSmoothRoundRect(px,106,46,24,5,K(c,bg)); if(i<=DICE_2){ T(c,px+13,125,i?"2":"1",F20,fg,C_); die(c,px+22,110,16,5,fg,bg); } else { const char* n=i==DICE_COIN?TR("Munt","Coin","Moneta"):"100"; T(c,px+23,125,n,W(c,n,F20)>42?F16:F20,fg,C_); } } }
static void batLeft(char* b,const Ui& u){ if(u.daysLeft>=2) sprintf(b,TR("%d dagen","%d days","%d dni"),(int)(u.daysLeft+.5f)); else sprintf(b,TR("%d uur","%d h","%d godz."),(int)(u.daysLeft*24+.5f)); }
static void volt(char* b,uint16_t mv,const char* v=" V"){ if(mv) sprintf(b,TR("%u,%03u%s","%u.%03u%s","%u,%03u%s"),mv/1000,mv%1000,v); else strcpy(b,"–"); }   // 0: niet gemeten, of er is geen kabel
// De tweede bladzijde, om na te kijken wat er echt gemeten wordt. De regels: de kabel, waar deze accu vol is, en de spanning waar het percentage uit komt (tijdens het laden zonder wat de lader erbij doet).
static void batRow(char* n,char* v,const Ui& u,int i,const char* unit=" V"){ if(i==0) strcpy(n,TR("Kabel","Cable","Kabel")); else if(i==1) strcpy(n,TR("Vol bij","Full at","Pełna przy")); else sprintf(n,TR("%u%% uit","%u%% from","%u%% z"),u.bat); volt(v,i==0?u.batUsb:i==1?u.batFull:u.batCalc,unit); }
static const char* battNote(char* n,const Ui& u){ sprintf(n,"%s · %02X/%02X %02X",TR("gemeten","measured","pomiar"),u.lcd[0],u.lcd[1],u.lcd[2]); return n; }   // de codes: wat het scherm zei bij het opstarten, voor het zoeken naar het zwarte scherm
static void battV(Cv& c,const Ui& u){ rail(c,u,I_BAT,th->m[4]); char b[24],n[24]; volt(b,u.batMv,""); const int w=T(c,44,48,b,D56,u.charging?OK:u.bat<=15?CRED:FG); T(c,48+w,48,"V",F25,MUT); T(c,45,68,battNote(n,u),F16,MUT);
  for(int i=0;i<3;i++){ batRow(n,b,u,i); T(c,45,90+i*19,n,F18,pal.d[i]); T(c,232,90+i*19,b,F20,FG,R_); } }
static void batt(Cv& c,const Ui& u){ if(u.batPage){ battV(c,u); return; } rail(c,u,I_BAT,th->m[4]); char b[24]; batTxt(b,u); const int pw=T(c,44,48,b,D56,u.charging?OK:u.bat<=15?CRED:FG); if(u.charging){ T(c,232,26,TR("aan de lader","on charger","podłączono"),F18,MUT,R_); T(c,232,49,u.bat>=99?TR("Vol","Full","Pełna"):TR("Laden","Charging","Ładuje"),F25,OK,R_);} else { T(c,232,26,TR("nog ongeveer","about","jeszcze ok."),F18,MUT,R_); batLeft(b,u); T(c,232,49,b,fit(c,b,182-pw,{&F25,&F20,&F18}),u.daysLeft<2?CRED:OK,R_); }
  float t=u.mAhScreen+u.mAhRadio+u.mAhSleep; if(t<=0) t=1; int w1=(int)(183*u.mAhScreen/t),w2=(int)(183*u.mAhRadio/t); R(c,45,62,w1,14,pal.d[0]); R(c,47+w1,62,w2,14,pal.d[1]); R(c,49+w1+w2,62,183-w1-w2,14,pal.d[2]);
  const char* n[3]={TR("Scherm","Screen","Ekran"),"Radio",TR("Slaap","Sleep","Uśpienie")}; float v[3]={u.mAhScreen,u.mAhRadio,u.mAhSleep}; uint32_t *cl=pal.d; for(int i=0;i<3;i++){ int x=45+i*68; T(c,x,94,n[i],F18,cl[i]); sprintf(b,TR("%d,%d","%d.%d","%d,%d"),(int)v[i],(int)(v[i]*10)%10); T(c,x,112,b,F20); } T(c,45,130,TR("mAh vandaag, geschat","mAh today, estimated","mAh dzisiaj, szacunkowo"),F16,MUT); }
// Verbonden: het netwerk, het adres en een QR-code die de instellingenpagina opent. Zelfde beeld tijdens het koppelen en erna.
static void linkQr(Cv& c,const Ui& u,int x,int y){ R(c,x,y,99,99,0xFFFFFF); c.qrcode(u.linkUrl,x+6,y+6,87,3); }
static const char* noNet(){ return TR("geen internet","no internet","brak internetu"); }
static void link(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); TF(c,45,23,u.linkNet,F25,FG,187); T(c,45,52,TR("Verbonden","Connected","Połączono"),F20,OK); if(u.linkNoNet) T(c,45,70,noNet(),F16,CRED); const int y=u.linkNoNet?90:78; T(c,45,y,TR("Scan voor de","Scan for the","Skanuj po"),F16,MUT); T(c,45,y+16,TR("instellingen","settings","ustawienia"),F16,MUT); T(c,45,125,u.linkIp,F16,YEL); linkQr(c,u,139,33); }
static const char* pairWhy(const Ui& u){ return u.pairWhy==PW_PASS?TR("Verkeerd wachtwoord","Wrong password","Błędne hasło"):u.pairWhy==PW_GONE?TR("Netwerk niet gevonden","Network not found","Nie znaleziono sieci"):TR("Het netwerk antwoordt niet","The network didn't answer","Sieć nie odpowiada"); }
static const char* pairFix(const Ui& u){ return u.pairHot?TR("Zet de hotspot uit en probeer opnieuw","Turn the hotspot off and try again","Wyłącz hotspot i spróbuj ponownie"):TR("Probeer het opnieuw op je telefoon","Try again on your phone","Spróbuj ponownie na telefonie"); }
static int keyTip(Cv& c,int x,int cy,int k,const char* s,int room,Al a=L); static const char* stopTxt();   // in settings.h
static void pairStop_(Cv& c){ keyTip(c,45,125,2,stopTxt(),187); }   // elke stap is te stoppen, en dan is er niets veranderd
static void pair(Cv& c,const Ui& u){ if(u.pairState==PS_OK){ link(c,u); return; } rail(c,u,I_WIFI,th->m[0]); char b[40];
  if(u.pairState==PS_QR){ R(c,36,0,135,135,0xFFFFFF); c.qrcode(u.qr,45,9,117,3); T(c,177,20,TR("Scan","Scan","Skanuj"),F20); T(c,177,38,TR("met je","with a","kod"),F18,MUT); { const char* q=TR("telefoon","phone","telefonem"); T(c,177,55,q,W(c,q,F18)>60?F16:F18,MUT); } T(c,177,79,TR("sluit over","closes in","zostało"),F16,MUT); sprintf(b,"%u:%02u",u.pairLeft/60,u.pairLeft%60); T(c,177,98,b,F20,YEL); keyTip(c,177,124,2,stopTxt(),62); return; }
  if(u.pairState==PS_PHONE){ T(c,45,21,TR("Telefoon verbonden","Phone connected","Telefon połączony"),F20,OK); T(c,45,44,TR("Kies je netwerk op de","Pick your network on","Wybierz sieć na stronie,"),F18); T(c,45,61,TR("pagina die opent.","the page that opens.","która się otworzy."),F18); T(c,45,83,TR("Opent er niets? Ga naar","Nothing opens? Go to","Nic się nie otwiera? Wejdź na"),F18,MUT); T(c,45,103,AP_ADDR,F20,YEL); }
  else if(u.pairState==PS_HOT){ T(c,45,21,TR("Zet je hotspot aan","Turn on your hotspot","Włącz hotspot"),F20,YEL); TF(c,45,42,u.pairNet,F20,FG,187); T(c,45,62,TR("Laat dat scherm open.","Keep its screen open.","Zostaw otwarty jego ekran."),F18,MUT); T(c,45,79,TR("Alleen 2,4 GHz werkt.","Only 2.4 GHz works.","Działa tylko 2,4 GHz."),F18,MUT); sprintf(b,"%u:%02u",u.pairLeft/60,u.pairLeft%60); T(c,45,103,TR("zoeken…","searching…","szukam…"),F18,MUT); T(c,232,103,b,F20,YEL,R_); }
  else if(u.pairState==PS_TEST) wait(c,TR("Verbinden…","Connecting…","Łączenie…"),u.pairNet);
  else if(u.pairState==PS_SCAN) wait(c,TR("Koppelen","Pairing","Łączenie z Wi-Fi"),TR("netwerken zoeken…","looking for networks…","szukam sieci…"));
  else { T(c,45,25,TR("Niet gelukt","Didn't work","Nie udało się"),F25,CRED); TF(c,45,47,u.pairNet,F20,FG,187); T(c,45,67,pairWhy(u),F18); wrap(c,45,87,pairFix(u),F18,MUT,187,17); }
  pairStop_(c); }
static const char* netKind(const Ui& u,int i){ return u.savedHot>>i&1?TR("hotspot, als laatste","hotspot, used last","hotspot, na końcu"):savedTxt(); }
static const char* forgetHint(const Ui& u){ return u.keys==KEYS_GUIDE?TR("KEY1: vergeten","KEY1: forget","KEY1: usuń"):TR("houd KEY1: vergeten","hold KEY1: forget","KEY1 dłużej: usuń"); }
static const char* addTxt(); static const char* withPhone(){ return TR("met je telefoon","with your phone","telefonem"); }
static void nets(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[4]);   // de eerste rij voegt er een toe
  rows(c,u.savedCount+1,u.savedSel,mix(BG,CBLU,22),[&](int i,int y){ TF(c,45,y+20,i?u.saved[i-1]:addTxt(),F20,FG,187); T(c,45,y+38,!i?withPhone():i==u.savedSel?forgetHint(u):netKind(u,i-1),F18,MUT); }); }
static void forget(Cv& c,const Ui& u){ rail(c,u,I_WIFI,CRED); T(c,45,28,TR("Netwerk vergeten?","Forget network?","Zapomnieć sieć?"),F20,CRED); TF(c,45,56,u.saved[(u.savedSel+SAVED_MAX-1)%SAVED_MAX],F25,FG,187); T(c,45,98,"KEY1",F20,YEL); T(c,100,98,TR("vergeten","forget","zapomnij"),F20); T(c,45,123,"KEY2",F20,YEL); T(c,100,123,TR("bewaren","keep","zostaw"),F20); }
static void alarm_(Cv& c,const Ui& u){ char h[4],m[4],b[16]; const uint32_t bg=menuCol(u.alarmApp),ink=on(bg); c.fillScreen(K(c,bg)); hhmm(h,m,u); I(c,9,32,(Ico)MENU_ICO[u.alarmApp],IC70,ink); T(c,92,38,u.alarmText?u.alarmText:"",F25,ink); sprintf(b,"%s:%s",h,m); T(c,90,92,b,D66,ink); T(c,92,121,TR("Druk op een knop","Press any button","Naciśnij przycisk"),F20,ink); }

static void msg(Cv& c,const Ui& u){ c.fillScreen(K(c,BG)); T(c,120,64,u.msg1,W(c,u.msg1,F25)>228?F20:F25,FG,C_); T(c,120,92,u.msg2,F18,MUT,C_); }
static void boot(Cv& c,const Ui& u){ c.fillScreen(K(c,BG)); T(c,120,52,"StickDesk",M36,FG,C_); T(c,120,74,"M5Stack StickS3",F18,th->a1,C_); bar(c,30,91,180,5,u.boot,th->a1); T(c,120,120,u.msg2,F18,MUT,C_); }

#include "portrait.h"
#include "weatherui.h"
#include "settings.h"
// Elk scherm bestaat twee keer: liggend (hierboven) en staand (p_ ervoor, in portrait.h). De vorm van het beeld bepaalt welke het wordt.
#define DRAW(f) (tall?p_##f(c,u):f(c,u))
// ---- De stippen ------------------------------------------------------------------------
// Overal waar je met een knop ergens doorheen loopt: elke druk is een stip verder. Hier staat op welk scherm dat is; uiDraw zet de stippen.
int uiDots(Screen s,const Ui& u,int& at){ at=0; auto list=[&](int n,int sel){ at=sel; return n; };
  switch(s){ case S_MENU: { int n=0; for(int i=0;i<MENU_COUNT;i++) if(i==MENU_COUNT-1||!(u.hide>>i&1)){ if(i==u.menu) at=n; n++; } return n; }
    case S_SETTINGS: return list(SET_COUNT,u.setSel); case S_WIFI: return u.busy?0:list(u.netCount,u.sel); case S_BLE: return u.busy?0:list(u.devCount,u.sel); case S_NETS: return list(u.savedCount+1,u.savedSel);
    case S_WDETAIL: return u.keys!=KEYS_CLASSIC?list(u.netCount,u.sel):0;   // bij classic kun je hier niet door naar het volgende netwerk
    case S_LEARN: return list(5,u.learnFn%5); case S_BATT: return list(2,u.batPage); case S_CAST: return u.castState==CS_LIST?list(u.castCount,u.castSel):0;
    case S_WEATHER: { const char *a,*b; if(wxNone(u,a,b)) return 0; int n=0; for(int i=0;i<WXP_COUNT;i++) if(u.wx.has>>i&1){ if(i==u.wxPage) at=n; n++; } return n; }
    default: return 0; } }
// Tot en met DOTS is er een stip per ding en loopt de actieve erlangs. Bij meer rekt de actieve zich uit naar de volgende stip, waarna de hele rij hem terugbrengt naar het midden: zo loop je eindeloos rond. De randen vervagen.
static void dots(Cv& c,const Ui& u,int n,int at){ if(n<2) return; enum { STEP=9 }; const bool tall=c.height()>c.width(); const int x=tall?60:18,y=tall?15:61; const int s=n>DOTS&&u.glide&&u.rev?-1:1;   // terug: de rij schuift de andere kant op
 
  if(old()){ const uint32_t v=c.readPixelRGB(x,tall?2:40).g<128?BG:FG; for(int i=0;i<std::min<int>(n,DOTS);i++){ const int d=(2*i-std::min<int>(n,DOTS)+1)*STEP/2; odot(c,tall?x+d:x,tall?y:y+d,n>DOTS?i==DOTS/2:i==at,v); } return; }   // oude stippen glijden niet
  const auto q=tall?c.readPixelRGB(x,2):c.readPixelRGB(x,40); const uint32_t bg=q.r<<16|q.g<<8|q.b,k=on(bg); const float t=u.glide?u.glide/100.f:1;
  auto go=[&](float a,float b){ const float v=t<=a?0:t>=b?1:(t-a)/(b-a); return v*v*(3-2*v); }; auto px=[&](float d){ return tall?x+s*d:x; }; auto py=[&](float d){ return tall?y:y+s*d; };
  auto dot=[&](float d,int a){ c.fillSmoothCircle((int)lroundf(px(d)),(int)lroundf(py(d)),2,K(c,mix(bg,k,a))); }; auto act=[&](float a,float b){ seg(c,px(a),py(a),px(b),py(b),3,k); };
  if(n<=DOTS){ const float o=(n-1)*STEP/2,z=at*STEP-o,v=(u.glide?u.dotFrom:at)*STEP-o; for(int i=0;i<n;i++) dot(i*STEP-o,38); act(v+(z-v)*go(.3f,1),v+(z-v)*go(0,.7f)); return; }
  static const uint8_t A[]={38,38,18,0}; const float off=u.glide?STEP*(1-go(.4f,1)):0,v=off-STEP; for(int i=-3;i<=2;i++){ const float d=i*STEP+off,e=fabsf(d)/STEP; const int j=(int)e; if(e<3) dot(d,(int)(A[j]+((j<3?A[j+1]:0)-A[j])*(e-j))); }
  if(u.glide) act(v+STEP*go(.3f,.75f),v+STEP*go(0,.45f)); else act(0,0); }

static void plain(Cv& c,Screen s,const Ui& u){ const bool tall=c.height()>c.width();   // zonder de stippen
  setTheme(&THEMES[s==S_BOOT?THEME_NEON:u.theme%THEME_COUNT]); zf=u.font%ZCOUNT;   // het opstartscherm heeft vaste kleuren: het thema is nog niet gekozen
  switch(s){
    case S_FACE: switch(u.face){ case FACE_BLOK: DRAW(blok); break; case FACE_ANALOOG: DRAW(analoog); break; case FACE_NIXIE: DRAW(nixie); break; case FACE_HORIZON: DRAW(horizon); break; case FACE_DIGI: DRAW(digi); break; case FACE_RINGEN: DRAW(ringen); break; case FACE_RETRO: DRAW(retro); break; case FACE_WOORD: DRAW(woord); break; case FACE_CONSOLE: DRAW(console_); break; case FACE_SYSTEEM: DRAW(systeem); break; case FACE_STANDBY: standby(c,u); break; default: DRAW(toeren);} break;
    case S_MENU: DRAW(menu); break; case S_WIFI: DRAW(wifi); break; case S_WDETAIL: DRAW(wdetail); break; case S_GUARD: DRAW(guard); break; case S_CHAN: DRAW(chan); break;
    case S_BLE: DRAW(ble); break; case S_TRACK: DRAW(track); break; case S_REMOTE: DRAW(remote); break; case S_LEARN: DRAW(learn); break; case S_SOUND: DRAW(sound); break; case S_MEMO: DRAW(memo); break;
    case S_STEPS: DRAW(steps); break; case S_STOPW: DRAW(stopw); break; case S_TIMER: DRAW(timer_); break; case S_BATT: DRAW(batt); break; case S_SETTINGS: settings(c,u); break; case S_WEB: handover(c,u); break; case S_PAIR: DRAW(pair); break; case S_LINK: DRAW(link); break; case S_NETS: DRAW(nets); break; case S_FORGET: DRAW(forget); break;
    case S_ALARM: DRAW(alarm_); break;
#if DESK_GTV
    case S_GTV: DRAW(gtv); break;
#endif
#if DESK_CAST
    case S_CAST: DRAW(cast); break;
#endif
    case S_POMO: DRAW(pomodoro); break; case S_COUNT: DRAW(counter); break; case S_DICE: DRAW(dice); break; case S_WEATHER: DRAW(weather); break; case S_MSG: DRAW(msg); break; case S_BOOT: DRAW(boot); break;
  } if(old()&&!(s==S_FACE&&u.face==FACE_STANDBY)) hard(c); }
void uiDraw(Cv& c,Screen s,const Ui& u){ plain(c,s,u); int at; const int n=uiDots(s,u,at); dots(c,u,n,at); }
// Een bmp met 16 bits per punt, rij 0 bovenaan. De kop zegt welke bits rood, groen en blauw zijn; rijen zijn een veelvoud van 4 bytes. Een Cv bewaart de hoge byte eerst, een bmp de lage.
static int bmpRow(int w){ return (w*2+3)&~3; }
enum { BMP_HEAD=66 };
size_t bmpSize(int w,int h){ return BMP_HEAD+(size_t)bmpRow(w)*h; }
void bmpWrite(uint8_t* o,const uint8_t* px,int w,int h){ memset(o,0,bmpSize(w,h)); auto p32=[&](int at,uint32_t v){ for(int i=0;i<4;i++) o[at+i]=v>>i*8; };
  o[0]='B'; o[1]='M'; p32(2,bmpSize(w,h)); p32(10,BMP_HEAD); p32(14,40); p32(18,w); p32(22,(uint32_t)-h); o[26]=1; o[28]=16; o[30]=3; p32(34,bmpRow(w)*h); p32(54,0xF800); p32(58,0x07E0); p32(62,0x001F);
  for(int y=0;y<h;y++){ uint8_t* r=o+BMP_HEAD+bmpRow(w)*y; for(int x=0;x<w;x++,px+=2){ *r++=px[1]; *r++=px[0]; } } }
#include "motion.h"
#include "guide.h"
