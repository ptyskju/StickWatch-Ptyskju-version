// Het thema Oldschool: zwarte punten op een groen glas. Hoort bij ui.cpp en wordt alleen daar ingevoegd.
// De schermen zelf zijn die van de andere thema's. Hier staat wat er anders aan is: letters, cijfers en iconen uit losse punten, de statusbalk met een schuifbalk, en hard(), dat van elke tussentint een patroon maakt.
#pragma once
#include "pixfont.h"

// ---- Kleuren -----------------------------------------------------------------
static uint32_t dim3(uint32_t v){ return mix(v,v==BG?FG:BG,27)+0x10; }   // de naad tussen twee punten van 3 bij 3. Dat beetje blauw zie je niet, en zo weet hard() dat dit geen tint is
static void flip(bool on){ if(!old()) return; static Theme t; if(!on){ setTheme(&THEMES[THEME_OLD]); return; } t=THEMES[THEME_OLD]; const uint32_t ink=t.fg; t.fg=t.bg; t.bg=ink; t.mut=t.a1=t.a2=t.ok=t.bad=t.ia=t.pb=t.fg; t.pa=t.ib=t.dial=ink; for(auto& m:t.m) m=ink; for(auto& s:t.s) s=t.fg; oldInv=t; setTheme(&oldInv); }   // een gekozen rij: groen op zwart
static uint32_t full(uint32_t v){ return old()?FG:v; }      // een vlak dat op moet vallen, in de andere thema's in een kleur van het menu

// ---- Letters -------------------------------------------------------------------
static uint32_t utf(const char*& s){ uint8_t a=*s++; if(a<0x80) return a; const int n=a>=0xF0?3:a>=0xE0?2:1; uint32_t v=a&(0x3F>>n); for(int i=0;i<n&&(*s&0xC0)==0x80;i++) v=v<<6|(*s++&0x3F); return v; }
static int glyph(uint32_t ch){ int a=0,b=PXN-1; while(a<=b){ const int m=(a+b)/2; if(PXCODE[m]==ch) return m; if(PXCODE[m]<ch) a=m+1; else b=m-1; } return -1; }
static const struct { char ch; uint16_t c[8]; } FATS[]={{'M',{0x1FC,0x1FC,0x18,0x30,0x30,0x18,0x1FC,0x1FC}},{'W',{0x1FC,0x1FC,0xC0,0x60,0x60,0xC0,0x1FC,0x1FC}},{'m',{0x1F0,0x1F0,0x10,0x1F0,0x1F0,0x10,0x1F0,0x1E0}},{'w',{0x1F0,0x1F0,0x100,0x1F0,0x1F0,0x100,0x1F0,0x1F0}}};   // te breed om dikker te maken, dus getekend
// De kolommen van een letter, in punten. fat: elke stam een punt dikker, 2: een grote letter, slim: een kolom minder.
static const struct { uint16_t ch; uint8_t n; uint16_t c[8]; } POINTS[]={{'.',2,{0x180,0x180}},{0x2026,8,{0x180,0x180,0,0x180,0x180,0,0x180,0x180}},{':',2,{0x1B0,0x1B0}},{0xB7,2,{0x60,0x60}}};   // vierkante punten voor de grote letters, anders worden het streepjes
static int cols(uint32_t ch,int fat,bool slim,uint16_t* o){ if(fat) for(auto& p:POINTS) if(p.ch==ch&&(fat>1||p.n>2)){ for(int i=0;i<p.n;i++) o[i]=p.c[i]&(fat>1?0xFFFF:0x100); return p.n; } const int g=glyph(ch); if(g<0){ for(int i=0;i<3;i++) o[i]=i==1?0x104:0x1FC; return 3; } int n=0; for(int i=PXAT[g];i<PXAT[g+1];i++) if(!slim||i-PXAT[g]!=PXDROP[g]) o[n++]=PXCOL[i]; if(fat) for(auto& f:FATS) if(f.ch==ch){ memcpy(o,f.c,16); return 8; } if(fat){ for(int i=n;i>0;i--) o[i]=(i<n?o[i]:0)|o[i-1]; n++; } return n; }
// Elke maat komt uit dezelfde letters van 7 hoog. rh: hoe hoog elke rij wordt, zodat alle balken even dik blijven.
struct PxF { uint8_t px,fat,slim,gap,sp; uint8_t rh[PXROWS]; };
static const PxF PXF[11]={{1,0,0,1,3,{1,1, 2,1,2,1,2,1,2, 1,2}},{1,1,0,1,3,{2,1, 2,1,2,2,2,1,2, 2,1}},{1,1,0,1,4,{2,2, 2,2,2,2,2,2,2, 2,2}},{2,2,1,1,5,{2,2, 2,2,2,2,2,2,2, 2,2}},{3,2,1,2,8,{3,3, 3,3,3,3,3,3,3, 3,3}},
 {2,2,0,2,6,{2,2, 2,2,2,2,2,2,2, 2,2}},{2,2,0,2,6,{2,2, 2,2,2,2,2,2,2, 2,2}},{2,2,1,2,6,{2,2, 2,2,2,2,2,2,2, 2,2}},{2,2,1,1,5,{2,2, 2,2,2,2,2,2,2, 2,2}},{1,1,0,1,4,{2,2, 2,2,2,2,2,2,2, 2,2}},{3,0,1,3,9,{3,3, 3,3,3,3,3,3,3, 3,3}}};   // F16 F18 F20 F25 M36, kleine cijfers, de naam in het menu (gewoon, smal, krap), zijn buren, en het nummer in de statusbalk
