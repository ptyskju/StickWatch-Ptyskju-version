// De bewegingen tussen de schermen. Hoort bij ui.cpp en wordt alleen daar ingevoegd.
// uiShow() tekent een scherm en ziet zelf wat er sinds het vorige beeld veranderd is. Hoort daar een beweging bij, dan mengt hij het oude en het nieuwe beeld tot hij er is. Die twee
// worden één keer getekend, dus een stap kost alleen het mengen. Ook hier geen hardware: de tijd komt mee, zodat elke beweging op een pc na te spelen is.
#pragma once
#include <utility>

// ---- Punten ----------------------------------------------------------------
// Rechtstreeks in het geheugen van het doek: 16 bits per punt met de bytes omgedraaid, zoals het scherm ze wil.
static uint16_t* pix(Cv& c){ return (uint16_t*)c.getBuffer(); }
static uint16_t c5(uint32_t v){ return __builtin_bswap16((v>>19&31)<<11|(v>>10&63)<<5|(v>>3&31)); }
static uint32_t at5(Cv& c,int x,int y){ const auto q=c.readPixelRGB(x,y); return q.r<<16|q.g<<8|q.b; }
static uint16_t mix5(uint16_t a,uint16_t b,uint32_t k){ a=__builtin_bswap16(a); b=__builtin_bswap16(b); const uint32_t M=0x07E0F81F,x=(a|(uint32_t)a<<16)&M,y=(b|(uint32_t)b<<16)&M,o=(x*(32-k)+y*k+0x02008010)>>5&M; return __builtin_bswap16((uint16_t)(o|o>>16)); }   // k: 0 is a, 32 is b; afgerond, anders kleurt donkergrijs groen
static uint16_t dim5(uint16_t a,int s){ a=__builtin_bswap16(a); const int r=a>>11,g=a>>5&63,b=a&31,q=(r*s+16)>>5; return __builtin_bswap16(q<<11|(r==b&&abs(g-2*r)<2?2*q:(g*s+16)>>5)<<5|((b*s+16)>>5)); }   // s/32 zo licht; grijs blijft grijs, want groen heeft een bit meer en zou anders gaan zweven
static Spot clip_;                                        // hierbinnen tekent put()
static void put(Cv& d,Cv& s,int dx,int dy,int k=0){ const int w=d.width(); const int x0=dx>clip_.x?dx:clip_.x,x1=std::min(dx+w,clip_.x+clip_.w),y0=dy>clip_.y?dy:clip_.y,y1=std::min(dy+(int)d.height(),clip_.y+clip_.h); if(x0>=x1) return;   // beeld s op (dx,dy), k/32 donkerder
  for(int y=y0;y<y1;y++){ uint16_t* o=pix(d)+y*w+x0; const uint16_t* i=pix(s)+(y-dy)*w+x0-dx; if(!k) memcpy(o,i,(x1-x0)*2); else for(int n=x1-x0;n--;) *o++=dim5(*i++,32-k); } }
static void slip(Cv& d,Cv& s,Spot q,int dx,int dy){ const int x0=std::max(q.x,q.x+dx),x1=std::min(q.x+q.w,q.x+q.w+dx),y0=std::max(q.y,q.y+dy),y1=std::min(q.y+q.h,q.y+q.h+dy); if(x1<=x0||y1<=y0) return; clip_={x0,y0,x1-x0,y1-y0}; put(d,s,dx,dy); }   // alleen vak q van beeld s, verschoven binnen datzelfde vak
// Vak b uit beeld s, verschoven. Achtergrond bg wordt kleur to, en wat erop staat vervaagt voor p.
static void veil(Cv& d,Cv& s,Spot b,int sx,int sy,uint16_t bg,uint16_t to,float p){ const int w=d.width(),k=32-(int)(p*32+.5f); const uint16_t f=__builtin_bswap16(bg),t=__builtin_bswap16(to); auto ch=[&](int a,int sh,int m){ const int v=(t>>sh&m)+((((a>>sh&m)-(f>>sh&m))*k+16)>>5); return (v<0?0:v>m?m:v)<<sh; };
  for(int y=b.y;y<b.y+b.h;y++){ uint16_t* o=pix(d)+y*w+b.x; const uint16_t* i=pix(s)+(y+sy)*w+b.x+sx; for(int n=b.w;n-->0;i++,o++){ const uint16_t a=__builtin_bswap16(*i); *o=*i==bg?to:__builtin_bswap16(ch(a,11,31)|ch(a,5,63)|ch(a,0,31)); } } }
static void blend(Cv& d,Cv& a,Cv& b,Spot q,float p){ const int w=d.width(),k=(int)(p*32+.5f); for(int y=q.y;y<q.y+q.h;y++){ uint16_t* o=pix(d)+y*w+q.x; const uint16_t *i=pix(a)+y*w+q.x,*j=pix(b)+y*w+q.x; for(int n=q.w;n-->0;) *o++=mix5(*i++,*j++,k); } }
// Zet een masker (8 bits per punt) in kleur col op het doek, z keer zo groot. Elk punt is het gemiddelde van wat eronder valt, net als in Tz(); eerst per rij en dan per kolom, want dat scheelt veel rekenwerk.
static void stamp(Cv& c,const uint8_t* p,int stride,int sw,int sh,float x,float y,float z,uint32_t col,float a=1){ if(z<=.02f||a<=.02f) return; const int W_=c.width(),H_=c.height(); const uint16_t v=c5(col); static uint32_t row[200]; const bool one=z>.995f; if(one){ z=1; x=roundf(x); y=roundf(y); }
  const float q=1/z; const int x0=std::max(0,(int)floorf(x)),x1=std::min(W_,(int)ceilf(x+sw*z)),y0=std::max(0,(int)floorf(y)),y1=std::min(H_,(int)ceilf(y+sh*z)); const uint32_t amp=(uint32_t)(a*256);
  for(int j=y0;j<y1;j++){ const int f=std::max(0,(int)((j-y)*q*256)),e=std::min(sh*256,(int)((j+1-y)*q*256)); if(e<=f) continue; memset(row,0,sizeof row); bool any=false;
    for(int r=f>>8;r<<8<e;r++){ const int h=std::min(e,(r+1)<<8)-std::max(f,r<<8); const uint8_t* s=p+r*stride; for(int i=0;i<sw;i++) if(s[i]){ row[i]+=s[i]*h; any=true; } } if(!any) continue;
    uint16_t* o=pix(c)+j*W_+x0; for(int i=x0;i<x1;i++,o++){ uint32_t m; if(one) m=row[i-(int)x]>>8; else { const int g=std::max(0,(int)((i-x)*q*256)),u=std::min(sw*256,(int)((i+1-x)*q*256)); uint64_t t=0; for(int s=g>>8;s<<8<u;s++) t+=(uint64_t)row[s]*(std::min(u,(s+1)<<8)-std::max(g,s<<8)); m=(uint32_t)((float)t*z*z/65536); }
      if(m>3) *o=mix5(*o,v,(std::min<uint32_t>(m,255)*amp/256*32+127)/255); } } }
