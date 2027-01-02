// StickDesk legt zijn eigen knoppen uit, in elke knoppenset. Hoort bij ui.cpp en wordt alleen daar ingevoegd.
// Een druk is een dicht label, vasthouden een open label dat volloopt. Wat elke knop doet staat per scherm op een plek, in view() in desk.cpp: de labels, het infoscherm en de actie zelf lezen dat allemaal.
// Ook hier geen hardware: de tijd komt mee en desk.cpp geeft de knoppen door, zodat alles op een pc na te spelen is.
#pragma once

GuideSaved guideKept; static View (*gView)(); static void (*gPlay)(int);
enum { G_SHOW=400, G_HOLD=900, G_LEN=12000, G_WAIT=600, G_AGAIN=3000, G_MAX=1, G_BACK=2 };   // korter dan G_SHOW is een druk, daarna zie je wat vasthouden doet. Een uitleg duurt G_LEN, met het label voor vasthouden na G_HOLD. Een druk haalt hem weg; na G_AGAIN zonder druk komt hij terug, hoogstens G_MAX keer per bezoek
enum { G_DONE=GUIDE_DONE, G_USE=40 };   // een label is geleerd na 8 s in beeld (elke 100 ms telt voor 1) of twee keer gebruiken; Terug pas na G_BACK keer teruggaan
static struct { int k; uint32_t t; bool dead,done,both; } gDn; static struct { int k; uint32_t t; } gLet; static Act gTap,gHold; static View gV; static const char* gBoth(bool open);   // gDn: de knop die nu omlaag is, gLet: de laatste die losgelaten is; gTap en gHold: wat hij deed toen hij omlaag ging, want dat stond op het scherm
static struct { int k; bool hold,off,drain,hint; char w[48]; float p; uint32_t t; int ms; } gNote;   // een label dat even blijft staan: waarom iets niet kan, of vasthouden dat wegloopt
static bool gInfo; static struct { int k; bool hold; uint32_t t; } gLit; static uint32_t gNow,gInfoT,gArrive,gTipT,gTipEnd,gTipWas,gRuleT,gLastUp; static int gLast=-1,gShown,gSet; static uint32_t gCount; static bool gMove,gDirty,gOn;   // gRuleT: vasthouden van KEY2 wordt nu uitgelegd, gShown: hoe vaak de uitleg dit bezoek al kwam, gMove: labels mogen bewegen (Beweging)
static Cv gBase,gTmp; static uint32_t gBusyT;

static Act gClose(){ return {TR("Sluiten","Close","Zamknij"),nullptr,gV.watch?500:800,nullptr}; }   // op de klok is er geen Terug, maar het infoscherm sluit wel zo
static bool gExit(int k){ return gV.out>>(k-1)&1; }          // knoppen die, lang ingedrukt, het infoscherm sluiten: die van Terug. Bij classic allebei, want daar wisselt Terug per scherm
static uint8_t& gLong(int s){ return s==S_FACE?guideKept.n[GUIDE_SCREENS-1][1]:guideKept.n[s][2]; }   // default: is lang KEY2 hier al geleerd. Op de klok is plek 2 van de regel over beide knoppen
static uint32_t gSee(int k){ return gV.watch&&k<3?150:G_SHOW; }   // classic en launcher houden maar 0,5 s vast, dus daar begint de ring eerder
static uint8_t& gLv(int k){ enum { OWN=GUIDE_SCREENS-1 }; return k==2?guideKept.n[OWN][gLast==S_FACE?1:2]:gLast==S_FACE?guideKept.n[OWN][0]:guideKept.n[gLast][2]; }   // watch: hoe ver vasthouden geleerd is. Lang KEY2 doet overal hetzelfde, behalve op de klok
static void gLabel(int k,bool hold,const char* w,int ms,float p=0,bool drain=false,bool off=false,bool hint=false){ gNote={k,hold,off,drain,hint,"",p,gNow,ms}; snprintf(gNote.w,sizeof gNote.w,"%s",w); gDirty=true; }
static void gHoldTxt(char* b,size_t n,const char* w){ snprintf(b,n,TR("\1Lang: %s","\1Hold: %s","\1Dłużej: %s"),w); }
static const char* gHoldNow(const char* w){ static char b[48]; snprintf(b,sizeof b,"\1%s",w); return b; }   // \1 vooraan: een label voor vasthouden, dus met de ring ervoor
void guideInit(View (*v)(),void (*play)(int)){ gView=v; gPlay=play; }
void guideReset(){ gDn.k=gLet.k=gNote.ms=0; gInfo=false; gInfoT=gTipT=gTipEnd=gRuleT=gLastUp=0; gLast=-1; gDirty=true; }
static void gLearn(int i,int n){ if(gLast<0||gLast>=GUIDE_SCREENS) return; uint8_t& v=guideKept.n[gLast][i]; v=std::min<int>(G_DONE,v+n); }
static void gLearnHold(int k,int n){ if(gLast<0||gLast>=GUIDE_SCREENS-1) return; uint8_t& v=gLv(k); v=std::min<int>(G_DONE,v+n); }   // i: 0 en 1 zijn de drukken van KEY1 en KEY2, 2 is lang KEY2, op de klok de regel over beide knoppen
bool guideInfo(){ return gInfo; }
bool guideDown(){ return gDn.k; }
bool guideBusy(){ return (gDn.k&&gNow-gDn.t<15000)||gTipT||gRuleT||gNote.ms; }   // dan niet dimmen of slapen. Zo lang drukt niemand: daarna ligt er iets op de knop, en dan moet het scherm gewoon uit
static void gWayBack(){ const Act h=gV.hold[0]; if(!h.word) return; char b[48]; gHoldTxt(b,sizeof b,h.word); gLabel(1,true,b,1500,0,false,false,true); }   // hier niets te doen: wijs de weg terug
static void gFire(int k,bool hold){ gV=gView(); const Act a=hold?gHold:gTap;
  if(gInfo){ gLit={k,hold,gNow}; if(hold){ gPlay(GS_LAND); if(gExit(k)){ gInfo=false; gInfoT=gNow; } } return; }   // KEY1 en KEY2 oefenen hier alleen; die van Terug sluit
  if(!a.word||a.no){ gPlay(GS_NO); if(a.no) gLabel(k,false,a.no,1200,0,false,true); else gWayBack(); return; }
  if(hold) gPlay(GS_LAND); if(hold&&k==1) guideKept.back=std::min<int>(G_BACK,guideKept.back+1); else if(!hold) gLearn(k-1,G_USE); else if(gLast>=0&&gLast<GUIDE_SCREENS) gLong(gLast)=G_DONE; a.run(); gV=gView(); }