// Grote cijfers: balken met afgeknipte hoeken. Maten in punten: breedte, hoogte, dikte; p is hoe groot een punt is.
struct PxD { uint8_t p,w,h,t; };
static const PxD PXD[9]={{2,5,7,2},{3,8,13,2},{3,10,15,3},{3,13,24,4},{3,7,11,2},{3,9,15,3},{3,13,20,4},{3,15,24,5},{3,13,18,4}};   // D23 D56 D66 D102, dan de vier maten voor de wijzerplaten, en die van Systemen
static Fnt OZ[5],OM[5];                                           // plaatshouders voor de rest
static const uint8_t OZH[4]={33,45,60,72};
static int letterNo(const Fnt& f){ return &f==&F16?0:&f==&F18?1:&f==&F20?2:&f==&F25?3:&f==&M36?4:&f==&D23?5:&f>=OM&&&f<OM+5?6+(int)(&f-OM):-1; }
static const PxD& digitNo(const Fnt& f){ return PXD[&f==&D23?0:&f==&D56?1:&f==&D66?2:&f==&D102?3:&f>=OZ&&&f<OZ+5?4+(int)(&f-OZ):1]; }
static int bigW(uint32_t c,const PxD& d){ const int g=1; return (c==':'||c=='.'||c==','?d.t:c==0xB0?d.t+3:c=='-'||c==0x2212||c==0x2013?d.w*6/10:c==' '?d.w/2:d.w)+g; }
static int owid(const char* s,const Fnt& f){ int n=0; const int k=letterNo(f); if(k<0){ const PxD& d=digitNo(f); while(*s) n+=bigW(utf(s),d); return n?(n-1)*d.p:0; }
  const PxF& p=PXF[k]; uint16_t o[10]; while(*s){ const uint32_t ch=utf(s); n+=ch==' '?p.sp:cols(ch,p.fat,p.slim,o)*p.px+p.gap; } return n?n-p.gap:0; }
