#include "ui.h"
#include "unpack.h"
#include "fonts.h"
#include "nixie.h"
#include "fonts2.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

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
 {"LCARS","LCARS","LCARS",0x000000,0xFFF3E0,0xB8A08C,0xE8674A,0xFFB65C,0xFF9A2E,0x000000,0x9A5B8F,0xFFFFFF,0x1E1830,{0x99B4FF,0xCC99CC,0xFFBF99,0xFF9A2E,0xDDCCBB},0x9FD98A,0xFF5A4A}};
static const Theme* th=&THEMES[0]; static uint8_t zf=0;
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
enum Ico { I_WIFI, I_SHIELD, I_BARS, I_BT, I_TAG, I_REMOTE, I_EAR, I_MIC, I_SHOE, I_SW, I_TIMER, I_BAT, I_SET, I_POWER, I_VP, I_VM, I_MUTE, I_BRON, I_LEER, I_HOME, I_BACK, I_OK, I_PLAY, I_LEFT, I_UP, I_DOWN, I_RIGHT, I_GTV, I_POMO, I_CAST, I_DICE };   // de laatste drie staan niet in het lettertype, zie tomato(), castIcon() en die()

uint8_t gLang=0;
const char* fontName(int i){ return ZNAME[gLang][i%ZCOUNT]; }
int fontCount(){ return ZCOUNT; }
const char* faceName(int i){ static const char* const n[LANG_COUNT][FACE_COUNT]={{"Rev counter","Block","Analog","Nixie","Horizon","Digital","Rings","Sunset","Words","Twin console","Systems"},{"Toeren","Blok","Analoog","Nixie","Horizon","Digitaal","Ringen","Zonsondergang","Woorden","Dubbele console","Systemen"},{"Obrotomierz","Bloki","Analogowa","Nixie","Horyzont","Cyfrowa","Pierścienie","Zachód słońca","Słowa","Podwójna konsola","Systemy"}}; return n[gLang][i%FACE_COUNT]; }
static const char* const MENU_T[LANG_COUNT][MENU_COUNT]={{"Wi-Fi scan","Wi-Fi guard","Channels","BT scan","Trackers","Google TV","Chromecast","Infrared","Sound","Memo","Steps","Stopwatch","Timer","Pomodoro","Dice","Battery","Settings"},{"Wifi-scan","Wifi-wacht","Kanalen","BT-scan","Trackers","Google TV","Chromecast","Infrarood","Geluid","Memo","Stappen","Stopwatch","Timer","Pomodoro","Dobbelen","Batterij","Instellingen"},{"Skan Wi-Fi","Wi-Fi guard","Kanały","Skan BT","Trackery","Google TV","Chromecast","Podczerwień","Hałas","Memo","Kroki","Stoper","Minutnik","Pomodoro","Kości","Bateria","Ustawienia"}};
static const char* const SET_T[LANG_COUNT][SET_COUNT]={{"Theme","Digits","Background","Motion","Red at night","Brightness","Screen off after","Raise to wake","Rotate screen","Sound","Alarm","Trackers","Time sync","Night mode","TV brand","Clock","Language","Buttons","Shortcut","Web","Pair Wi-Fi"},{"Thema","Cijfers","Achtergrond","Beweging","Nachtrood","Licht","Scherm uit na","Pols optillen","Scherm draaien","Geluid","Wekker","Trackers","Tijd sync","Nachtrust","Tv-merk","Klok","Taal","Knoppen","Sneltoets","Web","Wifi koppelen"},{"Motyw","Cyfry","Tło","Animacja","Czerwień nocą","Jasność","Wygaszanie po","Budzenie gestem","Obrót ekranu","Dźwięk","Budzik","Trackery","Synchr. czasu","Tryb nocny","Marka TV","Zegar","Język","Przyciski","Skrót","Web","Połącz z Wi-Fi"}};
#define MENU_NAMES MENU_T[gLang]
#define SET_NAMES SET_T[gLang]
const char* menuName(int i){ return MENU_NAMES[i%MENU_COUNT]; }
const char* setName(int i){ return SET_NAMES[i%SET_COUNT]; }
int menuStep(uint16_t hide,int from,int dir){ int i=from; do i=(i+dir+MENU_COUNT)%MENU_COUNT; while(i!=MENU_COUNT-1&&(hide>>i&1)); return i; }
int faceStep(uint16_t hide,int from){ for(int n=1;n<FACE_COUNT;n++){ int i=(from+n)%FACE_COUNT; if(!(hide>>i&1)) return i; } return from; }
uint32_t themeWeb(int i,int k){ const Theme& t=THEMES[i%THEME_COUNT]; const uint32_t c[4]={t.bg,t.fg,t.a1,t.a2}; return k<4?c[k]:t.m[(k-4)%5]; }
const char* setOpt(int set,int v){                        // de tekst bij stand v van een instelling met meer dan aan/uit
  static const char* const MOT[LANG_COUNT][3]={{"off","on","on charger"},{"uit","aan","aan de lader"},{"wył.","wł.","przy ładowaniu"}}; static const char* const LI[4]={"20%","40%","70%","100%"}; static const char* const OF[3]={"5 s","10 s","20 s"};
  static const char* const WR[LANG_COUNT][4]={{"off","normal","sensitive","extra"},{"uit","normaal","gevoelig","extra"},{"wył.","normalne","czułe","maks."}}; static const char* const SN[LANG_COUNT][3]={{"off","soft","normal"},{"uit","zacht","normaal"},{"wył.","cichy","normalny"}};
  switch(set){ case SET_THEME: return themeName(v); case SET_FONT: return fontName(v); case SET_BG: return bgName(v); case SET_MOTION: return MOT[gLang][v%3]; case SET_LIGHT: return LI[v&3]; case SET_OFF: return OF[v%3];
    case SET_WRIST: return WR[gLang][v&3]; case SET_ROT: return v?"180°":"0°"; case SET_SOUND: return SN[gLang][v%3]; case SET_CLOCK: return v?TR("12 uur","12 h","12 h"):TR("24 uur","24 h","24 h"); case SET_LANG: return v==LANG_PL?"Polski":v==LANG_NL?"Nederlands":"English"; case SET_KEYS: return v==KEYS_PTYSKJU?"ptyskju-variation":"default"; case SET_HOLD: return !v?TR("geen","none","brak"):v==HOLD_CLOCK?TR("Klok","Clock","Zegar"):MENU_MISSING>>(v-1)&1?"":menuName(v-1); default: return ""; } }