void guidePress(int k,uint32_t t){ gNow=t; gDirty=true;
  if(gDn.k){ if(gDn.k<3&&k<3&&k!=gDn.k&&!gDn.dead&&!gDn.done&&!gDn.both&&t-gDn.t<G_SHOW){ gDn.both=true; gNote.ms=0; gInfo=!gInfo; gInfoT=t; gLit.k=0; if(gInfo) guideKept.n[S_FACE][2]=G_DONE; if(gTipT){ gTipT=0; gTipEnd=t; } } return; }
  gV=gView(); gDn={k,t,false,false,false}; gNote.ms=0; gLet.k=0; gPlay(GS_TICK); if(gTipT){ gTipT=0; gTipEnd=t; } gRuleT=0; gHold=gV.hold[k-1]; gTap=gV.tap[k-1]; if(gInfo&&gExit(k)&&!gHold.word) gHold=gClose(); }   // lang KEY1 sluit het infoscherm ook waar geen Terug is, op de klok
static struct { int k; float p; uint32_t t; } gBack;       // op het infoscherm te vroeg losgelaten: de ring loopt terug
static bool gCan(){ return gHold.word&&gHold.ms&&!gHold.no; }
static void gHeld(int k){ gDn.done=true; if(!gInfo) gLabel(k,true,gHoldNow(gHold.word),200,1); }
void guideHeld(int k,uint32_t t){ gNow=t; if(gDn.k!=k||gDn.dead||gDn.done||gDn.both) return; if(!gCan()){ gDn.done=true; return; } gHeld(k); gPlay(GS_LAND); gLearnHold(k,G_DONE); }
bool guideRelease(int k,uint32_t t){ gNow=t; if(gDn.k!=k) return false; const uint32_t ms=t-gDn.t; const auto q=gDn; gDn.k=0; gDirty=true; if(q.dead||q.both) return false; gLet={k,t}; if(!q.done||(int32_t)(gArrive-q.t)<0) gLastUp=t; if(q.done) return false;
  if(gV.watch&&(k<3||ms<G_SHOW)){ if(gInfo) gFire(k,false); else if(k<3) gLearn(k-1,G_USE); return false; }   // tot het laatste moment is het een gewone druk, en die doet de knop zelf
  if(gHold.word&&gHold.no&&ms>=G_SHOW) return false;
  if(gCan()&&ms>=G_SHOW){ const float p=std::min(1.f,(ms-G_SHOW)/(float)(gHold.ms-G_SHOW)); if(gInfo) gBack={k,p,t}; else gLabel(k,true,gHoldNow(gHold.word),150,p,true); return false; }   // op tijd losgelaten: er gebeurt niets
  if(k==3){ gInfo=false; return true; } gFire(k,false); return false; }

// ---- Tekenen ----------------------------------------------------------------
struct GBox { int x,y,w,h; }; enum { GH=26, GS=23 }; enum { GP_TAP, GP_HOLD, GP_OFF }; enum : uint8_t { GE_R=1, GE_B=2, GE_T=4, GE_L=8 };   // GE_: de rand van het beeld waar een knop zit
static float gOut(float x){ x=x<0?0:x>1?1:x; return 1-(1-x)*(1-x)*(1-x); }
static struct { int w,h; bool tall,flip; } gS;             // flip: een halve slag gedraaid ten opzichte van rechtop met KEY1 onder, of liggend met KEY1 rechts
static GBox gFlip(GBox b){ return gS.flip?GBox{gS.w-b.x-b.w,gS.h-b.y-b.h,b.w,b.h}:b; }
static GBox gEdge(int k){ return gFlip(gS.tall?k==1?GBox{16,240,103,0}:k==2?GBox{135,149,0,68}:GBox{0,213,0,27}:k==1?GBox{240,16,0,103}:k==2?GBox{149,0,68,0}:GBox{196,135,44,0}); }   // waar de knop langs het beeld zit; de aan/uit-knop zit er net naast
static uint8_t gSide(int k){ const uint8_t s=gS.tall?k==1?GE_B:k==2?GE_R:GE_L:k==1?GE_R:k==2?GE_T:GE_B; return !gS.flip?s:s==GE_B?GE_T:s==GE_T?GE_B:s==GE_R?GE_L:GE_R; }
static Fnt& gFit(Cv& c,const char* s,int w){ return fit(c,s,w,{&F20,&F18,&F16}); }
// Vasthouden, overal hetzelfde teken: de stip is je vinger, de ring eromheen loopt dicht zolang je blijft. Klaar is een volle schijf. Een vlak dat volloopt leek op laden.
// De kleuren van het thema: een druk is accent 1, vasthouden accent 2. gInk schuift een kleur naar de tekstkleur tot hij genoeg afsteekt; vooral op Papier zijn de tussentinten anders te flets.
static float gCon(uint32_t a,uint32_t b){ const float x=lum(a),y=lum(b); return x>y?x/y:y/x; }
static uint32_t gInk(uint32_t v,uint32_t back,float min){ for(int p=0;p<100;p+=8){ const uint32_t q=mix(v,FG,p); if(gCon(q,back)>=min) return q; } return FG; }
static uint32_t gA1(){ return gInk(th->a1,BG,4.8f); } static uint32_t gA2(){ return gInk(th->a2,BG,4.8f); } static uint32_t gSoft(){ return gInk(mix(BG,FG,68),BG,6.5f); }
static void gRing(Cv& c,int x,int y,float p,bool done,uint32_t ink,uint32_t bg){ if(done){ c.fillSmoothCircle(x,y,8,K(c,ink)); return; } const bool go=p>0; c.fillSmoothCircle(x,y,8,K(c,mix(bg,ink,go?35:60))); const uint32_t v=gInk(th->a2,bg,3.5f); if(go) c.fillArc(x,y,0,8,-90,-90+360*p,K(c,v)); c.fillSmoothCircle(x,y,go?6:7,K(c,bg)); c.fillSmoothCircle(x,y,go?4:3,K(c,go?v:ink)); }
static int oTabW(const char* s);
static int gPw(const char* s,int max=131){ if(old()) return oTabW(s); if(*s==1) return std::min(max,W(gTmp,s+1,gFit(gTmp,s+1,max-36))+36); return std::min(max,W(gTmp,s,gFit(gTmp,s,max-20))+20); }
static void gPill(Cv& c,GBox b,const char* s,int st,float p=0,int over=0){   // over: de randen waar het label buiten beeld doorloopt
  int X=b.x,Y=b.y,W_=b.w,H_=b.h; if(over&GE_R) W_+=12; if(over&GE_B) H_+=12; if(over&GE_T){ Y-=12; H_+=12; } if(over&GE_L){ X-=12; W_+=12; } const bool hold=*s==1,done=hold&&st==GP_TAP; if(hold) s++;
  const bool open=!done&&(hold||st==GP_OFF); const uint32_t fill=done?gA2():hold?mix(BG,th->a2,20):st==GP_OFF?BTN:gA1(),ink=done||!open?on(fill):hold?FG:gInk(mix(BG,FG,62),fill,4.8f); c.fillSmoothRoundRect(X-2,Y-2,W_+4,H_+4,11,K(c,BG));
  if(open){ c.fillSmoothRoundRect(X,Y,W_,H_,9,K(c,hold?mix(BG,gA2(),70):mix(BG,FG,40))); c.fillSmoothRoundRect(X+1,Y+1,W_-2,H_-2,8,K(c,fill)); } else c.fillSmoothRoundRect(X,Y,W_,H_,9,K(c,fill));   // open: met een rand, want de vulling lijkt op de achtergrond
  const int y=b.y+b.h/2; Fnt& f=gFit(c,s,b.w-(hold?34:14)); if(hold) gRing(c,b.x+14,y,p,done,ink,fill); T(c,hold?b.x+27:b.x+b.w/2,y+(&f==&F20?7:6),s,f,ink,hold?L:C_); }