// Een vak van w bij h punten van p beeldpunten. Bij 3 zie je de naden.
static bool seams=true;                                           // in de statusbalk geen naden, daar vervagen kleine dingen van
static void block(Cv& c,int x,int y,int w,int h,int p,uint32_t v){ if(w<=0||h<=0) return; c.fillRect(x,y,w*p,h*p,K(c,v)); if(p!=3||!seams) return; const uint32_t q=K(c,dim3(v)); for(int i=2;i<w*3;i+=3) c.drawFastVLine(x+i,y,h*3,q); for(int i=2;i<h*3;i+=3) c.drawFastHLine(x,y+i,w*3,q); }
static void bigDigit(Cv& c,int x,int y,uint32_t ch,const PxD& d,uint32_t v){ const int w=d.w,h=d.h,t=d.t,p=d.p,m=(h-t)/2; auto r=[&](int a,int b,int e,int f){ block(c,x+a*p,y+b*p,e,f,p,v); };
  if(ch==':'){ r(0,h*28/100,t,t); r(0,h-h*28/100-t,t,t); return; } if(ch=='.'){ r(0,h-t,t,t); return; } if(ch==','){ r(0,h-t,t,t); r(0,h,t>1?t-1:1,t>1?t-1:1); return; } if(ch=='-'||ch==0x2212||ch==0x2013){ r(0,m,w*6/10,t); return; }
  if(ch==0xB0){ const int q=t+3,b=1+(t>2); r(0,0,q,b); r(0,q-b,q,b); r(0,0,b,q); r(q-b,0,b,q); return; }
  if(ch=='%'){ const int q=t+1; r(0,0,q,q); r(w-q,h-q,q,q); for(int j=0;j<h;j++) r(((h-1-j)*(w-t)*2+h-1)/(2*(h-1)),j,t>2?t-1:t,1); return; }
  if(ch=='1'){ const int s=(w-t+1)/2; r(s,0,t,h); r(s-t+(t>2),t-(t>2),t,t-(t>3)); return; }
  static const uint8_t SEG[10]={0x3F,0,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F}; if(ch<'0'||ch>'9') return; const uint8_t s=SEG[ch-'0']; const int k=t>3?2:1; enum { A=1,B=2,C=4,D=8,E=16,F=32,G=64 };
  const bool tl=(s&A)&&(s&F),tr=(s&A)&&(s&B),bl=(s&D)&&(s&E),br=(s&D)&&(s&C);   // hoeken waar twee balken samenkomen: daar gaan k punten af
  for(int j=0;j<k;j++){ const int q=k-j; if(s&A) r(tl?q:0,j,w-(tl?q:0)-(tr?q:0),1); if(s&D) r(bl?q:0,h-1-j,w-(bl?q:0)-(br?q:0),1); if(!(s&A)){ if(s&F) r(0,j,t,1); if(s&B) r(w-t,j,t,1); } if(!(s&D)){ if(s&E) r(0,h-1-j,t,1); if(s&C) r(w-t,h-1-j,t,1); } }
  if(s&A) r(0,k,w,t-k); if(s&D) r(0,h-t,w,t-k); if(s&G) r(0,m,w,t); if(s&F) r(0,k,t,m+t-k); if(s&B) r(w-t,k,t,m+t-k); if(s&E) r(0,m,t,h-m-k); if(s&C) r(w-t,m,t,h-m-k); }
static int otext(Cv& c,int x,int y,const char* s,const Fnt& f,uint32_t col,Al a){ const int all=owid(s,f); if(&f==&F25&&a==L&&x+all>c.width()-3) return otext(c,x,y,s,F20,col,a); col=fabsf(lum(col)-lum(BG))*5<fabsf(lum(FG)-lum(BG))?BG:FG; if(a==C_) x-=all/2; else if(a==R_) x-=all; const int k=letterNo(f); if(k<0){ const PxD& d=digitNo(f); while(*s){ const uint32_t ch=utf(s); bigDigit(c,x,y-d.h*d.p,ch,d,col); x+=bigW(ch,d)*d.p; } return all; }
  const PxF& p=PXF[k]; int top=y; for(int i=0;i<PXHIGH+7;i++) top-=p.rh[i]; uint16_t o[10]; const uint32_t v=K(c,col);
  while(*s){ const uint32_t ch=utf(s); if(ch==' '){ x+=p.sp; continue; } const int n=cols(ch,p.fat,p.slim,o); for(int i=0;i<n;i++,x+=p.px) for(int r=0,Y=top;r<PXROWS;){ if(!(o[i]>>r&1)){ Y+=p.rh[r++]; continue; } int e=r,h=0; while(e<PXROWS&&o[i]>>e&1) h+=p.rh[e++]; if(p.px==3) block(c,x,Y,1,h/3,3,col); else c.fillRect(x,Y,p.px,h,v); r=e; Y+=h; } x+=p.gap; } return all; }