static float ease(float x){ if(x<=0) return 0; if(x>=1) return 1; float a=0,b=1,t=.5f; for(int i=0;i<16;i++){ t=(a+b)/2; const float q=1-t; if(.75f*q*q*t+.3f*q*t*t+t*t*t<x) a=t; else b=t; } const float q=1-t; return .3f*q*q*t+3*q*t*t+t*t*t; }   // vlot weg, zacht aankomen
static float un(float y){ float a=0,b=1; for(int i=0;i<14;i++) (ease((a+b)/2)<y?a:b)=(a+b)/2; return (a+b)/2; }   // en terug
static float lerp_(float a,float b,float p){ return a+(b-a)*p; }
static float ramp(float a,float b,float t){ return t<=a?0:t>=b?1:(t-a)/(b-a); }

// ---- Het menu rolt -----------------------------------------------------------
// Naam en icoon van een menu-item als masker, in PSRAM. Vier is genoeg: er zijn er nooit meer in beeld.
enum { MW=136, MN=44, MB=34, MO=4, MI_=70+2*MO };          // breedte, hoogte van de naam, zijn grondlijn, het icoon eronder met een rand, want sommige steken uit
struct Mask { int key=-1; uint32_t used; int w,mid; float small; Cv c; const uint8_t* p() const { return (const uint8_t*)c.getBuffer(); } };   // mid: grondlijn van de naam in rust, small: zo klein wordt hij als buur
static Mask* mask(Cv& c,int item){ static Mask m[4]; static uint32_t n; const bool tall=c.height()>c.width(); const int key=item|gLang<<8|tall<<12; Mask* o=m; for(auto& q:m){ if(q.key==key){ q.used=++n; return &q; } if(q.used<o->used) o=&q; }
  Cv& g=o->c; if(!g.getBuffer()){ g.setColorDepth(lgfx::grayscale_8bit); g.setPsram(true); if(!g.createSprite(MW,MN+MI_)) return nullptr; } const char* s=menuName(item); const int max=tall?125:118; Fnt& f=fit(c,s,max,{&M36,&F25,&F20});
  o->key=key; o->used=++n; o->mid=W(c,s,M36)<=max?79:77; o->w=std::min(W(c,s,f),(int)MW-4); o->small=std::min(1.f,(float)W(c,s,F20)/o->w); g.fillScreen(0); T(g,2,MB,s,f,0xFFFFFF); I(g,MO,MN+MO,(Ico)MENU_ICO[item],IC70,0xFFFFFF); return o; }
static void stampIco(Cv& c,const Mask* m,float x,float y,float z,uint32_t k,float a=1){ stamp(c,m->p()+MN*MW,MW,MI_,MI_,x-MO*z,y-MO*z,z,k,a); }
static int menuDot(const Ui& u,int item){ int n=0; for(int i=0;i<item;i++) if(!(u.hide>>i&1)) n++; return n; }
static bool menuRoll(Cv& c,Ui& u,float r){               // r items voor u.menu: -1 is het vorige, 0 is er
  const bool tall=c.height()>c.width(); const int a=(int)floorf(r); const float f=r-a; auto it=[&](int j){ int i=u.menu; for(;j<0;j++) i=menuStep(u.hide,i,-1); for(;j>0;j--) i=menuStep(u.hide,i,1); return i; };
  const int i0=it(a),i1=it(a+1); const uint32_t bg=mix(menuCol(i0),menuCol(i1),(int)(f*100)),k=on(bg); c.fillScreen(K(c,bg));
  for(int j=a-1;j<=a+2;j++){ Mask* m=mask(c,it(j)); if(!m) return false; const float s=j-r,e=std::min(fabsf(s),1.f),z=lerp_(1,m->small,e); const uint32_t col=mix(bg,k,(int)(100-32*e)); 
    if(!tall){ const float mid=m->mid,y=s<0?mid+(mid-30)*s:mid+(121-mid)*s; stamp(c,m->p(),MW,MW,MN,118-2*z,y-MB*z,z,col); if(fabsf(s)<1.2f) stampIco(c,m,42,32+s*112,1,k); continue; }
    auto name=[&](float y,float z,float al){ stamp(c,m->p(),MW,MW,MN,PC-(m->w/2.f+2)*z,y-MB*z,z,col,al); };   // staand zit het icoon tussen de namen in: de oude naam vervaagt en komt erboven terug
    if(s>=0) name(s<1?lerp_(184,222,s):222+(s-1)*40,z,s<1?1:2-s); else if(s>-.5f) name(184+s*50,z,1+2*s); else name(s>-1?59+(1+s)*36:59+(s+1)*40,m->small,s>-1?-1-2*s:2+s);
    if(fabsf(s)<1.2f) stampIco(c,m,32+s*(int)PW,79,1,k); }
  menuBar(c,u,bg); u.dotFrom=menuDot(u,i0); u.glide=1+(int)(f*98); const bool was=u.rev; u.rev=false; int at; const int n=uiDots(S_MENU,u,at); dots(c,u,n,menuDot(u,i1)); u.glide=0; u.rev=was; return true; }   // van i0 naar i1 is altijd vooruit; terugrollen speelt dat achterstevoren af