static const uint8_t MENU_COL[MENU_COUNT]={0,0,0,1,1,2,2,2,2,2,3,3,3,3,3,4,4};
static const uint8_t MENU_ICO[MENU_COUNT]={I_WIFI,I_SHIELD,I_BARS,I_BT,I_TAG,I_GTV,I_CAST,I_REMOTE,I_EAR,I_MIC,I_SHOE,I_SW,I_TIMER,I_POMO,I_DICE,I_BAT,I_SET};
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
static Fnt& Zs(){ return *ZF[zf*4]; }
static Fnt& Zm(){ return *ZF[zf*4+1]; }
static Fnt& Zx(){ return *ZF[zf*4+2]; }
static Fnt& Zb(){ return *ZF[zf*4+3]; }
void uiInit() {
#define X(q) q.z=q##_z; q.zn=sizeof q##_z; q.n=q##_n;
  FONTS(X)
  ZFONTS(X)
#undef X
}
enum Al { L, C_, R_ };
static int T(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col=FG,Al a=L) {
  c.setFont(f.get()); c.setTextColor(c.color888(col>>16,col>>8&255,col&255));
  c.setTextDatum(a==L?lgfx::baseline_left:a==C_?lgfx::baseline_center:lgfx::baseline_right);
  return c.drawString(s,x,y);
}
static int W(Cv& c,const char* s,Fnt& f){ c.setFont(f.get()); return c.textWidth(s); }
// Kort een tekst in tot hij past.
static void TF(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col,int maxW,Al a=L) {
  char b[48]; strncpy(b,s,47); b[47]=0;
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
static void I(Cv& c,int x,int y,Ico i,Fnt& f,uint32_t col){ if(i==I_DICE){ bool big=&f==&IC70; auto b=c.readPixelRGB(x,y); die(c,x+(big?6:3),y+(big?6:3),big?58:22,5,col,b.r<<16|b.g<<8|b.b); return; } if(i==I_CAST){ castIcon(c,x,y,&f==&IC70?70:28,col); return; } if(i==I_POMO){ tomato(c,x,y,&f==&IC70?70:28,col); return; } char s[2]={(char)(65+i),0}; c.setFont(f.get()); c.setTextColor(K(c,col)); c.setTextDatum(lgfx::top_left); c.drawString(s,x,y); }
static void bar(Cv& c,int x,int y,int w,int h,float p,uint32_t col){ if(p<0)p=0; if(p>1)p=1; R(c,x,y,w,h,LINE); R(c,x,y,(int)(w*p+.5f),h,col); }
static void seg(Cv& c,float x0,float y0,float x1,float y1,float r,uint32_t col){ c.drawWideLine(x0,y0,x1,y1,r,K(c,col)); }
static void thou(char* b,uint32_t v){ if(v>=1000) sprintf(b,TR("%u.%03u","%u,%03u","%u %03u"),(unsigned)(v/1000),(unsigned)(v%1000)); else sprintf(b,"%u",(unsigned)v); }
static int H12(const Ui& u,int h){ return u.h12?(h+11)%12+1:h; }
static void hhmm(char* h,char* m,const Ui& u){ if(u.timeOk){ sprintf(h,u.h12?"%d":"%02d",H12(u,u.now.tm_hour)); sprintf(m,"%02d",u.now.tm_min);} else { strcpy(h,"--"); strcpy(m,"--"); } }
static void date(char* b,const Ui& u){ if(u.timeOk) sprintf(b,"%s %d %s",DAY[u.now.tm_wday%7],u.now.tm_mday,MON[u.now.tm_mon%12]); else strcpy(b,TR("geen tijd","no time","brak godziny")); }
static void rail(Cv& c,const Ui& u,Ico i,uint32_t col){ char h[4],m[4]; hhmm(h,m,u); c.fillScreen(K(c,BG)); uint32_t k=on(col); R(c,0,0,36,135,col); I(c,4,7,i,IC28,k); T(c,18,106,h,D23,k,C_); T(c,18,127,m,D23,k,C_); }
static void sig(Cv& c,int x,int y,int rssi){ int n=rssi>-55?4:rssi>-67?3:rssi>-78?2:1; for(int j=0;j<4;j++){ int h=6+j*5; R(c,x+(int)(j*6.5f),y-h,5,h,j<n?FG:DIM);} }
static void batTxt(char* b,const Ui& u){ sprintf(b,"%u%%",u.bat); }
static uint32_t batCol(const Ui& u,uint32_t n){ return th==&THEMES[THEME_RED]?n:u.charging?0x7FE0B0:u.bat<=15?0xFF6B4A:n; }

const char* bgName(int i){ static const char* const n[LANG_COUNT][BG_COUNT]={{"Off","Stars","Waves","Snow","Code rain","Aurora"},{"Uit","Sterren","Golven","Sneeuw","Coderegen","Noorderlicht"},{"Brak","Gwiazdy","Fale","Śnieg","Deszcz kodu","Zorza"}}; return n[gLang][i%BG_COUNT]; }
static bool bgFace(uint8_t f){ return f==FACE_TOEREN||f==FACE_DIGI||f==FACE_RINGEN||f==FACE_WOORD; }
bool uiAnimated(const Ui& u){ return u.face==FACE_HORIZON||u.face==FACE_RETRO||(u.bg&&bgFace(u.face)); }
static uint32_t rnd(uint32_t x){ x^=x>>15; x*=0x2C1B3C6Du; x^=x>>12; x*=0x297A2D39u; return x^(x>>15); }
// Bewegende achtergrond in de kleuren van het thema. Alles volgt uit u.ms, er wordt niets onthouden.
static void backdrop(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->bg)); float t=u.ms/1000.f;
  switch(u.bg){
    case BG_STERREN: for(int i=0;i<46;i++){ uint32_t q=rnd(i*77+5); int d=i%3; float x=fmodf((q%2600)/10.f+260-fmodf(t*(6+d*9),260),260)-10; int y=(q>>12)%135; uint32_t k=K(c,mix(th->bg,i%7?th->fg:th->a2,24+d*17)); if(d==2) c.fillRect((int)x,y,2,2,k); else c.drawPixel((int)x,y,k); } break;
    case BG_GOLVEN: for(int w=0;w<3;w++){ uint32_t k=K(c,mix(th->bg,w==1?th->a2:th->a1,10+w*7)); for(int x=0;x<240;x+=2){ int y=(int)(62+w*25+sinf(x*.026f+t*(.9f+w*.35f)+w*2)*9+sinf(x*.011f-t*.6f+w)*7); c.fillRect(x,y,2,135-y,k); } } break;
    case BG_SNEEUW: for(int i=0;i<42;i++){ uint32_t q=rnd(i*131+9); int d=i%3; float y=fmodf((q>>8)%150+t*(12+d*9),150)-8,x=q%240+sinf(t*(.7f+d*.2f)+i)*6; uint32_t k=K(c,mix(th->bg,th->fg,20+d*14)); if(d) c.fillSmoothCircle((int)x,(int)y,d,k); else c.fillRect((int)x,(int)y,2,2,k); } break;
    case BG_CODE: for(int i=0;i<24;i++){ uint32_t q=rnd(i*53+3); float v=24+q%34; int len=6+(q>>9)%6,span=135+len*8,head=(int)fmodf((q>>14)%span+t*v,span)/8; for(int j=0;j<len;j++){ int row=head-j; if(row<0||row>16) continue; uint32_t g=rnd(i*97+row*31+(j?0:(uint32_t)(t*6))); uint32_t k=K(c,mix(th->bg,j?th->a1:th->fg,j?28*(len-j)/len:30)); int x=i*10+2,y=row*8; for(int b=0;b<6;b++) if(g>>b&1||b==(int)(g>>8)%6) c.fillRect(x+(b&1)*3,y+(b>>1)*2,2,2,k); } } break;
    case BG_LICHT: for(int x=0;x<240;x+=3){ float a=sinf(x*.021f+t*.5f)+sinf(x*.047f-t*.8f)*.6f,g=.55f+.45f*sinf(x*.06f+t*1.1f+a); int top=(int)(34+a*14),hh=58+(int)(a*10); uint32_t col=mix(th->a1,th->m[1],(int)(50+45*sinf(x*.015f+t*.4f))); for(int j=0;j<hh;j+=4){ float f=j<10?j/10.f:1-(j-10)/(float)hh; int y=top+hh-10-j; if(y>-4) c.fillRect(x,y,3,4,K(c,mix(th->bg,col,(int)(34*f*g)))); } } break;
  }
}
static void toeren(Cv& c,const Ui& u){
  backdrop(c,u); const float cx=64,cy=70,r=60; int s=u.now.tm_sec; char b[16],h[4],m[4]; uint32_t track=mix(th->bg,th->fg,14);
  for(int i=0;i<=40;i++){ float v=i*1.5f,a=(-135+v*4.5f)*(float)M_PI/180; bool on=v<=s; uint32_t col=v>=50?(on?th->a1:mix(th->bg,th->a1,50)):(on?th->fg:mix(th->bg,th->fg,22)); float r1=r-(i%5==0?14:9);
    seg(c,cx+sinf(a)*r1,cy-cosf(a)*r1,cx+sinf(a)*(r-1),cy-cosf(a)*(r-1),1.3f,col); }
  sprintf(b,"%02d",s); T(c,cx,70+ZH[zf][0]/2-(zf?3:1),b,Zs(),th->a1,C_); T(c,cx,121,TR("sec","sec","sek."),F18,th->mut,C_);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,34+(ZH[zf][0]+1)/2,b,Zs(),th->fg,R_); date(b,u); T(c,233,78,b,F20,th->mut,R_);
  T(c,136,98,u.charging?TR("Laden","Charging","Ładuje"):TR("Accu","Battery","Bateria"),F18,th->mut); batTxt(b,u); T(c,233,98,b,F20,batCol(u,th->fg),R_); R(c,136,102,97,4,track); R(c,136,102,97*u.bat/100,4,batCol(u,th->fg));
  T(c,136,122,TR("Stappen","Steps","Kroki"),F18,th->mut); thou(b,u.steps); T(c,233,122,b,F20,th->fg,R_); R(c,136,126,97,4,track); float p=u.goal?(float)u.steps/u.goal:0; R(c,136,126,(int)(97*(p>1?1:p)),4,th->a1);
}
static void blok(Cv& c,const Ui& u){ char h[4],m[4],b[16]; hhmm(h,m,u); int y=54+(ZH[zf][3]+1)/2; R(c,0,0,120,135,th->pa); R(c,120,0,120,135,th->pb); T(c,60,y,h,Zb(),th->ia,C_); T(c,180,y,m,Zb(),th->ib,C_); date(b,u); T(c,10,127,b,F20,th->ia); batTxt(b,u); T(c,230,127,b,F20,th->ib,R_); }
static void analoog(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->dial)); const float cx=120,cy=67.5f; char b[16]; uint32_t fine=mix(th->dial,th->fg,50),lab=mix(th->a2,th->fg,10);
  for(int i=0;i<60;i++){ if(i<2||(i>28&&i<32)||i==59||i==15||i==45) continue; float a=i*6*(float)M_PI/180,dx=sinf(a),dy=-cosf(a);
    float k=fminf(fabsf(dx)>1e-4f?116/fabsf(dx):1e9f,fabsf(dy)>1e-4f?63/fabsf(dy):1e9f),l=i%5==0?13:5;
    seg(c,cx+dx*k,cy+dy*k,cx+dx*(k-l),cy+dy*(k-l),i%5==0?1.4f:.55f,i%5==0?th->fg:fine); }
  T(c,120,22,"12",F25,th->fg,C_); T(c,120,130,"6",F25,th->fg,C_); T(c,6,76,"9",F25,th->fg); T(c,234,76,"3",F25,th->fg,R_);
  if(u.timeOk){ sprintf(b,"%s %d",DAY[u.now.tm_wday%7],u.now.tm_mday); T(c,62,74,b,F20,lab,C_); T(c,182,74,MON[u.now.tm_mon%12],F20,lab,C_); }
  auto hand=[&](float deg,float l,float w,uint32_t col,float bk){ float a=deg*(float)M_PI/180; seg(c,cx-sinf(a)*bk,cy+cosf(a)*bk,cx+sinf(a)*l,cy-cosf(a)*l,w,col); };
  hand((u.now.tm_hour%12+u.now.tm_min/60.f)*30,34,4,th->fg,9); hand(u.now.tm_min*6+u.now.tm_sec*.1f,54,2.5f,th->fg,9); hand(u.now.tm_sec*6,58,1,th->a1,15); c.fillSmoothCircle(120,67,6,K(c,th->a1));
}
// Grote tijd met weekbalk; bij het segmentlettertype zie je de uitgeschakelde segmenten, net als op een echt lcd.
static void digi(Cv& c,const Ui& u){ backdrop(c,u); char b[32],h[4],m[4]; static const char* const W7[LANG_COUNT][7]={{"M","T","W","T","F","S","S"},{"M","D","W","D","V","Z","Z"},{"P","W","Ś","C","P","S","N"}};
  int wd=(u.now.tm_wday+6)%7; for(int i=0;i<7;i++){ int x=9+i*21; bool on=u.timeOk&&i==wd; if(on) R(c,x,6,19,20,th->a1); T(c,x+10,22,W7[gLang][i],F18,on?th->bg:th->mut,C_); } if(u.timeOk) sprintf(b,"%d %s",u.now.tm_mday,MON[u.now.tm_mon%12]); else b[0]=0; T(c,232,23,b,F20,th->fg,R_);
  int y=66+(ZH[zf][2]+1)/2; hhmm(h,m,u); sprintf(b,"%s:%s",h,m); if(zf==1){ int x=120+W(c,"88:88",Zx())/2; T(c,x,y,"88:88",Zx(),mix(th->bg,th->fg,8),R_); T(c,x,y,b,Zx(),th->fg,R_); } else T(c,120,y,b,Zx(),th->fg,C_);
  int sx=u.now.tm_sec*222/59; R(c,9,111,222,2,mix(th->bg,th->fg,16)); R(c,9,110,sx,4,th->a1);
  thou(b,u.steps); I(c,6,113,I_SHOE,IC20,th->a2); T(c,29,130,b,F18,th->fg); int l=u.now.tm_hour*60+u.now.tm_min; bool set=l>=u.sunriseMin&&l<u.sunsetMin; int v=set?u.sunsetMin:u.sunriseMin; sprintf(b,"%s %d:%02d",set?TR("Zon onder","Sunset","Zachód"):TR("Zon op","Sunrise","Wschód"),H12(u,v/60),v%60); T(c,134,130,b,F18,th->mut,C_); batTxt(b,u); T(c,232,130,b,F18,batCol(u,th->fg),R_); }