// Waar een label komt: midden op zijn knop, eerst drukken en dan vasthouden. Bij KEY1 zijn dat er vaak twee; die staan boven elkaar en zijn dan GS hoog. Houd je KEY1 rechtop echt vast, dan staat het label boven je duim uit. In het menu blijft de naam van de app vrij.
static GBox gPlace(int k,bool hold,int w,int other,bool raised){ enum { G=4 }; const GBox e=gEdge(k); const uint8_t s=gSide(k); const bool side=s&(GE_L|GE_R); const int SW=gS.w,SH=gS.h,x0=s==GE_L?0:SW-w;
  if(k==3) return side?GBox{x0,gS.flip?1:SH-GH-1,w,GH}:GBox{gS.flip?0:SW-w,s==GE_T?0:SH-GH,w,GH};
  const bool menu=gLast==S_MENU&&!raised; const int h2=other?GS:GH,at=hold&&other?GS+2:0;
  if(k==1&&gS.tall&&!raised) return {std::max(2,std::min(e.x+e.w/2-w/2,SW-2-w)),s==GE_T?at:SH-at-h2,w,h2};
  if(k==1&&menu) return {x0,(gS.flip?other?6:19:other?82:90)+at,w,h2};
  if(k==2&&gS.tall&&!raised&&(!hold||gV.watch)){ const int y=menu&&!gS.flip?126:152; return {x0,gS.flip?SH-y-GH:y,w,GH}; }   // boven het label van lang KEY1 uit
  if(side){ const int m=e.y+e.h/2; return {x0,other?hold?m+G/2:m-GH-G/2:m-GH/2,w,GH}; }
  if(raised&&gS.tall) return {e.x+e.w/2-w/2,s==GE_T?44:SH-44-GH,w,GH}; const int all=other?w+G+other:w,x=std::max(2,std::min(e.x+e.w/2-all/2,SW-2-all)); return {hold&&other?x+other+G:x,s==GE_T?0:SH-GH,w,GH}; }
// ---- Oldschool: een label is een tabje van twee tinten dat aan de rand van het beeld vastzit -----
enum { OH=22 }; static bool oFace; static int oDown; static GBox oDone[6]; static int oDoneN;   // oFace: de wijzerplaat Standby staat in beeld, oDown: zoveel beeldpunten zakken zijn regels, zie oLow(), oDone: waar in dit beeld al een label staat
static int oCap(const Fnt& f){ const PxF& p=PXF[letterNo(f)]; int n=0; for(int i=PXHIGH;i<PXHIGH+7;i++) n+=p.rh[i]; return n; }   // hoogte van een hoofdletter
static Fnt& oFont(const char* s,int w){ return owid(s,F20)<=w?F20:owid(s,F18)<=w?F18:F16; }
static Fnt& oTabF(const char* s){ return *s==1?oFont(s+1,88):oFont(s,104); }
static int oTabW(const char* s){ Fnt& f=oTabF(s); return *s==1?owid(s+1,f)+31:owid(s,f)+18; }
static void oBox(Cv& c,GBox b,int k,uint32_t v){ for(int j=0;j<b.h;j++){ const int e=std::max(0,k-std::min(j,b.h-1-j)); R(c,b.x+e,b.y+j,b.w-2*e,1,v); } }   // hoeken in trapjes van k punten
static void oRing(Cv& c,int x,int y,float p,uint32_t ink){ enum { R6=6 }; for(int j=-R6;j<=R6;j++) for(int i=-R6;i<=R6;i++){ const float d=sqrtf(i*i+j*j); if(d>R6+.3f) continue; float a=atan2f(i,-j)/6.2832f; if(a<0) a+=1; if(p>=1||d<1.8f||(p>0&&a<=p?d>R6-2.8f:d>R6-1)) c.drawPixel(x+i,y+j,K(c,ink)); } }   // dezelfde ring als gRing(), zonder zachte randen
// Waar een label komt, zonder flip gerekend. De plek langs de rand is die van de knop; in het menu blijft de naam van de app vrij en rechtop staat het label van vasthouden boven dat van drukken.
static GBox oPlace(int k,bool hold,int w,bool other,bool raised){ const bool menu=gLast==S_MENU&&!raised,low=hold&&other; GBox b;
  if(gS.tall) b=k==1?GBox{std::max(2,67-w/2),240-OH-(raised?44:low?OH+3:0),w,OH}:k==2?GBox{135-w,menu&&!gS.flip?126:162,w,OH}:GBox{0,239-OH,w,OH}; else b=k==1?GBox{240-w,(other?44:56)+(low?OH+3:0),w,OH}:k==2?GBox{std::min(238-w,183-w/2),0,w,OH}:GBox{240-w,135-OH,w,OH};
  b=gFlip(b); if(!gS.tall&&k==1&&menu) b.y=(gS.flip?other?6:19:other?82:90)+(low?OH+3:0); return b; }