// ---- Wat er veranderd is -----------------------------------------------------
enum : uint8_t { MV_NONE, MV_FOLD, MV_COVER, MV_SIDE, MV_PAGE, MV_PILL, MV_OPEN, MV_FADE, MV_TURN, MV_PICK };   // tegel vouwt open tot app, scherm schuift eroverheen, opzij, pagina omhoog, keuze glijdt, knop vouwt open tot code, overvloeien, scherm draait, stand gekozen
struct Seen { Screen s; int cur; uint8_t face,theme,font,lang,mode,rot; int w; char val[28]; };   // cur: wat er gekozen is, mode: in welke stand het scherm staat
static Seen seenNow(Cv& c,Screen s,const Ui& u){ Seen n={s,0,u.face,u.theme,u.font,gLang,0,u.rot,(int)c.width(),""};
  switch(s){ case S_MENU: n.cur=u.menu; break; case S_SETTINGS: n.cur=u.setSel; if(setCount(n.cur)) n.mode=u.setAt[n.cur]; else snprintf(n.val,sizeof n.val,"%s",setNow(u,n.cur)); break; case S_WEB: n.cur=u.webFor; n.mode=u.webState; snprintf(n.val,sizeof n.val,"%d%s",u.webLast,u.webState==WEB_SAVED?setNow(u,u.webLast):""); break; case S_WIFI: case S_BLE: case S_WDETAIL: n.cur=u.sel; n.mode=u.busy; break; case S_CHAN: n.mode=u.busy; break; case S_TRACK: n.mode=u.busy|u.trackFound<<1; break;
    case S_GUARD: n.mode=u.guardAlert; break; case S_REMOTE: n.cur=u.fn; break; case S_LEARN: n.cur=u.learnFn; break; case S_GTV: n.cur=u.gfn; n.mode=u.gtvState; break; case S_CAST: n.cur=u.castState==CS_LIST?u.castSel:u.castFn; n.mode=u.castState; break;
    case S_POMO: n.cur=u.pomoSel; break; case S_COUNT: n.cur=u.cntSel; break; case S_DICE: n.cur=u.dice; break; case S_WEATHER: n.cur=u.wxPage; n.mode=u.wxState; break; case S_PAIR: n.mode=u.pairState; break; case S_NETS: n.cur=u.savedSel; n.mode=u.savedCount; break; case S_MEMO: n.mode=u.memoHas; break; default: break; } return n; }
static bool railed(Screen s,const Ui& u){ return s!=S_FACE&&s!=S_MENU&&s!=S_MSG&&s!=S_ALARM&&s!=S_BOOT&&!(s==S_TRACK&&u.trackFound); }   // heeft het scherm de balk met icoon en tijd?
static int level(Screen s){ return s==S_FACE?0:s==S_MENU?1:s==S_MSG||s==S_WEB?3:s==S_ALARM?4:2; }   // de klok ligt onderop
static bool under(Screen a,Screen b){ return (a==S_WIFI&&b==S_WDETAIL)||(a==S_REMOTE&&b==S_LEARN)||(a==S_SETTINGS&&(b==S_PAIR||b==S_NETS))||(a==S_NETS&&(b==S_FORGET||b==S_WEB||b==S_PAIR))||(a==S_WEATHER&&(b==S_WEB||b==S_PAIR))||(a==S_WEB&&b==S_PAIR); }   // b hoort bij a
// Het vak van keuze i. page: op welke pagina het staat; een vak op een andere pagina is niet te bereiken met glijden. Dezelfde maten als in de schermen zelf.
static bool castSpot(bool tall,int i,Spot& b){ b=!tall?Spot{44+i*38,86,36,42,5}:i<3?Spot{PX+i*41,164,37,35,6}:Spot{PX+(i-3)*61,202,58,35,6}; return true; }
static bool choice(Screen s,const Ui& u,bool tall,int i,Spot& b,int& page){ page=0; auto grid=[&](int per,int cols,Spot o,int dx,int dy){ page=i/per; i%=per; b={o.x+i%cols*dx,o.y+i/cols*dy,o.w,o.h,o.r}; return true; };
  switch(s){ case S_WIFI: case S_BLE: case S_NETS: return tall?grid(5,1,{0,HD,PW,42,0},0,42):grid(3,1,{36,0,204,45,0},0,45);
    case S_REMOTE: return tall?grid(6,2,{PX,61,58,57,7},61,60):grid(6,3,{44,31,61,48,6},64,51); case S_GTV: return u.gtvState==2&&(tall?grid(12,3,{PX,61,37,42,6},41,45):grid(12,4,{44,30,45,32,5},48,35));
    case S_CAST: if(u.castState==CS_LIST) return tall?grid(5,1,{PX,62,PT,32,6},0,35):grid(3,1,{44,32,188,31,5},0,34); return u.castState==CS_ON&&castSpot(tall,i%CAST_FN,b);
    case S_POMO: return tall?grid(3,1,{PX,147,PT,28,6},0,31):grid(3,3,{45,96,61,30,6},63,0); case S_COUNT: return tall?grid(4,2,{PX,150,58,40,6},61,45):grid(4,4,{44,96,46,30,6},48,0); case S_DICE: return tall?grid(4,2,{PX,190,58,22,5},61,25):grid(4,4,{43,106,46,24,5},49,0); default: return false; } }

// ---- De bewegingen zelf --------------------------------------------------------
static Cv mvBuf[2]; static Cv *mvA=&mvBuf[0],*mvB=&mvBuf[1];   // het oude en het nieuwe beeld, in PSRAM
static struct { uint8_t kind; bool fwd; uint32_t t0; int ms; Screen from,to; float x,y,x0,y0; Spot a,b; } mv; static float roll; static int turn_,turnW; static Seen seen_;   // fwd: heen of terug
static bool mvReady(Cv& c){ for(auto& m:mvBuf) if(!m.getBuffer()||m.width()!=c.width()){ m.deleteSprite(); m.setColorDepth(16); m.setPsram(true); if(!m.createSprite(c.width(),c.height())) return false; } return true; }
static void keep(Cv& d,Cv& s){ memcpy(d.getBuffer(),s.getBuffer(),s.width()*s.height()*2); }
static Spot rest(Cv& c,bool rail){ const int w=c.width(),h=c.height(); return !rail?Spot{0,0,w,h}:h>w?Spot{0,HD,w,h-HD}:Spot{36,0,w-36,h}; }   // alles naast de balk