static void ringen(Cv& c,const Ui& u){ backdrop(c,u); char b[16],h[4],m[4]; const int cx=63,cy=67; float p[3]={u.goal?(float)u.steps/u.goal:0,(u.now.tm_hour*60+u.now.tm_min)/1440.f,u.bat/100.f}; uint32_t col[3]={th->a1,th->a2,batCol(u,th->m[1])};
  for(int i=0;i<3;i++){ int ro=62-i*16,ri=ro-12; float v=p[i]>1?1:p[i]; c.fillArc(cx,cy,ri,ro,0,360,K(c,mix(th->bg,col[i],20))); if(v>.004f){ c.fillArc(cx,cy,ri,ro,-90,-90+360*v,K(c,col[i])); float a=v*2*(float)M_PI,rm=(ro+ri)/2.f; c.fillSmoothCircle(cx,(int)(cy-rm+.5f),6,K(c,col[i])); c.fillSmoothCircle((int)(cx+sinf(a)*rm+.5f),(int)(cy-cosf(a)*rm+.5f),6,K(c,col[i])); } }
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,28+(ZH[zf][0]+1)/2,b,Zs(),th->fg,R_); date(b,u); T(c,233,70,b,F18,th->mut,R_);
  const char* n[3]={TR("Stappen","Steps","Kroki"),TR("Dag","Day","Doba"),TR("Accu","Battery","Bateria")}; for(int i=0;i<3;i++){ int y=92+i*19; c.fillSmoothCircle(134,y-6,4,K(c,col[i])); if(!i) thou(b,u.steps); else sprintf(b,"%d%%",(int)(p[i]*100)); if(W(c,n[i],F18)+W(c,b,F18)<87) T(c,143,y,n[i],F18,th->mut); else I(c,143,y-17,I_SHOE,IC20,th->mut); T(c,233,y,b,F18,th->fg,R_); } }
static void retro(Cv& c,const Ui& u){ uint32_t top=mix(th->bg,th->a1,8),low=mix(th->bg,th->a1,45); char b[16],h[4],m[4]; bool light=th==&THEMES[5];
  for(int y=0;y<92;y+=4) R(c,0,y,240,4,mix(top,low,y));
  float t=u.ms/1000.f; if(!light) for(int i=0;i<26;i++){ uint32_t q=rnd(i*41+7); int p=(int)(28+24*sinf(t*(1.2f+i%4*.5f)+i)); c.fillRect(q%240,(q>>10)%62,1+i%5/4,1+i%5/4,K(c,mix(top,0xFFFFFF,p))); }
  for(int y=-40;y<=40;y++){ int Y=60+y; if(Y>=92) break; if(y>2){ float q=fmodf(y+90-fmodf(t*5,9),9); if(q<(y-2)/8.f) continue; } int w=(int)sqrtf(1600-y*y); c.drawFastHLine(120-w,Y,2*w,K(c,mix(th->a2,th->a1,(y+40)*100/80))); }
  uint32_t fl=light?mix(th->bg,th->a1,14):mix(0x000000,th->bg,70),ln=th->a1; R(c,0,92,240,43,fl); R(c,0,91,240,2,ln); for(int i=0;i<9;i++){ float z=1+i-fmodf(t*1.4f,1); if(z<.5f) z=.5f; int y=(int)(92+26/z); if(y<135) c.drawFastHLine(0,y,240,K(c,mix(fl,ln,z>6?30:66-(int)(z*6)))); } for(int i=-9;i<=9;i++) c.drawLine(120+i*9,93,120+i*34,134,K(c,mix(fl,ln,60)));
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); int y=54+(ZH[zf][2]+1)/2; uint32_t sh=light?th->bg:mix(0x000000,th->bg,60); T(c,122,y+2,b,Zx(),sh,C_); T(c,119,y-1,b,Zx(),sh,C_); T(c,120,y,b,Zx(),light||th==&THEMES[THEME_RED]?th->fg:0xFFFFFF,C_);
  date(b,u); R(c,0,113,W(c,b,F20)+16,22,fl); T(c,8,130,b,F20,th->fg); batTxt(b,u); int w=W(c,b,F20); R(c,224-w,113,w+16,22,fl); T(c,232,130,b,F20,batCol(u,th->fg),R_); }
// De tijd in woorden, op vijf minuten nauwkeurig. De puntjes rechts tellen de minuten ertussen.
static void woord(Cv& c,const Ui& u){ backdrop(c,u); static const char* const NLH[12]={"twaalf","een","twee","drie","vier","vijf","zes","zeven","acht","negen","tien","elf"}; static const char* const ENH[12]={"twelve","one","two","three","four","five","six","seven","eight","nine","ten","eleven"};
  int t=u.now.tm_hour*60+u.now.tm_min,q=t%60/5,H=u.now.tm_hour,rest=t%5; const char *a="",*b=""; char l3[16];
  bool za=false;                                         // Pools: "za kwadrans piąta", dan is za het kleine woord
  if(gLang==LANG_NL){ static const char* const A[12]={"het is","vijf","tien","kwart","tien","vijf","half","vijf","tien","kwart","tien","vijf"}; static const char* const B2[12]={"","over","over","over","voor half","voor half","","over half","over half","voor","voor","voor"}; a=A[q]; b=B2[q]; strcpy(l3,NLH[(H+(q>=4?1:0))%12]); }
  else if(gLang==LANG_PL){ static const char* const PLH[2][12]={{"dwunasta","pierwsza","druga","trzecia","czwarta","piąta","szósta","siódma","ósma","dziewiąta","dziesiąta","jedenasta"},{"dwunastej","pierwszej","drugiej","trzeciej","czwartej","piątej","szóstej","siódmej","ósmej","dziewiątej","dziesiątej","jedenastej"}};   // eerste en tweede naamval
    static const char* const A[12]={"jest","pięć","dziesięć","kwadrans","dwadzieścia","za pięć","wpół do","pięć po","za","za","za","za"}; static const char* const B2[12]={"","po","po","po","po","wpół do","","wpół do","dwadzieścia","kwadrans","dziesięć","pięć"}; a=A[q]; b=B2[q]; za=q>=8; strcpy(l3,PLH[q&&!za][(H+(q>=5?1:0))%12]); }
  else { static const char* const A[12]={"it is","five","ten","quarter","twenty","twenty-five","half","twenty-five","twenty","quarter","ten","five"}; a=A[q]; b=q==0?"":q<=6?"past":"to"; strcpy(l3,ENH[(H+(q>6?1:0))%12]); }
  if(!u.timeOk){ a=TR("geen","no","brak"); b=TR("tijd","time","godziny"); l3[0]=0; }
  if(b[0]){ T(c,12,35,a,M36,za?th->mut:th->fg); T(c,12,69,b,M36,za?th->fg:th->mut); T(c,12,103,l3,M36,th->a1); } else { T(c,12,54,a,M36,th->mut); T(c,12,92,l3,M36,th->a1); }
  if(u.timeOk) for(int i=0;i<4;i++) c.fillSmoothCircle(226,24+i*20,5,K(c,i<rest?th->a2:mix(th->bg,th->fg,16)));
  char d[16]; date(d,u); T(c,12,130,d,F18,th->mut); batTxt(d,u); T(c,232,130,d,F18,batCol(u,th->mut),R_); }
// Hoekstuk voor de LCARS-platen: een kolom links met een balk bovenaan, of onderaan als onder waar is. ro en ri zijn de ronding buiten en binnen.
static void elbow(Cv& c,int x,int y,int w,int h,int col,int balk,int ro,int ri,bool onder,uint32_t v){ int by=onder?y+h-balk:y,iy=onder?by-ri:y+balk,oy=onder?y+h-ro:y;
  R(c,x,y,col,h,v); R(c,x,by,w,balk,v); R(c,x+col,iy,ri,ri,v); R(c,x,oy,ro,ro,th->bg);
  c.setClipRect(x,oy,ro,ro); c.fillSmoothRoundRect(x,onder?y+h-2*ro:y,2*ro,2*ro,ro,K(c,v)); c.setClipRect(x+col,iy,ri,ri); c.fillSmoothRoundRect(x+col,onder?by-2*ri:iy,2*ri,2*ri,ri,K(c,th->bg)); c.clearClipRect(); }
static void pil(Cv& c,int x,int y,int w,int h,int r,bool rechts,uint32_t v){ c.fillSmoothRoundRect(x,y,w,h,r,K(c,v)); R(c,rechts?x:x+w-r,y,r,h,v); }   // blok met een ronde kant
// Twee panelen: boven de tijd, onder drie waarden met hun titel op de balk. Altijd dezelfde lettermaat, want de grootste past alleen bij smalle tijden.
static void console_(Cv& c,const Ui& u){ c.fillScreen(K(c,th->bg)); char b[16],h[4],m[4]; const uint32_t ink=th->ia; const uint32_t* k=th->m;
  R(c,0,0,40,24,k[0]); elbow(c,0,27,113,55,40,9,20,10,true,k[1]); R(c,116,73,60,9,k[3]); R(c,179,73,14,9,th->a1); pil(c,196,73,44,9,4,true,k[1]);
  elbow(c,0,85,50,24,40,16,20,8,false,th->a1); R(c,0,112,40,23,batCol(u,k[3])); R(c,53,85,60,17,k[3]); R(c,116,85,60,17,k[0]); pil(c,179,85,61,17,8,true,k[2]);
  if(u.timeOk){ T(c,35,18,DAY[u.now.tm_wday%7],F18,ink,R_); sprintf(b,"%d",u.now.tm_mday); T(c,35,65,b,D23,ink,R_); } sprintf(b,"%02d",u.now.tm_sec); T(c,35,103,b,F18,ink,R_); batTxt(b,u); T(c,u.bat>99?37:35,130,b,F18,ink,R_);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,141,36+(ZH[zf][1]+1)/2,b,Zm(),th->fg,C_);
  int l=u.now.tm_hour*60+u.now.tm_min; bool set=l>=u.sunriseMin&&l<u.sunsetMin; int v=((set?u.sunsetMin:u.sunriseMin)+1440)%1440;
  T(c,57,98,TR("Stappen","Steps","Kroki"),F16,ink); T(c,118,98,set?TR("Zon onder","Sunset","Zachód"):TR("Zon op","Sunrise","Wschód"),F16,ink); T(c,183,98,TR("Wekker","Alarm","Budzik"),F16,ink);
  thou(b,u.steps); T(c,56,127,b,W(c,b,F25)>58?F20:F25,th->a2); sprintf(b,"%d:%02d",H12(u,v/60),v%60); T(c,119,127,b,F25,th->fg); if(u.alarmOn) sprintf(b,"%d:%02d",H12(u,u.alarmH),u.alarmM); else strcpy(b,TR("uit","off","wył.")); T(c,182,127,b,F25,u.alarmOn?th->fg:th->mut); }