// ---- Iconen --------------------------------------------------------------------
// Na de iconen van het menu volgen in tools/pixicons.txt die van het weer, van de pagina's van het weer, en van de knoppen.
enum { PX_CLEAR=MENU_COUNT, PX_MOON, PX_PARTLY, PX_CLOUDY, PX_FOG, PX_DRIZZLE, PX_RAIN, PX_SNOW, PX_STORM, PX_FEEL, PX_DAY, PX_WIND, PX_DROP, PX_FLAKE, PX_BTN };
static int pxIcon(Ico i){ for(int k=0;k<MENU_COUNT;k++) if(MENU_ICO[k]==i) return k; return -1; }
static int pxAny(Ico i){ return i>=I_POWER&&i<=I_RIGHT?PX_BTN+(i-I_POWER):pxIcon(i); }
static int pxWx(uint8_t code,bool night){ return code==WX_CLEAR?night?PX_MOON:PX_CLEAR:code==WX_PARTLY?night?PX_PARTLY:pxIcon(I_WEATHER):PX_CLOUDY+code-WX_CLOUDY; }
static void oico(Cv& c,int cx,int cy,int i,int p,uint32_t v){ const auto& q=PXICON[i]; const int x=cx-q.w*p/2,y=cy-q.h*p/2; for(int j=0;j<q.h;j++) for(int k=0;k<q.w;){ const uint32_t r=PXROW[q.at+j]; if(!(r>>k&1)){ k++; continue; } int e=k; while(e<q.w&&r>>e&1) e++; block(c,x+k*p,y+j*p,e-k,1,p,v); k=e; } }
static void obat(Cv& c,int cx,int cy,const Ui& u){ const int x=cx-12,y=cy-7; R(c,x+1,y,19,14,FG); R(c,x,y+1,21,12,FG); R(c,x+2,y+2,17,10,BG); R(c,x+21,y+4,3,6,FG); R(c,x+3,y+3,std::max(2,(u.bat*15+50)/100),8,FG); }   // accu, zo groot als de iconen, gevuld tot waar hij is

static void oshoe(Cv& c,int x,int y,uint32_t v){ static const uint32_t S[12]={0x1F,0x3F,0x3F,0xFF,0x3FF,0x3FFF,0x1FFFF,0x3FFFF,0x3FFFF,0,0x3FFFF,0x1FFFE}; for(int j=0;j<12;j++) for(int i=0;i<18;i++) if(S[j]>>i&1) c.drawPixel(x+i,y+j,K(c,v)); }   // de schoen van Stappen, klein
static void osun(Cv& c,int x,int y,int r,uint32_t v){ for(int j=0;j<r;j++){ const int w=(int)(sqrtf(r*r-j*j)+.5f); c.fillRect(x-w,y-1-j,2*w,1,K(c,v)); } c.fillRect(x-r-4,y+1,2*r+8,2,K(c,v)); const int q=r+2; c.fillRect(x-1,y-q-3,2,3,K(c,v)); for(int s=-1;s<2;s+=2) c.fillRect(s<0?x-q-1:x+q-1,y-q,2,2,K(c,v)); }   // zon op de horizon met drie stralen
static void halo(Cv& c,int x,int y,const char* s,const Fnt& f){ seams=false; for(int i=-3;i<=3;i+=3) for(int j=-3;j<=3;j+=3) if(i||j) otext(c,x+i,y+j,s,f,BG,C_); seams=true; const PxD& d=digitNo(f); x-=owid(s,f)/2; while(*s){ const uint32_t ch=utf(s); if(ch!='1'&&ch!=':') R(c,x,y-d.h*d.p,d.w*d.p,d.h*d.p,BG); x+=bigW(ch,d)*d.p; } }   // een rand in de kleur van het glas om grote cijfers

// ---- Statusbalk ---------------------------------------------------------------------
// Dezelfde overal: het icoon van de app (in het menu de accu), het nummer van waar je bent, en dat nog eens als blokje op een stippellijn. Geen klok.
static int oapp=-1; static bool oinv;                               // welk menu-item bij het scherm hoort, en of de balk zwart is
static void orail(Cv& c,const Ui& u,int ico,bool alarm=false){ const bool tall=c.height()>c.width(); oinv=alarm; if(alarm) flip(true); R(c,0,0,tall?135:36,tall?30:135,BG); oapp=ico>=0?ico:u.menu;
  if(ico>=0) oico(c,tall?19:18,tall?15:18,ico,1,FG); else if(ico==-1) obat(c,tall?19:18,tall?15:18,u); if(alarm) flip(false); }