// ---- Instellingen: een stand kiezen ----------------------------------------------
// Kopieert van laag s wat onder een vak met ronde hoeken ligt, met zachte randen: zo wisselt een woord precies op de rand van kleur. dy: s ligt zoveel lager dan c.
static void inlay(Cv& c,Cv& s,float fx,float fy,float fw,float fh,float r,int dy){ const int w=c.width(),x0=std::max(clip_.x,(int)floorf(fx)),x1=std::min(clip_.x+clip_.w,(int)ceilf(fx+fw)),y0=std::max(clip_.y,(int)floorf(fy)),y1=std::min(clip_.y+clip_.h,(int)ceilf(fy+fh)); if(x1<=x0) return; r=std::min(r,std::min(fw,fh)/2); const int in=(int)ceilf(r)+1;
  for(int y=y0;y<y1;y++){ uint16_t* o=pix(c)+y*w; const uint16_t* i=pix(s)+(y+dy)*w; const float py=y+.5f,ey=fmaxf(fy+r-py,py-(fy+fh-r)); const int m0=std::min(x1,std::max(x0,(int)floorf(fx)+in)),m1=std::max(m0,std::min(x1,(int)ceilf(fx+fw)-in));
    auto edge=[&](int a,int b){ for(int x=a;x<b;x++){ const float px=x+.5f,ex=fmaxf(fx+r-px,px-(fx+fw-r)),d=ex>0&&ey>0?sqrtf(ex*ex+ey*ey):fmaxf(ex,ey),v=r-d+.5f; if(v>0) o[x]=v>=1?i[x]:mix5(o[x],i[x],(int)(v*32+.5f)); } };
    if(r-ey+.5f>=1){ edge(x0,m0); memcpy(o+m0,i+m0,(m1-m0)*2); edge(m1,x1); } else edge(x0,x1); } }
// De standen staan stil en de vulling gaat erheen. Daarvoor staat het vak met standen twee keer klaar: gewoon in mvA, en in de kleuren van de vulling in mvB. Een rij verder schuift alles een rij op, met de vulling al op zijn plek.
// row: zoveel rijen moet hij nog; x en y: de vulling ten opzichte van waar hij hoort; out: liggend naar een andere rij gaat hij rechts eruit en links erin, zoals je leest.
static struct { bool on; Grid g; int top,extra,from; float row,x,y,out; uint32_t last; } pk; static int rk[2]={-1,-1};   // rk: welke instelling er in mvA en mvB staat, zie setRoll()
static void setLayer(Cv& m,const Ui& u,bool lit){ m.fillScreen(K(m,lit?FILL:BG)); opts(m,u,u.setSel,pk.g,pk.top-pk.extra,pk.g.vis+pk.extra,0,lit,-1); }
static void pickDraw(Cv& c,Ui& u){ const Grid& g=pk.g; const bool tall=c.height()>c.width(); const int w=c.width(),W_=g.cols*(g.w+4)-4,H=g.H(),off=(int)lroundf((pk.extra-pk.row)*g.p); const uint16_t bg=c5(BG);
  for(int y=0;y<H;y++){ const int sy=y+off,ri=sy/g.p,at=ri*g.p-off,over=std::max(0,std::max(-at,at-(g.vis-1)*g.p)); uint16_t* o=pix(c)+(g.y+y)*w+g.x; const uint16_t* i=pix(*mvA)+sy*w+g.x; if(!over){ memcpy(o,i,W_*2); continue; } const int k=std::max(0,32-over*38/g.p); for(int n=W_;n--;i++) *o++=mix5(bg,*i,k); }   // een rij die weggaat of komt, vervaagt aan de rand
  clip_={g.x,g.y,W_,H}; const int k=g.at%g.cols; const float x=g.X(k)+pk.x,y=g.y+(g.at/g.cols-(g.roll?g.at/g.cols-(tall?1:0):0)+pk.row)*g.p+pk.y; const int dy=off-g.y;
  if(pk.out>0){ const float in=g.w*(1-pk.out),out=g.w-in; if(out>2.5f) inlay(c,*mvB,g.X(pk.from%g.cols)+in,g.y+pk.from/g.cols*g.p,out,g.h,6,dy); inlay(c,*mvB,x,y,in,g.h,6,dy); } else inlay(c,*mvB,x,y,g.w,g.h,6,dy);
  if(u.glide) setBar(c,u); }
static void pickTo(Cv& c,const Ui& u,int from,uint32_t t){ const bool go=pk.on; const float fx=go?pk.g.X(pk.g.at%pk.g.cols)+pk.x:0,fy=go?pk.y+(pk.g.roll?0:pk.g.at/pk.g.cols*pk.g.p):0,row=go?pk.row:0; const Grid g=pk.g=gridOf(c,u,u.setSel); const int a=setIdx(u.setSel,from),r0=a/g.cols,r1=g.at/g.cols,d=(r1-r0+g.all)%g.all;
  pk.from=a; pk.top=g.top(); pk.x=pk.y=pk.out=0; pk.row=0; if(g.roll&&d){ pk.row=std::min(row+d,g.cols>1?1.f:2.f); } else { pk.row=g.roll?row:0; if(g.cols>1&&d) pk.out=1; else { pk.x=(go?fx:g.X(a%g.cols))-g.X(g.at%g.cols); if(!g.roll) pk.y=(go?fy:r0*g.p)-r1*g.p; } }
  pk.extra=(int)ceilf(pk.row); setLayer(*mvA,u,false); setLayer(*mvB,u,true); rk[0]=rk[1]=-1; pk.on=true; pk.last=t-16; }
static bool pickStep(uint32_t t){ const float q=expf(-(float)(t-pk.last)/62); pk.last=t; pk.x*=q; pk.y*=q; pk.row*=q; pk.out*=q; if(fabsf(pk.x)<.35f&&fabsf(pk.y)<.35f&&pk.row<.012f&&pk.out<.012f) pk.on=false; return pk.on; }