// Uren boven minuten, met vier meters ernaast.
static void systeem(Cv& c,const Ui& u){ c.fillScreen(K(c,th->bg)); char b[16],h[4],m[4]; const uint32_t ink=th->ia; const uint32_t* k=th->m; int zi=zf==2?2:1; Fnt& f=zf==2?Zx():Zm();   // alleen bij Pixel past de maat erboven
  hhmm(h,m,u); T(c,44,33+(ZH[zf][zi]+1)/2,h,f,th->fg,C_); T(c,44,101+(ZH[zf][zi]+1)/2,m,f,th->a2,C_); R(c,91,0,6,40,k[1]); R(c,91,43,6,60,k[3]); R(c,91,106,6,29,th->a1);
  const char* n[4]={TR("Stappen","Steps","Kroki"),TR("Accu","Battery","Bateria"),TR("Dag","Day","Doba"),TR("Sec","Sec","Sek.")}; const uint32_t col[4]={k[3],batCol(u,k[0]),k[1],th->a1}; const float p[4]={u.goal?(float)u.steps/u.goal:0,u.bat/100.f,(u.now.tm_hour*60+u.now.tm_min)/1440.f,u.now.tm_sec/59.f};
  for(int i=0;i<4;i++){ int y=i*28,on=(int)(p[i]*8+.5f); pil(c,101,y,50,24,12,false,col[i]); T(c,149,y+18,n[i],F16,ink,R_); for(int j=0;j<8;j++) R(c,154+j*5,y,4,24,j<on?col[i]:mix(th->bg,col[i],22));
    if(!i) thou(b,u.steps); else if(i==3) sprintf(b,"%02d",u.now.tm_sec); else sprintf(b,"%d%%",i==1?u.bat:(int)(p[i]*100)); T(c,238,y+19,b,W(c,b,F20)>43?F16:F20,th->fg,R_); }
  c.fillSmoothRoundRect(101,113,139,22,11,K(c,mix(th->bg,k[1],30))); date(b,u); T(c,170,130,b,F18,th->fg,C_); }
static void nixie(Cv& c,const Ui& u){
  c.fillScreen(K(c,0x120C09)); int nh=H12(u,u.now.tm_hour); int d[4]={nh/10,nh%10,u.now.tm_min/10,u.now.tm_min%10}; const int x[4]={5,59,130,184}; char b[16];
  static uint8_t* px=nullptr; if(!px) px=unpack(nixie_z,sizeof nixie_z,nixie_n);
  c.setSwapBytes(true); for(int i=0;px&&i<4;i++) c.pushImage(x[i],4,NIXIE_W,NIXIE_H,(const uint16_t*)px+NIXIE_W*NIXIE_H*(u.timeOk?d[i]:0)); c.setSwapBytes(false);
  for(int y=42;y<=70;y+=28){ c.fillSmoothCircle(120,y,7,K(c,0x4A2310)); c.fillSmoothCircle(120,y,3,K(c,0xFFB066)); }
  date(b,u); T(c,8,128,b,F20,0xFFB066); batTxt(b,u); T(c,232,128,b,F20,0xFFB066,R_);
}
static void horizon(Cv& c,const Ui& u){
  int t=u.now.tm_hour*60+u.now.tm_min,ds=t-u.sunsetMin,dr=t-u.sunriseMin; char b[24],h[4],m[4];
  int mode=(abs(ds)<50||abs(dr)<50)?1:(t>u.sunriseMin&&t<u.sunsetMin)?0:2;       // dag, schemer, nacht
  static const uint32_t sky[3][5]={{0x2F7FC1,0x4F9BD6,0x77B6E3,0xA3CFEC,0xCFE6F3},{0x27305F,0x4B3C78,0x8B4A7C,0xCF5F5B,0xF2A25A},{0x0C1230,0x121A3E,0x19234C,0x202C58,0x293764}};
  static const int yy[6]={0,44,66,83,96,112}; for(int i=0;i<5;i++) R(c,0,yy[i],240,yy[i+1]-yy[i],sky[mode][i]);
  if(mode) for(int i=0;i<5;i++){ static const uint8_t sx[5]={150,172,228,188,140},sy[5]={12,26,14,8,34}; c.fillRect(sx[i],sy[i],2,2,K(c,mix(sky[mode][0],0xF4F1EA,(int)(72+28*sinf(u.ms/500.f+i*2))))); }
  float p=(float)(t-u.sunriseMin)/(float)(u.sunsetMin-u.sunriseMin); 
  if(mode==0) c.fillSmoothCircle(180,(int)(104-72*sinf((float)M_PI*p)),13,K(c,0xFFE9A8)); else if(mode==1) c.fillSmoothCircle(158,106,18,K(c,0xFFE0A0)); else { c.fillSmoothCircle(204,22,12,K(c,0xF4F1EA)); c.fillSmoothCircle(210,18,11,K(c,sky[2][0])); }
  for(int i=0;i<2;i++){ int x=(int)fmodf((i?150:20)+u.ms/1000.f*(i?5:3),300)-40,y=i?30:92; uint32_t k=K(c,mix(sky[mode][i?0:3],0xFFFFFF,mode==0?70:mode==1?22:10)); c.fillSmoothRoundRect(x,y,40,7,3,k); c.fillSmoothRoundRect(x+9,y-5,20,9,4,k); }
  uint32_t land=mode==0?0x3F6B3A:mode==1?0x2A2340:0x0A0E22,mill=mode==0?0x3A2C28:0x1B1730;
  for(int x=0;x<240;x++){ static const int px[5]={0,50,110,180,240},py[5]={105,102,106,101,104}; int i=0; while(x>=px[i+1]) i++; int y=py[i]+(py[i+1]-py[i])*(x-px[i])/(px[i+1]-px[i]); c.drawFastVLine(x,y,113-y,K(c,land)); }
  c.fillTriangle(196,107,199,72,211,72,K(c,mill)); c.fillTriangle(196,107,211,72,214,107,K(c,mill)); c.fillSmoothCircle(205,71,6,K(c,mill));
  float wa=(float)M_PI/4+fmodf(u.ms/1000.f*.55f,2*(float)M_PI); for(int i=0;i<2;i++){ float a=wa+i*(float)M_PI/2,dx=cosf(a)*30,dy=sinf(a)*30; seg(c,205-dx,68-dy,205+dx,68+dy,1.4f,mill); } R(c,0,112,240,23,0x1B1730);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,35+(ZH[zf][1]+1)/2,b,Zm(),0xFFFFFF); date(b,u); T(c,10,82,b,F20,mode==0?0x10304A:0xFFE0A0);
  bool nextSet=t<u.sunsetMin&&t>=u.sunriseMin; int v=(nextSet||(mode==1&&abs(ds)<50))?u.sunsetMin:u.sunriseMin; v=(v+1440)%1440; sprintf(b,"%s %d:%02d",nextSet||v==(u.sunsetMin+1440)%1440?TR("Zon onder","Sunset","Zachód"):TR("Zon op","Sunrise","Wschód"),H12(u,v/60),v%60); T(c,9,130,b,F18,0xFFE0A0); batTxt(b,u); T(c,231,130,b,F20,batCol(u,0xFFFFFF),R_);
}
static void menu(Cv& c,const Ui& u){ int i=u.menu; const uint32_t bg=th->m[MENU_COL[i]],ink=on(bg); c.fillScreen(K(c,bg)); I(c,9,32,(Ico)MENU_ICO[i],IC70,ink); if(u.castLink) I(c,8,3,I_CAST,IC28,ink);   // verbonden met de Chromecast
  T(c,92,30,MENU_NAMES[menuStep(u.hide,i,-1)],F20,ink); const int mw=W(c,MENU_NAMES[i],M36); if(mw>155) T(c,92,77,MENU_NAMES[i],F25,ink); else T(c,mw>126?83:92,79,MENU_NAMES[i],M36,ink); T(c,92,121,MENU_NAMES[menuStep(u.hide,i,1)],F20,ink);
  seg(c,222,28,228,22,1.2f,ink); seg(c,228,22,234,28,1.2f,ink); seg(c,222,111,228,117,1.2f,ink); seg(c,228,117,234,111,1.2f,ink); }