// Een label over een regel van Standby zou woorden doormidden knippen. Raakt hij er een, dan gaat de hele regel even weg.
static void oClear(Cv& c,GBox b){ if(!oFace) return; const int d=oDown; const GBox WIDE[]={{33,0,174,30+d},{33,78+d,174,d?36:33},{33,111+d,174,24-d},{0,99,33,36},{207,99,33,36}},TALL[]={{0,0,135,36+d},{33,159+d,75,24},{33,183+d,75,30},{0,213+d,135,27-d},{0,162,33,27},{108,162,27,27}}; const int w=c.width(); uint16_t* o=pix(c); const uint16_t *was=pix(gBase),ink=px16(FG),spot=px16(mix(BG,FG,4)),bg=px16(BG);
  auto in=[](const GBox& q,int x,int y){ return x>=q.x&&x<q.x+q.w&&y>=q.y&&y<q.y+q.h; }; const GBox* q=gS.tall?TALL:WIDE; for(int i=0;i<(gS.tall?6:5);i++,q++){ bool hit=false; for(int y=std::max(b.y,q->y);y<std::min(b.y+b.h,q->y+q->h)&&!hit;y++) for(int x=std::max(b.x,q->x);x<std::min(b.x+b.w,q->x+q->w)&&!hit;x++) hit=was[y*w+x]==ink;
    if(hit) for(int y=q->y;y<q->y+q->h;y++) for(int x=q->x;x<q->x+q->w;x++){ bool free_=true; for(int n=0;n<oDoneN;n++) free_=free_&&!in(oDone[n],x,y); if(free_) o[y*w+x]=x%3<2&&y%3<2?spot:bg; } } if(oDoneN<6) oDone[oDoneN++]={b.x-2,b.y-2,b.w+4,b.h+4}; }
static void oTab(Cv& c,GBox b,const char* s,int st,float p,int e){ Fnt& f=oTabF(s); const bool ring=*s==1,open=ring?st!=GP_TAP&&p<1:st==GP_OFF; if(ring) s++; GBox q=b; if(e&GE_L) q.x-=6; if(e&(GE_L|GE_R)) q.w+=6; if(e&GE_T) q.y-=6; if(e&(GE_T|GE_B)) q.h+=6;   // e: de rand waar hij doorloopt
  oBox(c,{q.x-2,q.y-2,q.w+4,q.h+4},3,BG); oBox(c,q,2,FG); if(open) oBox(c,{q.x+2,q.y+2,q.w-4,q.h-4},2,BG); const uint32_t v=open?FG:BG; if(ring) oRing(c,b.x+13,b.y+OH/2,open?p:1,v); T(c,b.x+(ring?23:9),b.y+OH/2+oCap(f)/2,s,f,v,L); }
static void oShow(Cv& c,int k,bool hold,const char* s,int st,float p,float a,bool other,bool raised){ GBox b=oPlace(k,hold,oTabW(s),other,raised); oClear(c,b); const uint8_t e=gSide(k); const int o=(int)((1-a)*8+.5f); if(e==GE_L) b.x-=o; else if(e==GE_R) b.x+=o; else b.y+=e==GE_B?o:-o; oTab(c,b,s,st,p,k==1&&gS.tall&&(raised||(hold&&other))?0:e); }   // hij vervaagt niet, hij schuift
static void oBothTip(Cv& c){ const char* s=gBoth(true); Fnt& f=owid(s,F18)<=111?F18:F16; const GBox b=gFlip({4,gS.tall?4:111,owid(s,f)+16,20}); oClear(c,b); oBox(c,{b.x-2,b.y-2,b.w+4,b.h+4},3,BG); oBox(c,b,2,FG); oBox(c,{b.x+1,b.y+1,b.w-2,b.h-2},2,BG); T(c,b.x+8,b.y+10+oCap(f)/2,s,f,FG,L); }

static float gMul=1;
static void gFade(Cv& c,GBox b,float a){ const int x=std::max(0,b.x-3),y=std::max(0,b.y-3); blend(c,c,gTmp,{x,y,std::min(b.x+b.w+3,gS.w)-x,std::min(b.y+b.h+3,gS.h)-y,0},a); }
static void gShow(Cv& c,int k,bool hold,const char* s,int st,float p,float a,int other=0,bool raised=false,bool slide=false){ if(!gMove) a=a>0?1:0; a*=gMul; if(a<=.03f) return; if(old()){ oShow(c,k,hold,s,st,p,a,other,raised); return; } GBox b=gPlace(k,hold,gPw(s),other,raised); const uint8_t e=gSide(k);
  if(slide){ const int o=(int)((1-a)*10+.5f); if(e==GE_L) b.x-=o; else if(e==GE_R) b.x+=o; else b.y+=e==GE_B?o:-o; } const int over=k==1&&gS.tall&&(raised||(hold&&other))?0:e; if(a>=1){ gPill(c,b,s,st,p,over); return; } keep(gTmp,c); gPill(gTmp,b,s,st,p,over); gFade(c,b,a); }
// Het antwoord op een druk: een dunne lijn licht bij de knop, meteen aan en meteen uit. Het beeld zelf beweegt niet.
static void gMark(Cv& c,int k,float len,float a){ if(a<=.03f) return; const GBox e=gEdge(k); const uint8_t s=gSide(k); const bool side=s&(GE_L|GE_R); const int L_=side?e.h:e.w,n=(int)(L_*len+.5f); const GBox b=side?GBox{s==GE_R?gS.w-3:0,e.y+(L_-n)/2,3,n}:GBox{e.x+(L_-n)/2,s==GE_B?gS.h-3:0,n,3};
  int l=0; for(int i=0;i<8;i++){ const auto q=gBase.readPixelRGB(b.x+(b.w-1)*i/7,b.y+(b.h-1)*i/7); l+=q.r*3+q.g*6+q.b; } const bool lit=l/80>120,dark=lum(BG)<lum(FG); const uint16_t ink=c5(lit==dark?BG:FG); if(old()) a=a>.5f;
  for(int y=b.y;y<b.y+b.h;y++) for(int x=b.x;x<b.x+b.w;x++){ uint16_t& v=pix(c)[y*gS.w+x]; v=mix5(v,ink,(int)(a*32+.5f)); } }