static int shown(const Ui& u,int item){ int n=0; for(int i=0;i<item;i++) if(!(u.hide>>i&1)) n++; return n; }
static void obar(Cv& c,Screen s,const Ui& u){ int at,n=uiDots(s,u,at); if(s==S_FACE||s==S_MSG||s==S_ALARM||s==S_BOOT||(s==S_TRACK&&u.trackFound)) return;   // die vullen het hele scherm
  const int set=s==S_PAIR||s==S_LINK?SET_PAIR:s==S_FORGET?SET_NETS:s==S_WEB?u.setSel:-1; if(set>=0){ at=set; n=SET_COUNT; }   // een scherm onder een instelling houdt het nummer van die instelling
  else if(n<2){ at=shown(u,s==S_NETS?MENU_COUNT-1:oapp); n=shown(u,MENU_COUNT-1)+1; }   // niets om door te lopen: het nummer van de app zelf
  char b[8]; sprintf(b,"%d",at+1); if(oinv) flip(true); seams=false; const bool tall=c.height()>c.width(); enum { TL=9 }; const int a=tall?79:67,len=tall?51:63,mid=tall?15:18,k=a+((len-TL)*at+(n-1)/2)/std::max(1,n-1); T(c,tall?55:18,tall?26:60,b,OM[4],FG,C_);
  for(int i=0;i<len;i+=6) if(a+i+5<=k||a+i>=k+TL+2){ if(tall) block(c,a+i,mid-1,1,1,3,FG); else block(c,mid-1,a+i,1,1,3,FG); } if(tall) block(c,k,mid-4,3,3,3,FG); else block(c,mid-4,k,3,3,3,FG); seams=true; if(oinv) flip(false); oinv=false; }

// ---- Van tinten naar punten ---------------------------------------------------------
// De schermen mogen gewoon met tussentinten tekenen. Een vlak van 12 tot 15 % wordt een omtrek (knoppen, de baan van een balk), een dunne lijn wordt een stippellijn, een ander vlak een patroon, en de zachte rand van een lijn of cirkel valt op de helft.
static uint16_t px16(uint32_t v){ return __builtin_bswap16((v>>19&31)<<11|(v>>10&63)<<5|(v>>3&31)); }
static void hard(Cv& c){ const Theme& t0=THEMES[THEME_OLD]; const int w=c.width(),h=c.height(); uint16_t* o=(uint16_t*)c.getBuffer(); const uint32_t bg=t0.bg,fg=t0.fg; const uint16_t B=px16(bg),F=px16(fg),keep_[2]={px16(mix(fg,bg,27)+0x10),px16(mix(bg,fg,27)+0x10)}; const int gb=bg>>10&63,gf=fg>>10&63;
  static const uint8_t M[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}}; static uint8_t lv[3][242]; auto level=[&](int y,uint8_t* l){ if(y<0||y>=h){ memset(l,255,w+2); return; } const uint16_t* i=o+y*w; for(int x=0;x<w;x++){ const int g=__builtin_bswap16(i[x])>>5&63,v=(gb-g)*100/(gb-gf); l[x+1]=v<0?0:v>100?100:v; } l[0]=l[1]; l[w+1]=l[w]; };
  uint8_t *up=lv[0],*now=lv[1],*down=lv[2]; level(0,now); memcpy(up,now,w+2);
  for(int y=0;y<h;y++){ if(y+1<h) level(y+1,down); else memcpy(down,now,w+2); uint16_t* q=o+y*w; for(int x=0;x<w;x++){ const uint16_t v=q[x]; if(v==B||v==F||v==keep_[0]||v==keep_[1]) continue; const int t=now[x+1],l=now[x],r=now[x+2],a=up[x+1],b=down[x+1]; const bool H=l==t||r==t,V=a==t||b==t; bool ink;
      if(t<=3||t>=97) ink=t>50; else if(H&&V&&t>=12&&t<=15) ink=l<12||r<12||a<12||b<12; else if(H&&!V&&a<6&&b<6) ink=t<20?x%3==0:t<50?!(x&1):true; else if(V&&!H&&l<6&&r<6) ink=t<20?y%3==0:t<50?!(y&1):true;
      else if(H&&V) ink=t*16>M[y&3][x&3]*100+50; else ink=t>42; q[x]=ink?F:B; } std::swap(up,now); std::swap(now,down); } }