static const char* const AUTH_T[LANG_COUNT][8]={{"open","WEP","WPA","WPA2","WPA2/3","WPA3","enterprise","unknown"},{"open","WEP","WPA","WPA2","WPA2/3","WPA3","bedrijf","onbekend"},{"otwarta","WEP","WPA","WPA2","WPA2/3","WPA3","firmowa","nieznana"}};
#define AUTH AUTH_T[gLang]
static uint32_t authCol(uint8_t a){ return a<=2?CRED:a==4||a==5?OK:MUT; }
static void wait(Cv& c,const char* a,const char* b){ T(c,138,64,a,F25,FG,C_); T(c,138,90,b,F18,MUT,C_); }
template<class Fn> static void rows(Cv& c,int count,int sel,uint32_t hi,Fn fn){ int off=sel>2?sel-2:0; for(int r=0;r<3&&r+off<count;r++){ int y=r*45; if(r+off==sel) R(c,36,y,204,45,hi); else if(r) R(c,45,y,187,1,LINE); fn(r+off,y); } }
static void wifi(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("een paar seconden","a few seconds","kilka sekund")); return; } if(!u.netCount){ wait(c,TR("Geen netwerken","No networks","Brak sieci"),TR("alleen 2,4 GHz","2.4 GHz only","tylko 2,4 GHz")); return; }
  rows(c,u.netCount,u.sel,mix(BG,CBLU,22),[&](int i,int y){ const Net& n=u.nets[i]; char b[32]; TF(c,45,y+20,n.ssid[0]?n.ssid:TR("(verborgen)","(hidden)","(ukryta)"),F20,FG,156); sprintf(b,TR("kanaal %d · %s","channel %d · %s","kanał %d · %s"),n.ch,AUTH[n.auth]); T(c,45,y+38,b,F18,authCol(n.auth)); sig(c,207,y+26,n.rssi); sprintf(b,"−%d",-n.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static void wdetail(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); const Net& n=u.nets[u.sel]; char b[24]; int pmf=n.auth==5?2:u.pmf;
  uint32_t col=n.auth<=2?CRED:pmf==2||n.auth==4||n.auth==5?OK:th->one?mix(BG,FG,th==&THEMES[THEME_RED]?100:75):YEL; const char *a,*d;
  if(n.auth==0){a=TR("Niet veilig","Not secure","Niezabezpieczona");d=TR("Geen wachtwoord nodig","No password needed","Nie wymaga hasła");} else if(n.auth<=2){a=TR("Niet veilig","Not secure","Słabo zabezpieczona");d=TR("Verouderde beveiliging","Outdated security","Przestarzałe zabezpieczenia");} else if(pmf==2){a=TR("Goed beveiligd","Well secured","Dobrze zabezpieczona");d=TR("Nep-deauth geblokkeerd","Fake deauth blocked","Fałszywy deauth blokowany");} else if(n.auth==4||pmf==1){a=TR("Goed beveiligd","Well secured","Dobrze zabezpieczona");d=TR("Deauth-bescherming deels","Partial deauth protection","Deauth: ochrona częściowa");} else if(pmf==0){a=TR("Redelijk beveiligd","Fairly secure","Średnio zabezpieczona");d=TR("Gevoelig voor deauth","Vulnerable to deauth","Podatna na ataki deauth");} else {a=TR("Redelijk beveiligd","Fairly secure","Średnio zabezpieczona");d=TR("PMF niet gemeten","PMF not measured","PMF nie zmierzono");}
  TF(c,45,25,n.ssid[0]?n.ssid:TR("(verborgen)","(hidden)","(ukryta)"),F25,FG,190); R(c,36,34,204,43,col); T(c,45,54,a,F20,on(col)); T(c,45,71,d,F18,on(col));
  T(c,45,94,TR("Slot","Lock","Sieć"),F18,MUT); T(c,82,94,AUTH[n.auth],F18); T(c,45,112,"PMF",F18,MUT); T(c,82,112,u.busy?TR("meten…","checking…","pomiar…"):pmf==2?TR("verplicht","required","wymagane"):pmf==1?TR("optioneel","optional","opcjonalne"):pmf==0?TR("uit","off","wył."):TR("onbekend","unknown","nieznane"),F18);
  T(c,160,94,TR("Kanaal","Channel","Kanał"),F18,MUT); sprintf(b,"%d",n.ch); T(c,232,94,b,F18,FG,R_); T(c,160,112,"dBm",F18,MUT); sprintf(b,"−%d",-n.rssi); T(c,232,112,b,F18,FG,R_);
  sprintf(b,"%02X:%02X:%02X:%02X:%02X:%02X",n.bssid[0],n.bssid[1],n.bssid[2],n.bssid[3],n.bssid[4],n.bssid[5]); T(c,45,130,"MAC",F18,MUT); T(c,82,130,b,F18); }
static void guard(Cv& c,const Ui& u){ uint32_t col=u.guardAlert?CRED:th->m[0]; rail(c,u,I_SHIELD,col); char b[40];
  T(c,45,24,u.guardAlert?TR("Mogelijke aanval","Possible attack","Możliwy atak"):TR("Alles rustig","All quiet","Jest spokojnie"),F25,u.guardAlert?CRED:OK); sprintf(b,"%u",u.guardRate); int w=T(c,44,79,b,D56); T(c,50+w,58,"deauth",F18); T(c,50+w,77,TR("per sec","per sec","na sek."),F18);
  uint16_t mx=20; for(int i=0;i<13;i++) if(u.guardHist[i]>mx) mx=u.guardHist[i]; for(int i=0;i<13;i++){ int h=u.guardHist[i]*48/mx; if(h<2)h=2; R(c,155+i*6,79-h,4,h,u.guardHist[i]>=5?CRED:mix(BG,FG,th->one?25:42)); }
  R(c,45,88,187,1,LINE); if(u.guardAlert||u.guardTotal){ T(c,45,108,TR("Doel","Target","Cel"),F18,MUT); TF(c,232,108,u.guardTarget[0]?u.guardTarget:TR("onbekend","unknown","nieznany"),F18,FG,140,R_); } else { T(c,45,108,TR("Luistert op","Listening on","Nasłuch"),F18,MUT); sprintf(b,TR("kanaal %u","channel %u","kanał %u"),u.guardCh); T(c,232,108,b,F18,FG,R_); }
  T(c,45,128,TR("Actief","Active","Działa"),F18,MUT); sprintf(b,TR("%u:%02u · %u totaal","%u:%02u · %u total","%u:%02u · łącznie %u"),(unsigned)(u.guardSecs/60),(unsigned)(u.guardSecs%60),(unsigned)u.guardTotal); T(c,232,128,b,F18,FG,R_); }
static void chan(Cv& c,const Ui& u){ rail(c,u,I_BARS,th->m[0]); if(u.busy){ wait(c,TR("Meten…","Measuring…","Pomiar…"),TR("alle 13 kanalen","all 13 channels","wszystkie 13 kanałów")); return; } char b[24]; int best=u.chanBest; const uint32_t mine=th->one?pal.d[1]:YEL,rest=mix(BG,th->one?FG:CBLU,th->one?42:65);   // de rest gedempt, zodat jouw kanaal en het rustigste opvallen
  sprintf(b,TR("Rustigst: %d","Quietest: %d","Najlepszy: %d"),best+1); T(c,45,24,b,F20,OK); if(u.myChan>0){ sprintf(b,TR("jij: %d","you: %d","Twój: %d"),u.myChan); T(c,232,24,b,F20,mine,R_); } else { sprintf(b,TR("%u%% bezet","%u%% busy","ruch: %u%%"),u.chanLoad[u.chanNow]); T(c,232,24,b,F18,MUT,R_); }
  int mx=8; for(int i=0;i<13;i++) if(u.chanLoad[i]>mx) mx=u.chanLoad[i];
  for(int i=0;i<13;i++){ int x=45+(int)(i*14.5f),h=u.chanLoad[i]*62/mx; if(h<2)h=2; bool k=i==best||i+1==u.myChan; R(c,x,112-h,12,h,i==best?OK:i+1==u.myChan?mine:rest); if(u.chanAps[i]){ sprintf(b,"%u",u.chanAps[i]); T(c,x+6,109-h,b,F16,MUT,C_); } sprintf(b,"%d",i+1); T(c,x+6,129,b,F16,k?FG:MUT,C_); if(i==u.chanNow) R(c,x,132,12,2,FG); } R(c,45,113,187,1,DIM); }
static void ble(Cv& c,const Ui& u){ rail(c,u,I_BT,th->m[1]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("ongeveer 5 seconden","about 5 seconds","około 5 sekund")); return; } if(!u.devCount){ wait(c,TR("Niets gevonden","Nothing found","Nic nie znaleziono"),TR("alleen Bluetooth LE","Bluetooth LE only","tylko Bluetooth LE")); return; }
  rows(c,u.devCount,u.sel,mix(BG,LIL,22),[&](int i,int y){ const Dev& d=u.devs[i]; char b[8]; TF(c,45,y+20,d.name,F20,FG,156); TF(c,45,y+38,d.kind,F18,d.warn?YEL:MUT,156); sig(c,207,y+26,d.rssi); sprintf(b,"−%d",-d.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static void track(Cv& c,const Ui& u){ char b[40]; if(!u.trackFound){ rail(c,u,I_TAG,th->m[1]); if(u.busy){ wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("naar tags in de buurt","for tags nearby","trackerów w pobliżu")); return; } T(c,45,48,TR("Geen tag","No tag","Żaden tracker"),F25,OK); T(c,45,74,TR("die met je meereist","following you","Cię nie śledzi"),F25,OK); T(c,45,106,!u.trackOn?TR("Controle staat uit","Background check is off","Kontrola w tle wyłączona"):TR("Controle elk kwartier","Checks every 15 minutes","Kontrola co 15 minut"),F18,MUT); T(c,45,127,TR("KEY1: nu zoeken","KEY1: scan now","KEY1: szukaj teraz"),F18,YEL); return; }
  char h[4],m[4]; const uint32_t ink=on(CRED); c.fillScreen(K(c,CRED)); c.fillSmoothCircle(56,54,43,K(c,ink)); c.fillSmoothCircle(56,54,41,K(c,CRED)); c.fillSmoothCircle(56,54,30,K(c,ink)); c.fillSmoothCircle(56,54,27,K(c,CRED)); c.fillSmoothCircle(56,54,15,K(c,ink));
  T(c,110,36,TR("Een tag reist","A tag is","Śledzi Cię"),F25,ink); T(c,110,61,TR("met je mee","following you","tracker"),F25,ink); if(u.trackRssi) sprintf(b,"%u min · −%d dBm",u.trackMin,-u.trackRssi); else sprintf(b,TR("al %u min gezien","seen for %u min","widziany od %u min"),u.trackMin); T(c,110,82,b,F18,ink); T(c,110,99,u.trackKind,F18,ink);
  R(c,0,104,240,31,BG); hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,126,b,F20); T(c,231,126,u.busy?TR("zoeken…","searching…","szukam…"):TR("KEY1: zoek hem","KEY1: find it","KEY1: znajdź go"),F20,CRED,R_); }
static const char* const FN_T[LANG_COUNT][6]={{"Power","Volume +","Volume −","Mute","Source","Learn"},{"Aan/uit","Volume +","Volume −","Dempen","Bron","Leren"},{"Zasilanie","Głośniej","Ciszej","Wycisz","Źródło","Nauka"}};
#define FN FN_T[gLang]
static void remote(Cv& c,const Ui& u){ rail(c,u,I_REMOTE,th->m[2]); char b[32]; sprintf(b,TR("Tv %s","TV: %s","TV: %s"),u.tvName?u.tvName:""); T(c,45,22,b,F20); if(u.irFlash) T(c,232,22,TR("verstuurd","sent","wysłano"),F18,OK,R_);
  for(int i=0;i<6;i++){ int x=44+i%3*64,y=31+i/3*51; bool s=i==u.fn; uint32_t f=s?on(PNK):FG; c.fillSmoothRoundRect(x,y,61,48,6,K(c,s?PNK:BTN)); I(c,x+18,y+4,(Ico)(I_POWER+i),IC25,f); T(c,x+30,y+43,FN[i],F16,f,C_); if(i<5&&(u.learned>>i&1)) c.fillSmoothCircle(x+53,y+8,3,K(c,s?on(PNK):OK)); } }
#if SW_GTV
static const char* const GFN_T[LANG_COUNT][12]={{"Power","Volume +","Volume −","Mute","Home","Back","OK","Play/pause","Left","Up","Down","Right"},{"Aan/uit","Volume +","Volume −","Dempen","Home","Terug","OK","Start/pauze","Links","Omhoog","Omlaag","Rechts"},{"Zasilanie","Głośniej","Ciszej","Wycisz","Ekran główny","Wstecz","OK","Start/pauza","W lewo","W górę","W dół","W prawo"}};
#define GFN GFN_T[gLang]
static void gtv(Cv& c,const Ui& u){ rail(c,u,I_GTV,th->m[2]);
  if(u.gtvState==0){ T(c,45,24,TR("Google TV koppelen","Pair Google TV","Sparuj Google TV"),F20,PNK); T(c,45,48,TR("Op je tv: Instellingen","On your TV: Settings","Na TV: Ustawienia,"),F18); T(c,45,67,TR("Afstandsbedieningen en","Remotes & accessories","Piloty i akcesoria,"),F18); T(c,45,86,TR("accessoires, Koppelen.","Pair accessory.","Sparuj akcesorium."),F18); T(c,45,109,TR("Kies daar:","Then pick:","Potem wybierz:"),F18,MUT); T(c,45,130,SW_NAME,F18,YEL); return; }
  if(u.gtvState==1){ T(c,45,48,TR("Verbinden…","Connecting…","Łączenie…"),F25); T(c,45,74,TR("met je Google TV","to your Google TV","z Twoim Google TV"),F18,MUT); if(!u.keys||u.gtvSlow){ T(c,45,107,TR("Lukt het niet?","Not working?","Nie działa?"),F18,MUT); T(c,45,126,u.keys?TR("KEY2: opnieuw koppelen","KEY2: pair again","KEY2: sparuj ponownie"):TR("Lang KEY1: opnieuw koppelen","Hold KEY1: pair again","Przytrzymaj KEY1: sparuj"),F16,YEL); } return; }
  static const uint8_t ic[12]={I_POWER,I_VP,I_VM,I_MUTE,I_HOME,I_BACK,I_OK,I_PLAY,I_LEFT,I_UP,I_DOWN,I_RIGHT}; T(c,45,21,"Google TV",F18,MUT); T(c,232,22,GFN[u.gfn%12],F20,u.gtvFlash?OK:PNK,R_);
  for(int i=0;i<12;i++){ int x=44+i%4*48,y=30+i/4*35; bool s=i==u.gfn; c.fillSmoothRoundRect(x,y,45,32,5,K(c,s?PNK:BTN)); I(c,x+10,y+4,(Ico)ic[i],IC25,s?on(PNK):FG); } }
#endif
#if SW_CAST
static void mmss(char* b,uint32_t s){ if(s>=3600) sprintf(b,"%u:%02u:%02u",(unsigned)(s/3600),(unsigned)(s/60%60),(unsigned)(s%60)); else sprintf(b,"%u:%02u",(unsigned)(s/60),(unsigned)(s%60)); }
static void cast(Cv& c,const Ui& u){ rail(c,u,I_CAST,th->m[2]); char b[48];
  switch(u.castState){
    case CS_WIFI: wait(c,TR("Verbinden…","Connecting…","Łączenie…"),TR("met je wifi","to your Wi-Fi","z Twoim Wi-Fi")); return;
    case CS_SEARCH: wait(c,TR("Zoeken…","Searching…","Szukam…"),TR("naar Chromecasts","for Chromecasts","Chromecastów")); return;
    case CS_CONNECT: T(c,45,64,TR("Verbinden…","Connecting…","Łączenie…"),F25); TF(c,45,90,u.castDev,F18,MUT,187); return;
    case CS_NOWIFI: case CS_NONE: case CS_LOST: T(c,45,48,u.castState==CS_NOWIFI?TR("Geen wifi","No Wi-Fi","Brak Wi-Fi"):u.castState==CS_NONE?TR("Niets gevonden","Nothing found","Nic nie znaleziono"):TR("Geen verbinding","No connection","Brak połączenia"),F25);
      if(u.castState==CS_LOST) TF(c,45,74,u.castDev,F18,MUT,187); else T(c,45,74,u.castState==CS_NONE?TR("Zelfde wifi als de tv?","Same Wi-Fi as the TV?","To samo Wi-Fi co TV?"):TR("Instellingen, Wifi koppelen","See Settings, Pair Wi-Fi","Ustawienia, Połącz z Wi-Fi"),F18,MUT); T(c,45,110,TR("KEY1: opnieuw","KEY1: try again","KEY1: spróbuj ponownie"),F18,YEL); return;
    case CS_LIST: { int n=u.castCount,a=u.castSel>1&&n>3?(u.castSel>n-2?n-3:u.castSel-1):0; T(c,45,22,TR("Kies een apparaat","Choose a device","Wybierz urządzenie"),F20,PNK);
      for(int i=a;i<n&&i<a+3;i++){ int y=32+(i-a)*34; bool s=i==u.castSel; c.fillSmoothRoundRect(44,y,188,31,5,K(c,s?PNK:BTN)); TF(c,53,y+22,u.castList[i],F20,s?on(PNK):FG,170); } return; }
    default: break; }
  static const char* const FT[LANG_COUNT][CAST_FN]={{"Play","Back 10 s","Forward 30 s","Stop casting","Device"},{"Start","10 s terug","30 s verder","Stop casten","Apparaat"},{"Odtwórz","10 s wstecz","30 s naprzód","Zakończ casting","Urządzenie"}}; int f=u.castFn%CAST_FN; auto can=[&](int i){ return u.castCan>>i&1; };
  const char* fn=f==CAST_PLAY&&u.castPlaying?TR("Pauze","Pause","Pauza"):FT[gLang][f]; T(c,232,21,fn,F20,!can(f)?MUT:u.castFlash?OK:PNK,R_); TF(c,45,21,u.castDev,F18,MUT,180-W(c,fn,F20));
  const char* app=u.castApp[0]?u.castApp:TR("Er speelt niets","Nothing playing","Nic nie jest odtwarzane"); TF(c,45,47,u.castMedia&&u.castTitle[0]?u.castTitle:app,F20,FG,187);
  if(u.castMedia){ char p[12],d[12]; mmss(p,u.castPos); mmss(d,u.castDur); if(u.castDur) sprintf(b,"%s / %s",p,d); else strcpy(b,p); T(c,232,67,b,F18,MUT,R_); if(u.castTitle[0]) TF(c,45,67,app,F18,MUT,180-W(c,b,F18)); if(u.castDur) bar(c,45,74,187,3,(float)u.castPos/u.castDur,PNK); }
  for(int i=0;i<CAST_FN;i++){ int x=44+i*38; bool s=i==f; uint32_t k=can(i)?s?on(PNK):FG:s?mix(PNK,on(PNK),45):DIM; c.fillSmoothRoundRect(x,86,36,42,5,K(c,s?PNK:BTN)); const int m=x+18,y=107;
    switch(i){ case CAST_PLAY: if(u.castPlaying){ R(c,m-8,y-9,6,19,k); R(c,m+2,y-9,6,19,k); } else c.fillTriangle(m-6,y-10,m-6,y+10,m+10,y,K(c,k)); break;
      case CAST_BACK: T(c,m,y+7,"−10",F20,k,C_); break; case CAST_FWD: T(c,m,y+7,"+30",F20,k,C_); break; case CAST_STOP: c.fillSmoothRoundRect(m-9,y-9,18,18,2,K(c,k)); break; default: I(c,m-14,y-14,I_CAST,IC28,k); } } }
#endif
static void learn(Cv& c,const Ui& u){ rail(c,u,I_LEER,th->m[2]); char b[40]; sprintf(b,TR("Leren: %s","Learn: %s","Nauka: %s"),FN[u.learnFn%5]); T(c,45,24,b,F20,PNK);
  if(u.rawLen){ uint32_t tot=0; for(int i=0;i<u.rawLen;i++) tot+=u.raw[i]; float x=45; if(!tot)tot=1; for(int i=0;i<u.rawLen;i++){ float x2=x+187.f*u.raw[i]/tot; if(!(i&1)) R(c,(int)x,44,x2-x<1?1:(int)(x2-x),30,FG); x=x2; } R(c,45,74,187,1,DIM); } else R(c,45,60,187,1,DIM);
  const char *a=TR("Druk op de knop","Press the button","Naciśnij przycisk"),*d=TR("Vanaf 30 cm, kort drukken","From 30 cm, short press","Z 30 cm, krótko"); uint32_t col=FG; if(u.learnState==1){a=TR("Code ontvangen","Code received","Kod odebrany");d=TR("Druk nog 1 keer","Press once more","Naciśnij jeszcze raz");col=OK;} else if(u.learnState==2){a=TR("Opgeslagen","Saved","Zapisano");d=u.keys?TR("KEY2: volgende knop","KEY2: next button","KEY2: następny przycisk"):TR("KEY1: volgende knop","KEY1: next button","KEY1: następny przycisk");col=OK;} else if(u.learnState==3){a=TR("Klopt niet, opnieuw","No match, try again","Nie pasuje, jeszcze raz");d=TR("Druk op dezelfde knop","Press the same button","Naciśnij ten sam przycisk");col=CRED;}
  T(c,45,101,a,F20,col); T(c,45,124,d,F18,MUT); }
static void sound(Cv& c,const Ui& u){ rail(c,u,I_EAR,th->m[2]); char b[16]; sprintf(b,"%u",u.db); int w=T(c,44,51,b,D56); T(c,48+w,51,"dB",F25,MUT); sprintf(b,TR("piek %u","peak %u","maks. %u"),u.dbPeak); T(c,232,26,b,F20,th->one?FG:YEL,R_); T(c,232,49,TR("schatting","estimate","szacunkowo"),F18,MUT,R_);
  for(int i=0;i<20;i++){ int h=(u.dbHist[i]-30)*52/65; if(h<2)h=2; if(h>52)h=52; R(c,45+(int)(i*9.45f),114-h,7,h,u.dbHist[i]>75?(th->one?FG:YEL):th->one?mix(BG,FG,65):PNK); } T(c,45,131,TR("20 sec geleden","20 sec ago","20 s temu"),F16,MUT); T(c,232,131,TR("nu","now","teraz"),F16,MUT,R_); }
static void memo(Cv& c,const Ui& u){ bool rec=u.memoState==1; uint32_t col=rec?CRED:PNK,fill=rec?CRED:th->m[2]; rail(c,u,I_MIC,fill); char b[24]; const char* const t[4]={TR("Spraakmemo","Voice memo","Memo głosowe"),TR("Opname","Recording","Nagrywanie"),TR("Afspelen","Playing","Odtwarzanie"),TR("Opslaan…","Saving…","Zapisywanie…")}; int x=45; if(rec){ c.fillSmoothCircle(52,17,6,K(c,CRED)); x=64; } T(c,x,24,t[u.memoState&3],F20,col);
  if(rec){ uint32_t l=u.memoMax-u.memoSecs; sprintf(b,TR("nog %u:%02u","%u:%02u left","zostało %u:%02u"),(unsigned)(l/60),(unsigned)(l%60)); T(c,232,24,b,F18,MUT,R_); }
  if(u.memoState==1||u.memoState==2) for(int i=0;i<24;i++){ int h=2+u.memoHist[i]*38/255; R(c,45+(int)(i*7.85f),56-h/2,5,h,FG); } else { T(c,45,52,u.memoHas?(u.keys?TR("KEY2: afspelen","KEY2: play","KEY2: odtwórz"):TR("Lang KEY1: afspelen","Hold KEY1: play","Przytrzymaj KEY1: odtwórz")):TR("Nog geen opname","No recording yet","Brak nagrania"),F18,MUT); T(c,45,72,TR("Nieuwe opname wist de oude","A new memo replaces the old","Nowe nagranie zastąpi stare"),F16,MUT); }
  sprintf(b,"%u:%02u",(unsigned)(u.memoSecs/60),(unsigned)(u.memoSecs%60)); T(c,44,123,b,D56); if(u.memoState!=3){ R(c,160,82,80,42,fill); T(c,200,111,u.memoState?"Stop":TR("Opnemen","Record","Nagraj"),u.memoState?F25:F20,on(fill),C_); } }
static void steps(Cv& c,const Ui& u){ rail(c,u,I_SHOE,th->m[3]); char b[16]; thou(b,u.steps); T(c,44,46,b,D56); T(c,232,28,TR("doel","goal","cel"),F18,MUT,R_); thou(b,u.goal); T(c,232,46,b,F20,FG,R_); bar(c,45,55,187,9,u.goal?(float)u.steps/u.goal:0,YEL);
  int last=u.now.tm_hour,first=last>10?last-10:0; uint16_t mx=200; for(int i=0;i<11;i++) if(u.hist[first+i>23?23:first+i]>mx) mx=u.hist[first+i]; for(int i=0;i<11;i++){ int v=u.hist[first+i],h=v*42/mx; if(h<2)h=2; R(c,45+(int)(i*17.2f),114-h,14,h,v>mx*2/3?YEL:mix(BG,YEL,50)); }
  sprintf(b,TR("%d uur","%d h","%d:00"),first); T(c,45,130,b,F16,MUT); sprintf(b,TR("%d uur","%d h","%d:00"),first+10); T(c,232,130,b,F16,MUT,R_); }
static void lap(char* b,uint32_t ms){ sprintf(b,TR("%u:%02u,%u","%u:%02u.%u","%u:%02u,%u"),(unsigned)(ms/60000),(unsigned)(ms/1000%60),(unsigned)(ms/100%10)); }
static void stopw(Cv& c,const Ui& u){ rail(c,u,I_SW,th->m[3]); char b[16]; uint32_t m=u.swMs/60000; sprintf(b,"%02u:%02u",(unsigned)m,(unsigned)(u.swMs/1000%60)); T(c,44,58,b,D66); sprintf(b,TR(",%u",".%u",",%u"),(unsigned)(u.swMs/100%10)); T(c,232,58,b,M36,YEL,R_);
  for(int i=0;i<3&&i<u.lapCount;i++){ sprintf(b,TR("Ronde %u","Lap %u","Okr. %u"),u.lapCount-i); T(c,45,86+i*20,b,F18,MUT); lap(b,u.laps[i]); T(c,168,86+i*20,b,F20,FG,R_); } if(!u.lapCount){ const char* k=u.keys?(u.swRun?TR("KEY2: ronde","KEY2: lap","KEY2: okrążenie"):TR("KEY2: wissen","KEY2: reset","KEY2: wyzeruj")):u.swRun?TR("Lang KEY1: ronde","Hold KEY1: lap","Przytrzymaj KEY1:\nokrążenie"):TR("Lang KEY1: wissen","Hold KEY1: reset","Przytrzymaj KEY1:\nwyzeruj"); const char* n=strchr(k,'\n'); if(n){ char l[32]; snprintf(l,sizeof l,"%.*s",(int)(n-k),k); T(c,45,90,l,F18,MUT); T(c,45,110,n+1,F18,MUT); } else T(c,45,90,k,F18,MUT); }
  R(c,184,76,56,48,th->m[3]); T(c,212,107,u.swRun?"Stop":"Start",F20,on(th->m[3]),C_); }
static void timer_(Cv& c,const Ui& u){ rail(c,u,I_TIMER,th->m[3]); char b[24]; sprintf(b,"%02u:%02u",(unsigned)(u.timerLeft/60),(unsigned)(u.timerLeft%60)); T(c,44,56,b,D66); T(c,232,31,u.timerRun?TR("loopt","active","trwa"):u.timerLeft<u.timerTotal?TR("pauze","paused","pauza"):TR("timer","timer","czas"),F18,MUT,R_); sprintf(b,"%u min",(unsigned)(u.timerTotal/60)); T(c,232,54,b,F20,YEL,R_);
  bar(c,45,67,187,10,u.timerTotal?(float)u.timerLeft/u.timerTotal:0,YEL); R(c,45,91,187,1,LINE); T(c,45,119,TR("Wekker","Alarm","Budzik"),F20,MUT); if(u.alarmOn){ sprintf(b,"%02u:%02u",u.alarmH,u.alarmM); T(c,232,120,b,F25,FG,R_); T(c,166,119,u.alarmDays==0x3E?TR("ma–vr","Mon–Fri","pn–pt"):u.alarmDays==0x7F?TR("elke dag","every day","codziennie"):u.alarmDays==0x41?TR("za–zo","Sat–Sun","sb–nd"):TR("dagen","days","wybrane"),F18,MUT,R_);} else T(c,232,120,TR("uit","off","wył."),F25,MUT,R_); }
// Pomodoro. Werk heeft accentkleur 1 van het thema, pauze accentkleur 2.
static void pomoTime(char* b,uint32_t s){ sprintf(b,"%02u:%02u",(unsigned)(s/60),(unsigned)(s%60)); }
static const char* pomoState(const Ui& u){ return u.pomoRun?(u.pomoBrk?TR("Pauze","Break","Przerwa"):TR("Werken","Focus","Praca")):u.pomoLeft<u.pomoTotal?TR("Gestopt","Stopped","Pauza"):TR("Klaar","Ready","Gotowe"); }
static void pomodoro(Cv& c,const Ui& u){ uint32_t col=u.pomoBrk?th->a2:th->a1; float p=u.pomoTotal?(float)u.pomoLeft/u.pomoTotal:0; if(p>1) p=1; char b[24]; rail(c,u,I_POMO,col); pomoTime(b,u.pomoLeft); T(c,44,54,b,D66,th->fg); { const char* q=pomoState(u); T(c,233,26,q,W(c,q,F18)>51?F16:F18,col,R_); }
  if(u.pomoRun&&u.timeOk){ int e=(u.now.tm_hour*60+u.now.tm_min+(int)((u.pomoLeft+u.now.tm_sec)/60))%1440; sprintf(b,TR("tot %d:%02d","till %d:%02d","do %d:%02d"),H12(u,e/60),e%60); T(c,233,48,b,F16,th->mut,R_); }
  int wk=u.pomo.work[u.pomoSel],br=u.pomo.brk[u.pomoSel],W1=185*wk/(wk+br); if(W1<20) W1=20; if(W1>165) W1=165; int W2=185-W1,x2=47+W1;   // links werk, rechts pauze; gevuld is wat al voorbij is
  float a=u.pomoBrk?1:1-p,q=u.pomoBrk?1-p:0; R(c,45,67,W1,12,mix(th->bg,th->a1,28)); R(c,45,67,(int)(W1*a),12,th->a1); R(c,x2,67,W2,12,mix(th->bg,th->a2,28)); R(c,x2,67,(int)(W2*q),12,th->a2); int cur=u.pomoBrk?x2+(int)(W2*q):45+(int)(W1*a); if(cur>229) cur=229; R(c,cur,63,3,20,th->fg);
  for(int i=0;i<POMO_SETS;i++){ int x=45+i*63; bool s=i==u.pomoSel; c.fillSmoothRoundRect(x,96,61,30,6,K(c,s?col:mix(th->bg,th->fg,14))); sprintf(b,"%u/%u",u.pomo.work[i],u.pomo.brk[i]); T(c,x+30,118,b,F20,s?th->bg:th->mut,C_); } }
// Dobbelen: steen, twee stenen, munt of 1-100. Gedimd zolang hij rolt en tot de eerste worp.
static void letter(Cv& c,float x,float y,char ch,float k,uint32_t col){   // letter op de munt, k = hoe breed je hem ziet; in lijnen, want lettertypes zijn niet in te drukken
  static const struct { char ch; int8_t n; int8_t p[8][4]; } LT[]={{'H',3,{{-12,-18,-12,18},{12,-18,12,18},{-12,0,12,0}}},{'T',2,{{-14,-18,14,-18},{0,-18,0,18}}},{'K',3,{{-11,-18,-11,18},{12,-18,-9,3},{-4,-1,13,18}}},{'O',8,{{-6,-18,6,-18},{6,-18,14,-9},{14,-9,14,9},{14,9,6,18},{6,18,-6,18},{-6,18,-14,9},{-14,9,-14,-9},{-14,-9,-6,-18}}},{'R',6,{{-11,18,-11,-18},{-11,-18,5,-18},{5,-18,12,-9},{12,-9,5,0},{5,0,-11,0},{0,0,13,18}}},{'M',4,{{-16,18,-16,-18},{16,18,16,-18},{-16,-18,0,8},{16,-18,0,8}}}};
  for(auto& l:LT) if(l.ch==ch) for(int i=0;i<l.n;i++) seg(c,x+l.p[i][0]*k,y+l.p[i][1],x+l.p[i][2]*k,y+l.p[i][3],4.5f*(.5f+k/2),col); }
static void dice(Cv& c,const Ui& u){ rail(c,u,I_DICE,th->m[3]); uint32_t col=u.diceLit?th->fg:mix(th->bg,th->fg,52),pill=mix(th->bg,th->fg,14); char b[8]; const int x=138,y=52;
  if(u.dice==DICE_1) die(c,x-44,y-44,88,u.diceVal[0],col,th->bg);
  else if(u.dice==DICE_2){ die(c,47,y-42,84,u.diceVal[0],col,th->bg); die(c,145,y-42,84,u.diceVal[1],col,th->bg); }
  else if(u.dice==DICE_COIN){ float k=fabsf(u.diceTurn); bool head=(u.diceVal[0]==1)==(u.diceTurn>=0); int w=(int)(44*k+.5f); if(w>42) c.fillSmoothCircle(x,y,44,K(c,col)); else c.fillEllipse(x,y,w<2?2:w,44,K(c,col)); if(k>.35f) letter(c,x,y,head?TR('K','H','O'):TR('M','T','R'),k,th->bg); }
  else { sprintf(b,"%u",u.diceVal[0]); T(c,x,y+36,b,D102,col,C_); }
  for(int i=0;i<DICE_MODES;i++){ int px=43+i*49; bool s=i==u.dice; uint32_t bg=s?YEL:pill,fg=s?on(YEL):th->mut; c.fillSmoothRoundRect(px,106,46,24,5,K(c,bg)); if(i<=DICE_2){ T(c,px+13,125,i?"2":"1",F20,fg,C_); die(c,px+22,110,16,5,fg,bg); } else { const char* n=i==DICE_COIN?TR("Munt","Coin","Moneta"):"100"; T(c,px+23,125,n,W(c,n,F20)>42?F16:F20,fg,C_); } } }
static void batt(Cv& c,const Ui& u){ rail(c,u,I_BAT,th->m[4]); char b[24]; batTxt(b,u); T(c,44,48,b,D56,u.charging?OK:u.bat<=15?CRED:FG); if(u.charging){ T(c,232,26,TR("aan de lader","on charger","podłączono"),F18,MUT,R_); T(c,232,49,u.bat>=99?TR("Vol","Full","Pełna"):TR("Laden","Charging","Ładuje"),F25,OK,R_);} else { T(c,232,26,TR("nog ongeveer","about","jeszcze ok."),F18,MUT,R_); if(u.daysLeft>=2) sprintf(b,TR("%d dagen","%d days","%d dni"),(int)(u.daysLeft+.5f)); else sprintf(b,TR("%d uur","%d h","%d godz."),(int)(u.daysLeft*24+.5f)); T(c,232,49,b,F25,u.daysLeft<2?CRED:OK,R_); }
  float t=u.mAhScreen+u.mAhRadio+u.mAhSleep; if(t<=0) t=1; int w1=(int)(183*u.mAhScreen/t),w2=(int)(183*u.mAhRadio/t); R(c,45,62,w1,14,pal.d[0]); R(c,47+w1,62,w2,14,pal.d[1]); R(c,49+w1+w2,62,183-w1-w2,14,pal.d[2]);
  const char* n[3]={TR("Scherm","Screen","Ekran"),"Radio",TR("Slaap","Sleep","Uśpienie")}; float v[3]={u.mAhScreen,u.mAhRadio,u.mAhSleep}; uint32_t *cl=pal.d; for(int i=0;i<3;i++){ int x=45+i*68; T(c,x,94,n[i],F18,cl[i]); sprintf(b,TR("%d,%d","%d.%d","%d,%d"),(int)v[i],(int)(v[i]*10)%10); T(c,x,112,b,F20); } T(c,45,130,TR("mAh vandaag, geschat","mAh today, estimated","mAh dzisiaj, szacunkowo"),F16,MUT); }
static void settings(Cv& c,const Ui& u){ rail(c,u,I_SET,th->m[4]); int off=u.setSel>3?u.setSel-3:0; for(int r=0;r<4;r++){ int i=r+off,y=(int)(r*33.75f); bool s=i==u.setSel; if(s) R(c,36,y,204,34,mix(BG,GRY,18)); else if(r) R(c,45,y,181,1,LINE); T(c,45,y+24,SET_NAMES[i],F20); const char* v=u.setVal[i]?u.setVal[i]:""; bool fit=W(c,SET_NAMES[i],F20)+W(c,v,F20)<172; T(c,226,y+(fit?24:23),v,fit?F20:F16,s?YEL:FG,R_); }
  R(c,234,4,3,127,LINE); R(c,234,4+off*127/SET_COUNT,3,4*127/SET_COUNT,GRY); }
static void pair(Cv& c,const Ui& u){ rail(c,u,I_WIFI,th->m[0]); char b[40];
  if(u.pairState==0){ R(c,36,0,135,135,0xFFFFFF); c.qrcode(u.qr,45,9,117,3); T(c,178,24,TR("Scan","Scan","Skanuj"),F20); T(c,178,44,TR("met je","with a","kod"),F18,MUT); { const char* q=TR("telefoon","phone","telefonem"); T(c,178,62,q,W(c,q,F18)>60?F16:F18,MUT); } T(c,178,94,TR("sluit over","closes in","zostało"),F16,MUT); sprintf(b,"%u:%02u",u.pairLeft/60,u.pairLeft%60); T(c,178,114,b,F20,YEL); }
  else if(u.pairState==1){ T(c,45,28,TR("Telefoon verbonden","Phone connected","Telefon połączony"),F20,OK); T(c,45,56,TR("Kies je netwerk op de","Pick your network on","Wybierz sieć na stronie,"),F18); T(c,45,75,TR("pagina die opent.","the page that opens.","która się otworzy."),F18); T(c,45,103,TR("Opent er niets? Ga naar","Nothing opens? Go to","Nic się nie otwiera? Wejdź na"),F18,MUT); T(c,45,125,"192.168.4.1",F20,YEL); }
  else if(u.pairState==2){ wait(c,TR("Verbinden…","Connecting…","Łączenie…"),u.pairNet); } else if(u.pairState==3){ T(c,45,54,TR("Verbonden","Connected","Połączono"),M36,OK); TF(c,45,84,u.pairNet,F20,FG,187); T(c,45,110,TR("De tijd is gelijkgezet","The time has been set","Zegar został ustawiony"),F18,MUT); }
  else { T(c,45,40,TR("Niet gelukt","Didn't work","Nie udało się"),F25,CRED); TF(c,45,66,u.pairNet,F20,FG,187); T(c,45,92,TR("Controleer het wachtwoord","Check the password","Sprawdź hasło"),F18,MUT); T(c,45,112,TR("en probeer het opnieuw","and try again","i spróbuj ponownie"),F18,MUT); } }
static void alarm_(Cv& c,const Ui& u){ char h[4],m[4],b[16]; const uint32_t bg=th->m[3],ink=on(bg); c.fillScreen(K(c,bg)); hhmm(h,m,u); I(c,9,32,I_TIMER,IC70,ink); T(c,92,38,u.alarmText?u.alarmText:"",F25,ink); sprintf(b,"%s:%s",h,m); T(c,90,92,b,D66,ink); T(c,92,121,TR("Druk op een knop","Press any button","Naciśnij przycisk"),F20,ink); }

void uiDraw(Cv& c,Screen s,const Ui& u){
  setTheme(&THEMES[s==S_BOOT?0:u.theme%THEME_COUNT]); zf=u.font%ZCOUNT;
  switch(s){
    case S_FACE: switch(u.face){ case FACE_BLOK: blok(c,u); break; case FACE_ANALOOG: analoog(c,u); break; case FACE_NIXIE: nixie(c,u); break; case FACE_HORIZON: horizon(c,u); break; case FACE_DIGI: digi(c,u); break; case FACE_RINGEN: ringen(c,u); break; case FACE_RETRO: retro(c,u); break; case FACE_WOORD: woord(c,u); break; case FACE_CONSOLE: console_(c,u); break; case FACE_SYSTEEM: systeem(c,u); break; default: toeren(c,u);} break;
    case S_MENU: menu(c,u); break; case S_WIFI: wifi(c,u); break; case S_WDETAIL: wdetail(c,u); break; case S_GUARD: guard(c,u); break; case S_CHAN: chan(c,u); break;
    case S_BLE: ble(c,u); break; case S_TRACK: track(c,u); break; case S_REMOTE: remote(c,u); break; case S_LEARN: learn(c,u); break; case S_SOUND: sound(c,u); break; case S_MEMO: memo(c,u); break;
    case S_STEPS: steps(c,u); break; case S_STOPW: stopw(c,u); break; case S_TIMER: timer_(c,u); break; case S_BATT: batt(c,u); break; case S_SETTINGS: settings(c,u); break; case S_PAIR: pair(c,u); break;
    case S_ALARM: alarm_(c,u); break; 
#if SW_GTV
    case S_GTV: gtv(c,u); break;
#endif
#if SW_CAST
    case S_CAST: cast(c,u); break;
#endif
    case S_POMO: pomodoro(c,u); break; case S_DICE: dice(c,u); break; case S_MSG: c.fillScreen(K(c,BG)); T(c,120,64,u.msg1,W(c,u.msg1,F25)>228?F20:F25,FG,C_); T(c,120,92,u.msg2,F18,MUT,C_); break;
    case S_BOOT: c.fillScreen(K(c,BG)); T(c,120,52,"StickWatch",M36,FG,C_); T(c,120,74,"Ptyskju version",F18,th->a2,C_); bar(c,30,91,180,5,u.boot,th->a2); T(c,120,120,u.msg2,F18,MUT,C_); break;   // vaste kleuren: het thema is nog niet gekozen
  }
}