static const char* gBoth(bool open){ return open?TR("Beide knoppen: hulp","Both keys: help","Oba przyciski: pomoc"):TR("Beide knoppen: sluiten","Both keys: close","Oba przyciski: zamknij"); }
// De labels die bij deze uitleg horen staan vast in gSet: 1 en 2 zijn de drukken van KEY1 en KEY2, 4 is de regel over beide knoppen, 8 is Terug; bij watch zijn 8 en 16 vasthouden van KEY1 en KEY2.
// Bij watch hebben beide knoppen vaak een druk en vasthouden. Vier labels tegelijk is te veel: eerst de drukken, na G_HALF vasthouden.
enum { G_HALF=5500 }; static bool gSecond(uint32_t t){ return !(gSet&3)||(gSet&28&&t>=G_HALF); }
static void gBothTip(Cv& c,float b){ if(old()){ if(b*gMul>.03f) oBothTip(c); return; } const char* s=gBoth(true); const int w=gS.tall?127:150; const GBox r=gFlip({4,gS.tall?4:105,w,GH}); keep(gTmp,c); gPill(gTmp,r,"",GP_OFF); if(gTmp.getBuffer()) T(gTmp,r.x+r.w/2,r.y+20,s,gFit(gTmp,s,r.w-14),FG,C_); gFade(c,r,(gMove?b:1)*gMul); }
static void gTips2(Cv& c,uint32_t t){ const bool two=gSecond(t),both=gSet&3&&gSet&28; const int at=two&&both?t-G_HALF:t; float a=gOut(at/200.f); if(!two&&both) a=std::min(a,1-ramp(G_HALF-150,G_HALF,t));
  for(int k=2;k>=1;k--){ const Act q=two?gV.hold[k-1]:gV.tap[k-1]; if(!q.word||!(gSet&(two?k*8:k))) continue; if(!two){ gShow(c,k,false,q.word,GP_TAP,0,a); continue; } char w[48]; gHoldTxt(w,sizeof w,q.word); const int s=at-700; gShow(c,k,true,w,GP_HOLD,s<0?0:s<q.ms?s/(float)q.ms:std::max(0.f,1-(s-q.ms-120)/150.f),a); }
  if(two&&gSet&4) gBothTip(c,a); }
static void gTips(Cv& c,uint32_t t){ if(gV.watch){ gTips2(c,t); return; } const int wait=gSet&3?G_HOLD:0; const float a=gOut(t/200.f),b=(int)t<wait?0:gOut(((int)t-wait)/200.f); char w[48]=""; const Act h=gV.hold[0]; if(gSet&8&&h.word) gHoldTxt(w,sizeof w,h.word);
  for(int k=2;k>=1;k--){ const Act q=gV.tap[k-1]; const bool A=gSet&k&&q.word&&!q.no,B=k==1&&*w; if(A) gShow(c,k,false,q.word,GP_TAP,0,a,B?gPw(w):0);
    if(B){ const int s=(int)t-wait-500; const float p=s<0?0:s<h.ms?s/(float)h.ms:std::max(0.f,1-(s-h.ms-120)/150.f); gShow(c,1,true,w,GP_HOLD,std::min(1.f,p),b,A?gPw(q.word):0); } }
  if(gSet&4&&b>0) gBothTip(c,b); }
// Het infoscherm: StickDesk zelf, gedraaid zoals je hem vasthoudt, met bij elke knop groot wat een druk doet en eronder wat vasthouden doet. Zonder lijst: de woorden staan bij de knop.
struct GKey { Act a,h; const char* w; bool lit,on,done; float p; };       // w: het woord of waarom het niet kan, lit: de knop licht op, on: gedrukt, done: lang genoeg vastgehouden, p: hoe ver de ring dicht is
static GKey gKey(int k){ GKey q; q.a=gV.tap[k-1]; q.h=gExit(k)&&!gV.hold[k-1].word?gClose():gV.hold[k-1]; const bool held=gDn.k==k&&!gDn.done&&!gDn.both&&!gDn.dead,lit=gLit.k==k&&gNow-gLit.t<650; const uint32_t ms=gNow-gDn.t;
  q.done=lit&&gLit.hold; const bool why=q.a.no&&lit&&!gLit.hold; q.w=why?q.a.no:q.a.word; if(why) q.h.word=nullptr; q.p=held&&q.h.word&&!q.h.no&&q.h.ms&&ms>=gSee(k)?std::min(1.f,(ms-gSee(k))/(float)(q.h.ms-gSee(k))):0; if(!held&&gBack.k==k&&gNow-gBack.t<150) q.p=gBack.p*(1-gOut((gNow-gBack.t)/150.f));
  q.lit=held||lit; q.on=!q.a.no&&((held&&q.p<=0)||(lit&&!gLit.hold)); return q; }
static void gWord(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t ink,uint32_t plate,Al a){ const int w=W(c,s,f),l=a==L?x:a==R_?x-w:x-w/2,h=&f==&F16?17:&f==&F18?19:21; if(plate) c.fillSmoothRoundRect(l-5,y-h+4,w+10,h,6,K(c,plate)); T(c,l,y,s,f,plate?on(plate):ink); }   // y: de grondlijn, plate: kleur van het vlak erachter, 0 is geen
static GBox gPart(int i,int ox,int oy){ static const GBox P[2][5]={{{0,0,37,75},{4,5,29,46},{6,55,25,15},{37,37,4,17},{-4,57,4,13}},{{0,0,40,80},{4,5,32,53},{6,61,28,15},{40,40,4,19},{-4,61,4,14}}};   // kast, scherm, KEY1, KEY2 en aan/uit, rechtop met KEY1 onder
  const bool tall=gS.tall; const GBox r=P[tall][i]; const int bw=P[tall][0].w,bh=P[tall][0].h; GBox b=tall?r:GBox{r.y,bw-r.x-r.w,r.h,r.w}; if(gS.flip){ b.x=(tall?bw:bh)-b.x-b.w; b.y=(tall?bh:bw)-b.y-b.h; } b.x+=ox; b.y+=oy; return b; }