// ---- Instellingen: naar de volgende -----------------------------------------------
// Alles schuift een vaste afstand op, en onderweg groeit de naam van de regel onderaan tot kop. Standen en lijn van de twee instellingen in beeld staan klaar in mvA en mvB; alleen de namen veranderen van maat, dus die komen uit maskers.
enum { NW=192, NH=36, NB=26 };                            // masker van een naam: breedte, hoogte en grondlijn
struct NameMask { int key=-1; uint32_t used=0; int w,mid; float small; Cv c; };
static NameMask* nameMask(Cv& c,int set){ static NameMask m[4]; static uint32_t n; const bool tall=c.height()>c.width(); const int key=set|gLang<<8|tall<<12; NameMask* o=m; for(auto& q:m){ if(q.key==key){ q.used=++n; return &q; } if(q.used<o->used) o=&q; }
  Cv& g=o->c; if(!g.getBuffer()){ g.setColorDepth(lgfx::grayscale_8bit); g.setPsram(true); if(!g.createSprite(NW,NH)) return nullptr; } const char* s=SET_NAMES[set]; const int max=setBox(tall).w; Fnt& f=fit(c,s,max,{&F25,&F20,&F18,&F16});
  o->key=key; o->used=++n; o->mid=mid(f); o->w=W(c,s,f); o->small=std::min(1.f,(float)W(c,s,fit(c,s,max,{&F18,&F16}))/o->w); g.fillScreen(0); T(g,2,NB,s,f,0xFFFFFF); return o; }
static bool setRoll(Cv& c,Ui& u,float r){                 // r instellingen voor de gekozen: -1 is de vorige, 0 is er
  const bool tall=c.height()>c.width(); const SetBox b=setBox(tall); const int a=(int)floorf(r); auto it=[&](int j){ int i=u.setSel; for(;j<0;j++) i=setStep(i,-1,u.autoRot); for(;j>0;j--) i=setStep(i,1,u.autoRot); return i; };
  const int i0=it(a),i1=it(a+1),was=u.setSel; if(rk[1]==i0||rk[0]==i1){ std::swap(mvA,mvB); std::swap(rk[0],rk[1]); } for(int k=0;k<2;k++){ const int i=k?i1:i0; if(rk[k]==i) continue; u.setSel=i; plain(c,S_SETTINGS,u); keep(k?*mvB:*mvA,c); rk[k]=i; } u.setSel=was;
  const int x0=tall?0:36,w=c.width()-x0,h=c.height(),top=b.name+17; R(c,x0,0,w,h,BG); for(int k=0;k<2;k++){ const int dy=(int)lroundf((a+k-r)*b.pitch),y0=std::max(0,top+dy),y1=std::min(h,b.line+1+dy); if(y1<=y0) continue; clip_={x0,y0,w,y1-y0}; put(c,k?*mvB:*mvA,0,dy); }
  for(int j=a;j<=a+2;j++){ const float s=j-r,e=std::min(std::max(s,0.f),1.f); const float cy=b.name+s*b.pitch; if(cy>h+12||cy<-14) continue; NameMask* m=nameMask(c,it(j)); if(!m) return false; const float z=lerp_(1,m->small,e); stamp(c,(const uint8_t*)m->c.getBuffer(),NW,m->w+6,NH,b.al==L?b.at-2*z:b.at-(m->w/2.f+2)*z,cy-(NB-m->mid)*z,z,mix(FG,MUT,(int)(e*100))); }
  clip_=tall?Spot{0,0,w,HD}:Spot{0,0,36,h}; put(c,*mvB,0,0); return true; }   // de balk als laatste: staand gaan de namen eronderdoor

// ---- Van scherm naar scherm --------------------------------------------------------
// De tegel van het menu heeft dezelfde kleur als de balk van zijn app. Dus vouwt hij zich op tot die balk, met het icoon mee, en komt de app erachter vandaan. p: 0 = menu, 1 = app. De tijd staat stil.
static void fold(Cv& c,const Ui& u,Cv& menu,Cv& app,Screen s,float p){ const bool tall=c.height()>c.width(),rail=railed(s,u); const int W_=c.width(),H_=c.height(),len=tall?H_:W_,edge=(int)lroundf(lerp_(len,rail?tall?HD:36:0,p)),push=(int)lroundf((1-p)*30),slide=(int)(p*46);
  const uint32_t tile=at5(menu,W_-1,H_-1),bar=rail?at5(app,1,tall?HD-2:H_-1):tile,col=mix(tile,bar,(int)(p*100)),k=on(col); const uint16_t back=pix(menu)[W_*H_-1],edgy=pix(menu)[W_+1],now=c5(col),tint=c5(rail?mix(at5(menu,1,1),bar,(int)(p*100)):at5(menu,1,1));   /* tegel en balk van het menu, en de balk van de app */
  clip_=tall?Spot{0,edge,W_,H_-edge}:Spot{edge,0,W_-edge,H_}; put(c,app,tall?0:push,tall?push:0);
  if(tall) R(c,0,0,W_,edge,col); else R(c,0,0,edge,H_,col); const float f=ramp(0,.5f,p);
  if(f<1){ auto names=[&](int from,int to){ const int a=std::max(from-slide,tall?HD:36),b=std::min(to-slide,edge); if(b>a) veil(c,menu,tall?Spot{0,a,W_,b-a}:Spot{a,0,b-a,H_},tall?0:slide,tall?slide:0,back,now,f); }; if(tall){ names(HD,78); names(150,H_); } else names(114,W_); }
  const Spot ico=tall?Spot{0,0,88,std::min((int)HD,edge)}:Spot{0,0,std::min(36,edge),90},clock=tall?Spot{88,0,W_-88,std::min((int)HD,edge)}:Spot{0,90,std::min(36,edge),H_-90}; veil(c,menu,ico,0,0,edgy,tint,f); if(rail) blend(c,menu,app,clock,p); else veil(c,menu,clock,0,0,edgy,edgy,0);
  if(Mask* m=mask(c,u.menu)){ const float z=rail?lerp_(1,.4f,p):1; if(rail) stampIco(c,m,tall?lerp_(32,5,p):lerp_(42,4,p),tall?lerp_(79,1,p):lerp_(32,7,p),z,k); else stampIco(c,m,tall?32:42-slide,tall?79-slide:32,1,k,1-f); }
  if(rail&&p>.985f) blend(c,c,app,ico,ramp(.985f,1,p)); }   // pas als beide iconen op elkaar liggen, anders zie je er even twee