// ---- Wijzerplaat Standby ---------------------------------------------------------
// Het hele scherm is een rooster van 80 bij 45 punten, rechtop 45 bij 80. Ook in de andere thema's, dan in hun kleuren.
static struct { uint8_t* d; int w,h; } dg;               // een byte per punt, in het externe geheugen
static void gp(int x,int y,int k){ if(x>=0&&y>=0&&x<dg.w&&y<dg.h) dg.d[y*dg.w+x]=k; }
static void gr(int x,int y,int w,int h,int k){ for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) gp(i,j,k); }
static int gw(const char* s,bool fat,bool slim){ uint16_t o[10]; int n=0; while(*s){ const uint32_t ch=utf(s); n+=ch==' '?slim?2:3:cols(ch,fat,slim,o)+1; } return n?n-1:0; }
static void gt(int x,int y,const char* s,int k,bool fat,bool slim){ uint16_t o[10]; while(*s){ const uint32_t ch=utf(s); if(ch==' '){ x+=slim?2:3; continue; } const int n=cols(ch,fat,slim,o); for(int i=0;i<n;i++) for(int r=0;r<PXROWS;r++) if(o[i]>>r&1) gp(x+i,y-PXHIGH+r,k); x+=n+1; } }
static bool gfit(int cx,int y,const char* s,int w,int k,bool fat){ const bool f=fat&&gw(s,true,false)<=w,n=!f&&gw(s,false,false)>w; if(n&&gw(s,false,true)>w) return false; gt(cx-gw(s,f,n)/2,y,s,k,f,n); return true; }
static void gbig(int cx,int y,const char* s,const PxD& d,int k);
static void gshow(Cv& c){ const int w=dg.w*3; uint16_t* o=(uint16_t*)c.getBuffer(); const uint32_t ink[5]={th->bg,th->fg,th->mut,th->a1,th->a2}; uint16_t dot[5],seam_[5]; for(int i=0;i<5;i++){ dot[i]=px16(ink[i]); seam_[i]=px16(mix(ink[i],th->bg,30)); } const bool day=lum(th->bg)>lum(th->fg); const uint16_t ghost=px16(mix(th->bg,th->fg,4)),shade=day?px16(mix(th->bg,th->fg,10)):ghost; dot[0]=ghost; seam_[0]=px16(th->bg);
  for(int j=0;j<dg.h;j++) for(int i=0;i<dg.w;i++){ const uint8_t* d=dg.d+j*dg.w+i; const uint16_t a=!*d&&i&&j&&d[-dg.w-1]?shade:dot[*d],b=seam_[*d]; uint16_t* q=o+j*3*w+i*3; q[0]=q[1]=q[w]=q[w+1]=a; q[2]=q[w+2]=q[2*w]=q[2*w+1]=q[2*w+2]=b; } }
static void gbig(int cx,int y,const char* s,const PxD& d,int k){ int n=-1; for(const char* q=s;*q;) n+=bigW(utf(q),d); int x=cx-n/2; const int w=d.w,h=d.h,t=d.t,m=(h-t)/2; while(*s){ const uint32_t ch=utf(s); auto r=[&](int a,int b,int e,int f){ gr(x+a,y+b,e,f,k); };
    if(ch==':'){ r(0,h*28/100,t,t); r(0,h-h*28/100-t,t,t); } else if(ch=='-') r(0,m,w*6/10,t); else if(ch=='1'){ const int q=(w-t+1)/2; r(q,0,t,h); r(q-t+(t>2),t-(t>2),t,t-(t>3)); }
    else if(ch>='0'&&ch<='9'){ static const uint8_t SEG[10]={0x3F,0,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F}; const uint8_t g=SEG[ch-'0']; if(g&1) r(0,0,w,t); if(g&8) r(0,h-t,w,t); if(g&64) r(0,m,w,t); if(g&32) r(0,0,t,m+t); if(g&2) r(w-t,0,t,m+t); if(g&16) r(0,m,t,h-m); if(g&4) r(w-t,m,t,h-m);
      if((g&33)==33) gp(x,y,0); if((g&3)==3) gp(x+w-1,y,0); if((g&24)==24) gp(x,y+h-1,0); if((g&12)==12) gp(x+w-1,y+h-1,0); } x+=bigW(ch,d); } }