// Hetzelfde infoscherm in Oldschool. Alles is zonder flip uitgerekend en draait daarna een halve slag mee; de woorden blijven natuurlijk leesbaar en wisselen alleen van kant.
static void oDots(Cv& c,int x0,int y0,int x1,int y1){ for(int x=x0,y=y0;x<=x1&&y<=y1;x0==x1?y+=6:x+=6){ const GBox b=gFlip({x-1,y-1,3,3}); R(c,b.x,b.y,3,3,FG); } }
struct OKey { int x; Al a; int w,tap,tap1,hold,hold1; };    // kantlijn en breedte, dan de grondlijnen: een druk met en zonder vasthouden eronder, en vasthouden met en zonder druk erboven
static void oWords(Cv& c,const GKey& r,const OKey& o,bool large,bool two){ const char *w=r.w,*s=r.h.word,*w2=nullptr; char cut[32]; if(!w&&!s) return; if(w) if(const char* sp=strrchr(w,' ');sp&&owid(w,F16)>o.w){ snprintf(cut,sizeof cut,"%.*s",(int)(sp-w),w); w=cut; w2=sp+1; }
  const int y=w?s?o.tap:o.tap1:0,h=s?w?o.hold:o.hold1:0,first=w?y:h,last=s?h+(two?17:0):w2?y+17:y,d=gS.flip?gS.h+14-last-first:0,x=gS.flip?gS.w-o.x:o.x; const Al a=!gS.flip||o.a==C_?o.a:o.a==L?R_:L; auto left=[&](int all){ const int l=a==L?x:a==R_?x-all:x-all/2; return std::max(2,std::min(l,gS.w-2-all)); };
  auto put=[&](int l,int y,const char* t,Fnt& f,bool on,int pad=5){ if(on) oBox(c,{l-pad,y-oCap(f)-3,owid(t,f)+2*pad,oCap(f)+6},2,FG); T(c,l,y,t,f,on?BG:FG,L); };
  if(w){ Fnt& f=w2?std::max(owid(w,F18),owid(w2,F18))<=o.w?F18:F16:large?fit(c,w,o.w,{&OM[0],&OM[1],&F20,&F18,&F16}):oFont(w,o.w); put(left(owid(w,f)),y+d,w,f,r.on); if(w2) put(left(owid(w2,f)),y+17+d,w2,f,r.on); }
  if(s){ const char* k=r.h.ms?TR("lang","hold","dłużej"):TR("2 keer","twice","2 razy"); const int in=r.h.ms?18:0,wk=owid(k,F16); Fnt& f=owid(s,F18)+(two?0:in+wk+7)<=o.w?F18:F16; const int ws=owid(s,f),l=left(two?std::max(in+wk,ws):in+wk+7+ws); if(in) oRing(c,l+6,h-6+d,r.done?1:r.p,FG); T(c,l+in,h+d,k,F16,FG,L); put(two?std::min(l,gS.w-2-ws):l+in+wk+7,h+(two?17:0)+d,s,f,r.done,4); } }   // two: naast het apparaat past het alleen op twee regels
static void oInfo(Cv& c){ const bool tall=gS.tall; const GKey q[3]={gKey(1),gKey(2),gKey(3)}; c.fillScreen(K(c,BG)); static const GBox P[2][5]={{{12,50,80,40},{17,55,52,30},{74,57,11,26},{54,45,18,5},{74,90,13,5}},{{12,34,40,80},{17,39,30,52},{19,96,26,11},{52,76,5,18},{7,96,5,13}}};   // kast, scherm, KEY1, KEY2 en aan/uit
  for(int i=0;i<5;i++){ const GBox b=gFlip(P[tall][i]); auto in=[&](int n){ return GBox{b.x+n,b.y+n,b.w-2*n,b.h-2*n}; }; if(!i){ oBox(c,b,3,FG); oBox(c,in(2),3,BG); } else if(i==1) oBox(c,b,0,FG); else if(q[i-2].lit){ oBox(c,in(-2),0,BG); oBox(c,in(-1),0,FG); } else { oBox(c,b,0,FG); oBox(c,in(1),0,BG); } }
  const char *s=gBoth(false),*at=strstr(s,": "); if(tall){ const GBox b=gFlip({0,0,135,20}); R(c,b.x,b.y,b.w,b.h,FG); Fnt& f=owid(s,F18)<=127?F18:F16; T(c,67,b.y+10+oCap(f)/2,s,f,BG,C_); } else if(at){ char b[24]; snprintf(b,sizeof b,"%.*s",(int)(at-s)+1,s); const int x=gS.flip?4:236,y=gS.flip?117:14; const Al a=gS.flip?L:R_; T(c,x,y,b,F16,FG,a); T(c,x,y+15,at+2,F16,FG,a); }
  static const OKey O[2][3]={{{120,L,116,70,77,92,77},{63,C_,116,20,20,39,30},{80,C_,104,112,118,130,118}},{{16,L,116,145,150,166,150},{64,L,68,76,88,96,82},{16,L,116,206,212,226,212}}}; for(int k=0;k<3;k++) oWords(c,q[k],O[tall][k],!k,tall&&k==1);
  if(tall){ oDots(c,31,119,31,126); oDots(c,8,113,8,185); } else { oDots(c,97,70,110,70); if(q[1].w&&!q[1].h.word&&owid(q[1].w,F16)<=O[0][1].w) oDots(c,63,28,63,41); } }