static void cover(Cv& c,Cv& low,Cv& top,float p,bool still){ const int w=c.width(),h=c.height(),y=(int)lroundf(h*(1-p)); if(still){ keep(c,low); clip_={0,y,w,h-y}; put(c,top,0,0); return; } clip_={0,0,w,y}; put(c,low,0,-(int)(p*h/4),(int)(p*19)); clip_={0,0,w,h}; put(c,top,0,y); }   // top schuift van onderen over low, dat wijkt en donker wordt. still: beide staan stil, alleen de rand ertussen beweegt
static void unveil(Cv& c,Cv& a,Cv& b,bool flip,float p){ const int w=c.width(),h=c.height(); keep(c,a); if(h>w){ const int n=(int)lroundf(w*p); clip_={flip?0:w-n,0,n,h}; } else { const int n=(int)lroundf(h*p); clip_={0,flip?h-n:0,w,n}; } put(c,b,0,0); }   // de volgende wijzerplaat komt vrij vanaf de kant van KEY2; ook hier staan beide stil. flip: een halve slag gedraaid, dan zit KEY2 links of onder, zie gS in guide.h
static void side(Cv& c,Cv& a,Cv& b,Spot q,int gap,bool fwd,float p){ const int n=q.w+gap,d=(int)lroundf(n*p); keep(c,b); if(gap) R(c,q.x,q.y,q.w,q.h,0); slip(c,a,q,fwd?-d:d,0); slip(c,b,q,fwd?n-d:d-n,0); }
static void pages(Cv& c,Cv& a,Cv& b,Spot q,bool fwd,float p){ const int d=(int)lroundf(q.h*p); keep(c,b); slip(c,a,q,0,fwd?-d:d); slip(c,b,q,0,fwd?q.h-d:d-q.h); }
// De markering glijdt van vak a naar vak b. In het oude beeld is b nog gewoon en a gekozen, in het nieuwe andersom: samen is daar alles uit te halen. Ertussen is hij effen.
static bool within(const Spot& b,int x,int y,int in){ if(x<b.x||y<b.y||x>=b.x+b.w||y>=b.y+b.h) return false; if(!b.r) return true; const int r=b.r*2,X=2*(x-b.x)+1,Y=2*(y-b.y)+1,dx=std::max(std::max(r-X,X-(2*b.w-r)),0),dy=std::max(std::max(r-Y,Y-(2*b.h-r)),0); return dx*dx+dy*dy<=(r-in)*(r-in); }
static void pill(Cv& c,Cv& a,Cv& b,float p){ mv.x=lerp_(mv.x0,mv.b.x,p); mv.y=lerp_(mv.y0,mv.b.y,p); const Spot m={(int)lroundf(mv.x),(int)lroundf(mv.y),mv.b.w,mv.b.h,mv.b.r}; const int w=c.width(); keep(c,b); clip_=mv.b; put(c,a,0,0); const uint16_t v=pix(b)[(mv.b.y+2)*w+mv.b.x+mv.b.w/2];
  for(int y=std::max(0,m.y);y<m.y+m.h&&y<c.height();y++) for(int x=std::max(0,m.x);x<m.x+m.w&&x<w;x++) if(within(m,x,y,0)){ const int i=y*w+x; pix(c)[i]=within(mv.b,x,y,4)?pix(b)[i]:within(mv.a,x,y,4)?pix(a)[i]:v; } }
// De knop van een instelling vouwt open tot het witte vlak met de code, en weer dicht. p: 0 = knop, 1 = code. De tekst eromheen wisselt terwijl het vlak onderweg is, de code zelf komt pas als er plek voor is.
static void unfold(Cv& c,Cv& a,Cv& b,float p){ const bool tall=c.height()>c.width(); const Spot k=setPill(tall),q=webCard(tall),all=rest(c,true),side=tall?Spot{0,q.y+q.h,c.width(),c.height()-q.y-q.h,0}:Spot{q.x+q.w,0,c.width()-q.x-q.w,c.height(),0}; const uint16_t bg=c5(BG); keep(c,b);
  if(p<.4f){ veil(c,a,all,0,0,bg,bg,p/.4f); R(c,k.x,k.y,k.w,k.h,BG); } else { R(c,all.x,all.y,all.w,all.h,BG); if(p>.6f) veil(c,b,side,0,0,bg,bg,1-(p-.6f)/.4f); }
  const int x=(int)lroundf(lerp_(k.x,q.x,p)),y=(int)lroundf(lerp_(k.y,q.y,p)),x1=(int)lroundf(lerp_(k.x+k.w,q.x+q.w,p)),y1=(int)lroundf(lerp_(k.y+k.h,q.y+q.h,p)); c.fillSmoothRoundRect(x,y,x1-x,y1-y,(int)lroundf(lerp_(k.r,1,p)),K(c,mix(at5(a,k.x+k.w/2,k.y+2),0xFFFFFF,(int)(ramp(.2f,.8f,p)*100)))); if(p>.75f) blend(c,c,b,{x,y,x1-x,y1-y,0},ramp(.75f,1,p)); else if(p<.2f){ const int e=tall?3:14; blend(c,c,a,{k.x+e,k.y+8,k.w-2*e,k.h-16,0},1-p/.2f); } }

// Het scherm is een kwartslag of een halve slag gedraaid. Het oude beeld begint waar het op het glas stond en draait naar de nieuwe stand. Onderweg krijgt het de vorm van het nieuwe en vloeit het daarin over, zoals op een telefoon.
// a: het oude beeld, aw punten breed; turn: kwartslagen tegen de klok in, waarmee het nog scheef staat.
// Elk beeld zijn alle punten opnieuw nodig. Daarom per rij eerst uitrekenen welk stuk binnen het beeld valt, en daarbinnen alleen nog optellen: geen grenzen, geen vermenigvuldigen met een schaal. Vertaald voor snelheid, niet voor grootte.
#pragma GCC push_options
#pragma GCC optimize("O2")
static void spinRow(uint16_t* o,int n,const uint16_t* a,int aw,int au,int av,int adu,int adv,const uint16_t* b,int bw,int bu,int bv,int bdu,int bdv,uint32_t k){   // k: 0 is a, 32 is b
  if(!k){ for(;n--;au+=adu,av+=adv) *o++=a[(av>>16)*aw+(au>>16)]; return; }
  if(k>=32){ for(;n--;bu+=bdu,bv+=bdv) *o++=b[(bv>>16)*bw+(bu>>16)]; return; }
  for(;n--;au+=adu,av+=adv,bu+=bdu,bv+=bdv){ const uint32_t M=0x07E0F81F; uint32_t p=a[(av>>16)*aw+(au>>16)],q=b[(bv>>16)*bw+(bu>>16)]; if(p==q){ *o++=p; continue; }   // zelfde rekenwerk als mix5()
    p=(p>>8|p<<8)&0xFFFF; q=(q>>8|q<<8)&0xFFFF; p=(p|p<<16)&M; q=(q|q<<16)&M; p=(p*(32-k)+q*k+0x02008010)>>5&M; p=(p|p>>16)&0xFFFF; *o++=p>>8|p<<8; } }