// Een teken van hoogstens 7 bij 7 punten onder een meter.
static void gart(uint8_t p,int x,int y,int k,bool right){ static const struct { uint8_t p,w; const char* a; } A[]={{P_STEPS,9,"####....." "####....." "#####...." "########." "#########" "........." "#########"},{P_BAT,7,"######." "####.##" "####.##" "######."},{P_DAY,5,".###." "#.#.#" "#.###" "#...#" ".###."},{P_SEC,5,"#####" ".###." "..#.." ".###." "#####"},{P_SUN,7,"...#..." ".#...#." "..###.." ".#####." "#######"},{P_TEMP,3,".#." ".#." ".#." "###" "###" ".#."},{P_RAIN,5,"..#.." ".###." "#####" "#####" ".###."}};
  for(auto& q:A) if(q.p==p){ const int n=strlen(q.a); if(right) x-=q.w-1; for(int i=0;i<n;i++) if(q.a[i]=='#') gp(x+i%q.w,y+i/q.w,k); } }
static const char* const DAYS_T[LANG_COUNT][7]={{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},{"zondag","maandag","dinsdag","woensdag","donderdag","vrijdag","zaterdag"},{"niedziela","poniedziałek","wtorek","środa","czwartek","piątek","sobota"}};
static void standby(Cv& c,const Ui& u){ const bool tall=c.height()>c.width(); dg.w=tall?45:80; dg.h=tall?80:45; static Cv mem; if(!mem.getBuffer()){ mem.setColorDepth(8); mem.setPsram(true); if(!mem.createSprite(80,45)) return; } dg.d=(uint8_t*)mem.getBuffer(); memset(dg.d,0,80*45); const int W_=dg.w,mid=W_/2,n=5,bh=tall?7:5,y0=tall?13:2; char b[32],h[4],m[4];
  for(int s=0;s<2;s++){ const uint8_t p=sl(u,s); if(!p) continue; const float v=val(u,p).p; const int on=(int)(std::min(v,1.f)*n+.5f),y1=y0+n*(bh+1)+2; for(int i=0;i<n;i++){ const int w=3+i*4/(n-1),y=y0+(n-1-i)*(bh+1); if(i<on) gr(s?W_-1-w:1,y,w,bh,s?4:3); } gart(p,s?W_-2:1,y1+(p==P_BAT),s?4:3,s); }   // twee meters van vijf blokken
  auto line=[&](int i,int y,int w,const char* own,bool fat,int k){ const uint8_t p=sl(u,i); if(!p){ gfit(mid,y,own,w,k,fat); return; } Val q=val(u,p); if(p==P_BAT||(hasIcon(p)&&!strcmp(q.full,q.v))){ char t[32]; snprintf(t,sizeof t,"%s %s",q.name,q.v); if(gfit(mid,y,t,w,k,fat)) return; } if(!gfit(mid,y,q.full,w,k,fat)&&!gfit(mid,y,q.v,w,k,fat)&&p==P_DATE&&u.timeOk){ q=val(u,P_WDAY); gfit(mid,y,q.v,w,k,fat); } };
  hhmm(h,m,u);
  if(!tall){ line(2,1,58,DESK_NAME,false,2); sprintf(b,"%s:%s",h,m); gbig(mid,11,b,PxD{3,10,15,3},1); line(3,28,58,"",false,2); line(4,37,58,"Menu",true,1); }
  else { const int wd=u.now.tm_wday%7; if(sl(u,2)||!u.timeOk||!gfit(mid,2,DAYS_T[gLang][wd],43,2,false)) line(2,2,43,DAY[wd],false,2); gbig(mid,13,h,PxD{3,11,18,3},1); gbig(mid,34,m,PxD{3,11,18,3},1);
    const uint8_t p=sl(u,3); if(p==P_DATE&&u.timeOk){ sprintf(b,"%d",u.now.tm_mday); gfit(mid,54,b,20,2,false); gfit(mid,62,MON[u.now.tm_mon%12],22,2,false); } else line(3,59,28,"",false,2); line(4,72,43,"Menu",true,1); }
  gshow(c); }