static void gInfoDraw(Cv& c){ if(old()){ oInfo(c); return; } const bool tall=gS.tall,flip=gS.flip; const uint32_t soft=gSoft(),p1=gA1(),p2=gA2(); const char* ho=TR("lang","hold","dłużej"); const GKey q[3]={gKey(1),gKey(2),gKey(3)}; c.fillScreen(K(c,BG));
  const int ox=tall?flip?85:10:flip?145:30,oy=tall?flip?129:31:49; for(int i=0;i<5;i++){ const GBox b=gPart(i,ox,oy); c.fillSmoothRoundRect(b.x,b.y,b.w,b.h,i==0?8:i==1?4:i==2?6:2,K(c,i==0?mix(BG,FG,30):i==1?BG:q[i-2].lit?q[i-2].p>0||q[i-2].done?p2:p1:FG)); }
  auto tap=[&](int k,int x,int y,Al a,int mw){ const GKey& r=q[k-1]; if(!r.w) return; const char* sp=strrchr(r.w,' '); if(sp&&W(c,r.w,F16)>mw-6){ char b[32]; snprintf(b,sizeof b,"%.*s",(int)(sp-r.w),r.w); gWord(c,x,y-9,b,F18,soft,0,a); gWord(c,x,y+9,sp+1,F18,soft,0,a); return; }   // past het niet, dan over twee regels
    gWord(c,x,y,r.w,tall||k==1?gFit(c,r.w,mw):fit(c,r.w,mw,{&F18,&F16}),r.a.no?soft:FG,r.on?p1:0,a); };
  auto hold=[&](int k,int x,int y,Al a,bool two=false){ const GKey& r=q[k-1]; const char* s=r.h.word; if(!s) return; const char* h_=r.h.ms?ho:TR("2 keer","twice","2 razy"); const int in=r.h.ms?21:0,wo=W(c,h_,F16),ws=W(c,s,F16),all=in+(two?std::max(wo,ws):wo+5+ws); int l=a==L?x:a==R_?x-all:x-all/2; if(r.h.ms) gRing(c,l+8,y-5,r.p,r.done,r.done?p2:r.h.no?soft:FG,BG); l+=in; T(c,l,y,h_,F16,soft); gWord(c,two?std::min(l,gS.w-5-ws):l+wo+5,two?y+17:y,s,F16,r.h.no?soft:FG,r.done?p2:0,L); };   // two: naast het apparaat past het alleen op twee regels
  const Al a=flip?R_:L; const bool h2=q[1].h.word;
  if(tall){ const int x=flip?121:14,x2=flip?76:59,y1=flip?95:140,y3=flip?44:201; tap(2,x2,flip?h2?153:165:h2?72:86,a,74); hold(2,x2,flip?171:90,a,true); tap(1,x,y1,a,110); hold(1,x,y1+19,a); tap(3,x,y3,a,110); hold(3,x,q[2].w?y3+19:y3-1,a);
    R(c,ox+19,flip?117:112,2,12,q[0].lit?p1:soft); const uint32_t l=q[2].lit?p1:soft; R(c,flip?126:7,flip?y3-7:108,2,flip?139-y3:y3-113,l); R(c,flip?123:7,y3-7,5,2,l);   // een lijn van KEY1 en van de aan/uit-knop naar hun woorden
    const int y=flip?218:0; R(c,0,y,135,22,BTN); T(c,67,y+16,gBoth(false),F16,FG,C_); }
  else { const GBox b2=gPart(3,ox,oy),b3=gPart(4,ox,oy); const int m2=b2.x+b2.w/2,m3=b3.x+b3.w/2,up=17,lo=108,y2=flip?lo:up,y3=flip?up:lo,x=flip?137:113; tap(2,m2,y2+(h2?0:flip?4:12),C_,100); hold(2,m2,y2+18,C_); tap(3,m3,y3,C_,100); hold(3,m3,y3+(q[2].w?18:flip?12:4),C_); tap(1,x,64,a,100); hold(1,x,83,a); const char *s=gBoth(false),*at=strstr(s,": "); const int bx=flip?3:237; const Al ba=flip?L:R_; if(at&&W(c,s,F16)>110){ char b[24]; snprintf(b,sizeof b,"%.*s:",(int)(at-s),s); T(c,bx,14,b,F16,soft,ba); T(c,bx,30,at+2,F16,soft,ba); } else T(c,bx,14,s,F16,soft,ba); } }

// Houdt de tijd bij. true: er is iets te tekenen, ook als het scherm eronder stilstaat. rest: er beweegt niets en het scherm is van deze stand af klaar.
bool guideTick(Screen s,uint32_t t,bool rest,bool quiet){ gNow=t; gV=gView(); if((int)s!=gLast){ if(gLast>=0&&gDn.k&&!gDn.done) gDn.dead=true; gLast=s; gArrive=t; gTipT=gTipEnd=gTipWas=gRuleT=0; gShown=0; }
  auto& q=guideKept; const bool any=gV.tap[0].word||gV.tap[1].word||gV.hold[0].word||gV.hold[1].word,ok=any&&!quiet&&!gInfo; if(quiet&&gInfo){ gInfo=false; gInfoT=0; }
  const bool here=(int32_t)(gLastUp-gArrive)>0,teach=ok&&q.tips!=TIPS_OFF&&!gV.live&&!gDn.k&&!gNote.ms;   // here: op dit scherm is al gedrukt
  if(teach&&rest&&!gTipT&&!gRuleT&&(here?gShown<=G_MAX&&t-gLastUp>G_AGAIN&&(!gTipEnd||(int32_t)(gLastUp-gTipEnd)>=0):!gShown&&t-gArrive>G_WAIT)){ const bool full=(s==S_MENU&&!gV.watch&&q.back<G_BACK);   // het menu herhaalt alles, tot teruggaan bekend is
    gSet=0; for(int i=0;i<2;i++) if(gV.tap[i].word&&!gV.tap[i].no&&(full||q.n[s][i]<G_DONE)) gSet|=1<<i; if(s==S_FACE&&q.n[s][2]<G_DONE) gSet|=4; if(gV.watch){ for(int k=1;k<=2;k++) if(gV.hold[k-1].word&&gLv(k)<G_DONE) gSet|=k*8; } else if(gV.hold[0].word&&q.back<G_BACK) gSet|=8; if(gSet){ gTipT=gCount=t; gShown++; } else if(!gShown) gShown=1; }
  if(gTipT&&(!ok||gV.live)){ gTipT=0; gTipEnd=t; } if(gTipT){ const int n=(t-gCount)/100; if(n){ gCount+=n*100; const bool second=gV.watch&&gSecond(t-gTipT); for(int i=0;i<3;i++) if(gSet>>i&1&&(!gV.watch||second==(i==2))) gLearn(i,gV.watch?n*2:n); if(second) for(int k=1;k<=2;k++) if(gSet&k*8) gLearnHold(k,n*2); } }   // bij watch is elke helft maar half zo lang te zien
  if(gTipT&&t-gTipT>G_LEN){ gTipT=0; gTipEnd=t; } if(gNote.ms&&t-gNote.t>=(uint32_t)gNote.ms){ gNote.ms=0; gDirty=true; }
  if(!gV.watch&&gDn.k==2&&!gDn.dead&&!gDn.done&&!gDn.both&&!gInfo&&!gHold.word&&gV.hold[0].word&&t-gDn.t>=800){ gDn.done=true; gPlay(GS_NO); gWayBack(); }   // wie hier uit gewoonte KEY2 vasthoudt: teruggaan zit op KEY1
  if(gDn.k&&gDn.k<3&&!gDn.dead&&!gDn.done&&!gDn.both&&(gInfo||!gV.watch)&&gCan()&&t-gDn.t>=gHold.ms){ const int k=gDn.k; gHeld(k); gFire(k,true); }
  { const Act h=gV.hold[1]; const bool can=teach&&!gV.watch&&!gTipT&&h.word&&!h.no&&gLong(s)<G_DONE; if(can&&!gRuleT&&here&&t-gLastUp>1000&&t-gArrive>1000) gRuleT=t; if(!can) gRuleT=0; if(gRuleT&&t-gRuleT>3000){ gLong(s)=G_DONE; gRuleT=0; gLastUp=gArrive; } }   // de eerste keer dat vasthouden van KEY2 iets kan, in zijn eentje
  const bool now=gDn.k||gTipT||gRuleT||gNote.ms||(gTipEnd&&t-gTipEnd<160)||(gLet.k&&t-gLet.t<160)||(gInfoT&&t-gInfoT<240)||(gInfo&&((gLit.k&&t-gLit.t<700)||(gBack.k&&t-gBack.t<200))); const bool was=gOn; gOn=now||gInfo; const bool idle=gTipT&&t-gTipT>G_HOLD+500+1500&&!gDn.k&&!gDirty&&!(gV.watch&&t-gTipT>G_HALF-300&&t-gTipT<G_HALF+1500); if(now&&idle&&t-gBusyT<200) return false; if(now) gBusyT=t; const bool r=now||gDirty||was!=gOn; gDirty=false; return r; }   // een uitleg die stilstaat hoeft niet elke lus opnieuw