#pragma GCC pop_options
static void spin(Cv& c,Cv& a,int aw,Cv& b,int turn,float p){ const int w=c.width(),h=c.height(),ah=w*h/aw; const float g=-turn*(1-p)*(float)M_PI/2,co=cosf(g),si=sinf(g),fw=lerp_(aw,w,p),fh=lerp_(ah,h,p); const uint32_t k=(uint32_t)(ramp(.15f,.65f,p)*32+.5f);
  struct Tex { float su,sv; int du,dv,u,v,mu,mv; } t[2]={{aw/fw,ah/fh,0,0,0,0,aw<<16,ah<<16},{w/fw,h/fh,0,0,0,0,w<<16,h<<16}}; for(auto& q:t){ q.du=(int)(co*q.su*65536); q.dv=(int)(-si*q.sv*65536); }
  for(int y=0;y<h;y++){ uint16_t* o=pix(c)+y*w; const float X=.5f-w/2.f,Y=y+.5f-h/2.f,qx=X*co+Y*si+fw/2,qy=Y*co-X*si+fh/2; float lo=0,hi=w-1;
    auto cut=[&](float at,float d,float max){ if(fabsf(d)<1e-5f){ if(at<0||at>=max) hi=-1; return; } const float e=-at/d,f=(max-at)/d; lo=std::max(lo,std::min(e,f)); hi=std::min(hi,std::max(e,f)); }; cut(qx,co,fw); cut(qy,-si,fh);
    int x0=(int)ceilf(lo),x1=(int)floorf(hi); for(auto& q:t){ q.u=(int)(qx*q.su*65536); q.v=(int)(qy*q.sv*65536); }
    auto in=[&](int x){ for(auto& q:t){ const int u=q.u+x*q.du,v=q.v+x*q.dv; if(u<0||v<0||u>=q.mu||v>=q.mv) return false; } return true; }; while(x0<=x1&&!in(x0)) x0++; while(x0<=x1&&!in(x1)) x1--;   // afronding: de uiteinden kloppen, dus alles ertussen ook
    if(x0>x1){ memset(o,0,w*2); continue; } memset(o,0,x0*2); memset(o+x1+1,0,(w-1-x1)*2); const Tex &m=t[0],&n=t[1];
    spinRow(o+x0,x1-x0+1,pix(a),aw,m.u+x0*m.du,m.v+x0*m.dv,m.du,m.dv,pix(b),w,n.u+x0*n.du,n.v+x0*n.dv,n.du,n.dv,k); if(x0) o[x0]=dim5(o[x0],16); if(x1<w-1) o[x1]=dim5(o[x1],16); } }   // de rand iets zachter

static uint8_t change(Cv& c,const Seen& o,const Seen& n,const Ui& u,bool& fwd){ const bool tall=c.height()>c.width(); fwd=true;
  if(n.theme==THEME_OLD&&n.s!=S_BOOT){ if(o.s==S_PAIR&&n.s==S_LINK) return MV_NONE; return o.s!=n.s||o.cur!=n.cur||o.face!=n.face||o.theme!=n.theme||o.lang!=n.lang||o.mode!=n.mode||strcmp(o.val,n.val)?MV_FADE:MV_NONE; }   // Oldschool: een oud glas schuift niet, het wordt alleen traag donker
  if(o.s==S_PAIR&&n.s==S_LINK) return MV_NONE;   // hetzelfde beeld
  if((o.s==S_WEB||n.s==S_WEB)&&(o.s==S_WEB||o.s==S_SETTINGS)&&(n.s==S_WEB||n.s==S_SETTINGS)&&o.theme==n.theme&&o.lang==n.lang){ if(n.s==S_SETTINGS&&o.cur!=n.cur) return MV_PAGE; const bool a=o.s==S_WEB&&o.mode==WEB_CODE,b=n.s==S_WEB&&n.mode==WEB_CODE; if(a!=b){ fwd=b; return MV_OPEN; } return o.s==n.s&&o.mode==n.mode&&o.cur==n.cur&&!strcmp(o.val,n.val)?MV_NONE:MV_FADE; }   // van een instelling naar de telefoon en terug: alles houdt zijn plek
  if(o.s!=n.s){ if((o.s==S_MENU&&level(n.s)==2)||(n.s==S_MENU&&level(o.s)==2)){ fwd=o.s==S_MENU; return MV_FOLD; } if(under(o.s,n.s)) return MV_SIDE; if(under(n.s,o.s)){ fwd=false; return MV_SIDE; } if(o.s==S_MSG&&level(n.s)==2) return MV_FADE; fwd=level(n.s)>=level(o.s); return MV_COVER; }
  if(o.theme!=n.theme||o.lang!=n.lang||(n.s==S_FACE&&o.font!=n.font)) return MV_FADE; if(n.s==S_FACE){ fwd=!u.rev; return o.face!=n.face?MV_SIDE:MV_NONE; }
  if(n.s==S_SETTINGS){ if(o.cur!=n.cur){ const int d=u.rev?-1:1; int i=o.cur,k=0; do{ i=setStep(i,d,u.autoRot); k++; } while(i!=n.cur&&k<4); if(k>=4) return MV_FADE; if(!roll) rk[0]=rk[1]=-1; roll=std::min(std::max(roll-d*k,-2.6f),2.6f); return MV_NONE; } return o.mode!=n.mode?MV_PICK:strcmp(o.val,n.val)?MV_FADE:MV_NONE; }
  if(o.mode!=n.mode&&n.s!=S_WDETAIL) return MV_FADE;
  if(n.s==S_MENU){ if(o.cur!=n.cur){ const int d=u.rev?-1:1; int i=o.cur,k=0; do{ i=menuStep(u.hide,i,d); k++; } while(i!=n.cur&&k<4); if(k<4) roll=std::min(std::max(roll-d*k,-2.6f),2.6f); } return MV_NONE; }   // vaker drukken dan hij bijhoudt: dan slaat hij over
  if(o.cur!=n.cur){ Spot a,b; int p,q,at; if(choice(n.s,u,tall,o.cur,a,p)&&choice(n.s,u,tall,n.cur,b,q)&&p==q){ if(mv.kind!=MV_PILL){ mv.x=a.x; mv.y=a.y; } mv.a=a; mv.b=b; return MV_PILL; } fwd=!u.rev; return uiDots(n.s,u,at)>1?MV_PAGE:MV_NONE; }
  return o.mode!=n.mode?MV_FADE:MV_NONE; }