static bool gReady(Cv& c){ gS={(int)c.width(),(int)c.height(),c.height()>c.width(),false}; for(Cv* m:{&gBase,&gTmp}) if(!m->getBuffer()||m->width()!=c.width()){ m->deleteSprite(); m->setColorDepth(16); m->setPsram(true); if(!m->createSprite(c.width(),c.height())) return false; } return true; }
static bool gDrawn; void guideClean(Cv& c){ if(gDrawn&&gBase.getBuffer()) memcpy(c.getBuffer(),gBase.getBuffer(),c.width()*c.height()*2); gDrawn=false; }   // het scherm zonder labels terug, voordat uiShow() daar de beweging uit begint; na het draaien staan de punten nog in de oude maten, en dat hoort zo
void guideDraw(Cv& c,const Ui& u,bool move){ const uint32_t t=gNow; gMove=move; if(!gOn||!gReady(c)) return; gS.flip=u.rot==1||u.rot==2; keep(gBase,c); gDrawn=true; oDoneN=0; oFace=old()&&gLast==S_FACE&&u.face==FACE_STANDBY; oDown=oLow(u,gS.tall)*3;
  if(gTipT){ gTipWas=t-gTipT+1; gTips(c,gTipWas); } else if(gTipEnd&&t-gTipEnd<120&&gTipWas&&!gInfo&&move){ gMul=1-(t-gTipEnd)/120.f; gTips(c,gTipWas); gMul=1; }
  if(gRuleT){ const Act h=gV.hold[1]; const uint32_t q=t-gRuleT; const int s=(int)q-400; char b[48]; if(h.word){ gHoldTxt(b,sizeof b,h.word); gShow(c,2,true,b,GP_HOLD,s<0?0:std::min(1.f,s/(float)h.ms)*(1-ramp(1700,1850,s)),std::min(gOut(q/180.f),1-ramp(2850,3000,q)),0,true); } }
  const uint32_t dt=t-gDn.t; const bool down=gDn.k&&!gDn.dead&&!gDn.both&&!gDn.done; auto other=[&](int k,bool hold){ if(k==3) return 0; const Act& o=hold?gV.tap[k-1]:gV.hold[k-1]; return o.word?gPw(o.word):0; };
  if(!gInfo){ if(down) gMark(c,gDn.k,move?.7f+.3f*gOut(dt/80.f):1,1); else if(gLet.k&&t-gLet.t<120) gMark(c,gLet.k,1,move?1-(t-gLet.t)/120.f:1); }
  if(gInfo||(gInfoT&&t-gInfoT<180)){ if(gInfo&&(!move||t-gInfoT>=180)) gInfoDraw(c); else if(move){ gInfoDraw(gTmp); const float p=ease((t-gInfoT)/180.f); blend(c,c,gTmp,{0,0,gS.w,gS.h,0},gInfo?p:1-p); } }
  if(const uint32_t see=gSee(gDn.k); down&&dt>=see&&gHold.word&&gHold.ms&&!gInfo){ const float a=gOut((dt-see)/(gV.watch?100.f:180.f)); if(gHold.no) gShow(c,gDn.k,true,gHold.no,GP_OFF,0,a,0,true,true); else gShow(c,gDn.k,true,gHoldNow(gHold.word),GP_HOLD,std::min(1.f,(dt-see)/(float)(gHold.ms-see)),a,other(gDn.k,true),true,true); }
  else if(gNote.ms){ const float q=std::min(1.f,(t-gNote.t)/(float)gNote.ms),in=gOut((t-gNote.t+16)/150.f); if(gNote.hint) gShow(c,gNote.k,true,gNote.w,GP_HOLD,0,std::min(in,1-ramp(.9f,1,q))); else if(gNote.hold) gShow(c,gNote.k,true,gNote.w,gNote.drain?GP_HOLD:GP_TAP,gNote.drain?gNote.p*(1-gOut(q)):1,1-ramp(.5f,1,q),other(gNote.k,true),true); else gShow(c,gNote.k,false,gNote.w,gNote.off?GP_OFF:GP_TAP,0,std::min(in,1-ramp(.92f,1,q))); } }