static void begin(Cv& c,Ui& u,uint8_t kind,bool fwd,const Seen& n,uint32_t t){ static const int MS[]={0,280,260,260,240,190,300,180}; const bool busy=mv.kind; int ms=u.theme==THEME_OLD?140:MS[kind]; rk[0]=rk[1]=-1; pk.on=false;
  if(busy&&mv.from!=mv.to&&n.s==seen_.s){ uiDraw(c,n.s,u); keep(*mvB,c); return; }   // het scherm is nog onderweg: alleen wat eraan komt verandert
  mv.fwd=fwd; if(!fwd&&kind!=MV_SIDE) ms-=50;   // terug mag vlotter
  if(busy&&mv.kind==kind&&(kind<=MV_SIDE||kind==MV_OPEN)&&n.s!=seen_.s&&n.s==mv.from&&seen_.s==mv.to){ std::swap(mvA,mvB); const float x=un(1-ease((t-mv.t0)/(float)mv.ms)); mv.t0=t-16-(uint32_t)(x*ms); }   // halverwege bedacht: dezelfde weg terug
  else { if(busy&&mv.kind==MV_PILL&&kind==MV_PILL) std::swap(mvA,mvB); else { if(seen_.s==S_MENU&&kind==MV_FOLD&&(busy||roll)) uiDraw(c,S_MENU,u); keep(*mvA,c); }
    if(kind==MV_PAGE||kind==MV_PILL) plain(c,n.s,u); else uiDraw(c,n.s,u); keep(*mvB,c); mv.t0=t-16; }   // -16: het eerste beeld laat al beweging zien
  mv.x0=mv.x; mv.y0=mv.y; mv.kind=kind; mv.ms=ms; mv.from=seen_.s; mv.to=n.s; roll=0; }

// Tekent scherm s. true: er beweegt nog iets, dus meteen weer aanroepen. on=false: niets beweegt.
bool uiShow(Cv& c,Screen s,Ui& u,uint32_t t,bool on){ enum { GLIDE=280 }; static uint32_t dotT,last; static int dotAt; const Seen n=seenNow(c,s,u); on=on&&mvReady(c); u.glide=0;
  int at; const int nd=uiDots(s,u,at); if(on&&s==seen_.s&&s!=S_MENU&&at!=dotAt&&nd>1){ dotT=t; u.dotFrom=dotAt; } if(nd<2||s!=seen_.s||t-dotT>=GLIDE) dotT=0; dotAt=at;   // de actieve stip is onderweg, zie dots()
  if(on&&seen_.w&&seen_.rot!=n.rot){ memcpy(pix(*mvA),pix(c),c.width()*c.height()*2); uiDraw(c,s,u); keep(*mvB,c); const int d=(n.rot-seen_.rot)&3; mv.kind=MV_TURN; mv.fwd=true; mv.t0=t-30; mv.ms=d==2?320:240; mv.from=mv.to=s; turn_=d==3?-1:d; turnW=seen_.w; roll=0; dotT=0; pk.on=false; rk[0]=rk[1]=-1; }   // op het doek staat nog het oude beeld, in de oude maten
  else if(!on||seen_.w!=n.w){ mv.kind=MV_NONE; roll=0; dotT=0; pk.on=false; } else { const float was=roll; bool fwd; const uint8_t kind=change(c,seen_,n,u,fwd); if(roll!=was||s!=S_SETTINGS) pk.on=false; if(kind==MV_PICK){ if(roll||mv.kind) uiDraw(c,s,u); roll=0; mv.kind=MV_NONE; pickTo(c,u,seen_.mode,t); } else if(kind) begin(c,u,kind,fwd,n,t); else if(s!=mv.to||(roll!=was&&mv.kind!=MV_FOLD)) mv.kind=MV_NONE; if(roll!=was) last=t-16; }
  seen_=n; if(u.theme==THEME_OLD) dotT=0; u.glide=dotT?1+(t-dotT)*99/GLIDE:0;
  if(mv.kind){ const float x=(t-mv.t0)/(float)mv.ms; if(x>=1) mv.kind=MV_NONE; else { last=t; const float p=ease(x); Cv &a=*mvA,&b=*mvB; const bool rail=railed(mv.from,u)&&railed(mv.to,u);
    switch(mv.kind){ case MV_FOLD: fold(c,u,mv.fwd?a:b,mv.fwd?b:a,mv.fwd?mv.to:mv.from,mv.fwd?p:1-p); break; case MV_COVER: cover(c,mv.fwd?a:b,mv.fwd?b:a,mv.fwd?p:1-p,u.keys==KEYS_GUIDE); break; case MV_SIDE: if(s==S_FACE&&u.keys==KEYS_GUIDE) unveil(c,a,b,u.rot==1||u.rot==2,p); else side(c,a,b,rest(c,rail),s==S_FACE?8:0,mv.fwd,p); break;
      case MV_PAGE: pages(c,a,b,rest(c,true),mv.fwd,p); break; case MV_PILL: pill(c,a,b,p); break; case MV_TURN: spin(c,a,turnW,b,turn_,p); break; case MV_OPEN: unfold(c,mv.fwd?a:b,mv.fwd?b:a,mv.fwd?p:1-p); break; default: blend(c,a,b,rest(c,false),p); }
    if(mv.kind==MV_PAGE||mv.kind==MV_PILL) dots(c,u,nd,at); return true; } }
  if(pk.on&&pickStep(t)){ pickDraw(c,u); if(u.glide) dots(c,u,nd,at); return true; }
  if(roll){ roll*=expf(-(float)(t-last)/62); last=t; if(fabsf(roll)<.012f) roll=0; else if(s==S_SETTINGS){ if(setRoll(c,u,roll)){ dots(c,u,nd,at); return true; } } else if(menuRoll(c,u,roll)) return true; roll=0; }
  uiDraw(c,s,u); return u.glide; }
