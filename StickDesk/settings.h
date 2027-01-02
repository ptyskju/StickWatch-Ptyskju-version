// Instellingen, en een instelling overdragen aan de telefoon (S_WEB). Hoort bij ui.cpp en wordt alleen daar ingevoegd.
// Liggend en staand staan hier bij elkaar, want ze verschillen alleen in maten. Bovenaan staat de naam, daaronder elke stand op zijn eigen plek, en onderaan alvast de naam van de volgende instelling.
// Kiezen verplaatst alleen de vulling, nooit de standen. Hoe dat beweegt, staat in motion.h.
#pragma once

struct Spot { int x,y,w,h,r; };
struct SetBox { int x,w,name,line,pitch,at; Al al; };      // name: hart van de naam, line: de lijn onder de standen, pitch: zover staat de volgende instelling eronder, dus ook haar naam; at en al: waar de naam staat
static SetBox setBox(bool tall){ return tall?SetBox{PX,PT,50,207,174,PC,C_}:SetBox{45,187,18,108,103,45,L}; }
static Spot setPill(bool tall){ return tall?Spot{PX,117,PT,40,6}:Spot{44,46,188,44,6}; }   // de knop van een instelling die iets opent, en van elke stap naar de telefoon
#define FILL full(th->m[4])                                   // de kleur van de balk vult ook de gekozen stand

static int mid(const Fnt& f){ return &f==&F25?9:&f==&F20?7:6; }   // van het hart van de hoofdletters naar de grondlijn
// Een regel met zijn hart op cy. Past hij in geen van de letters, dan iets smaller, en is dat nog te weinig, dan ingekort.
static int Tmid(Cv& c,int x,int cy,const char* s,int w,std::initializer_list<Fnt*> fs,uint32_t col,Al a,uint32_t back){ Fnt& f=fit(c,s,w,fs); const int tw=W(c,s,f),y=cy+mid(f); if(tw>w&&tw<134&&w>=tw*.72f&&a!=R_){ Tz(c,a==C_?x:x+w/2,y,s,f,col,(float)w/tw,back); return w; } TF(c,x,y,s,f,col,w,a); return std::min(tw,w); }

int setCount(int s){ switch(s){ case SET_THEME: return THEME_COUNT; case SET_FONT: return ZCOUNT; case SET_BG: return BG_COUNT; case SET_TV: return TV_BRANDS; case SET_LIGHT: case SET_WRIST: case SET_ROT: return 4; case SET_MOTION: case SET_OFF: case SET_SOUND: return 3; case SET_WIND: return WU_COUNT; case SET_LANG: return LANG_COUNT; case SET_KEYS: return KEYS_COUNT;
  case SET_ATIME: case SET_HOLD: case SET_PLACE: case SET_WEB: case SET_PAIR: case SET_NETS: return 0; default: return 2; } }
int setNth(int s,int i){ return s==SET_THEME?i==0?THEME_NEON:i==1?0:i:s==SET_ROT?(4-i)&3:i; }   // Neon staat vooraan, net als op de webpagina, en draaien gaat rechtsom
static int setIdx(int s,int v){ const int n=setCount(s); for(int i=0;i<n;i++) if(setNth(s,i)==v) return i; return 0; }
int setAfter(int s,int v){ const int n=setCount(s); return n?setNth(s,(setIdx(s,v)+1)%n):v; }
int setStep(int i,int dir,bool autoRot){ do i=(i+dir+SET_COUNT)%SET_COUNT; while(i==SET_ROT&&autoRot); return i; }   // slaat over wat nu niet te kiezen is: met Autom. draaien aan kiest de sensor de stand
static const char* setTxt(const Ui& u,int s,int v){       // hoe waarde v heet
  if(v&&(s==SET_NRED||s==SET_NIGHT)) return u.h12?TR("11–7 u","11pm–7am","23–7"):TR("23–7 u","23–7 h","23–7"); if(v&&s==SET_TRACK) return "15 min"; if(v&&s==SET_SYNC) return TR("1× dag","daily","codziennie"); if(s==SET_TV) return tvBrand(v); const char* t=setOpt(s,v); return *t?t:v?TR("aan","on","wł."):TR("uit","off","wył."); }
static const char* setNow(const Ui& u,int s){ return setCount(s)?setTxt(u,s,u.setAt[s]):u.setVal[s]?u.setVal[s]:""; }

// ---- De standen ----------------------------------------------------------------
// Liggend twee naast elkaar, staand onder elkaar. Zijn het er meer dan vier, dan loopt het vak rij voor rij rond: liggend staat de gekozen rij bovenaan, staand als tweede, zodat je ook ziet waar je vandaan komt.
struct Grid { int n,at,cols,all,vis,x,y,w,h,p; bool roll; Fnt* f; int H() const { return (vis-1)*p+h; } int X(int i) const { return x+i%cols*(w+4); } int top() const { return roll?at/cols-(cols==1):0; } };   // all: aantal rijen, vis: zoveel in beeld, p: van rij tot rij, top: bovenste rij in beeld
static Grid gridOf(Cv& c,const Ui& u,int s){ const bool tall=c.height()>c.width(); Grid g; g.n=setCount(s); g.at=setIdx(s,u.setAt[s]); g.cols=tall?1:2; g.all=(g.n+g.cols-1)/g.cols; g.vis=std::min(g.all,tall?4:2); g.roll=g.all>g.vis; g.x=tall?PX:44; g.w=tall?PT:92;
  g.h=tall?g.vis==2?40:g.vis==3?34:28:g.vis==1?44:31; g.p=g.h+(tall&&g.vis==4?3:4); g.y=(tall?137:g.vis==1?68:69)-g.H()/2;
  Fnt* const fs[]={&F25,&F20,&F18,&F16}; const int from=g.n==2&&!tall&&!old()?0:1,room=g.w-(from?10:14); for(int i=from;i<4;i++){ g.f=fs[i]; int bad=0; for(int k=0;k<g.n;k++) if(W(c,setTxt(u,s,setNth(s,k)),*g.f)>room) bad++; if(bad<=(g.n>4?g.n/4:0)) break; } return g; }   // een lettermaat voor alle standen; bij een lange lijst mag een enkele uitschieter kleiner
// Rijen r0 t/m r0+rows-1 vanaf hoogte y. lit: niet de vlakken maar de woorden in de kleur voor op de vulling; pick: deze stand is gevuld, -1 = geen.
static void opts(Cv& c,const Ui& u,int s,const Grid& g,int r0,int rows,int y,bool lit,int pick){ const uint32_t ink=on(FILL); for(int r=0;r<rows;r++) for(int k=0;k<g.cols;k++){ const int i=((r0+r)%g.all+g.all)%g.all*g.cols+k; if(i>=g.n) continue; const int x=g.X(k),Y=y+r*g.p; const bool hot=i==pick; const uint32_t bg=lit||hot?FILL:BTN;
    if(!lit) c.fillSmoothRoundRect(x,Y,g.w,g.h,6,K(c,bg)); const char* t=setTxt(u,s,setNth(s,i)); Tmid(c,x+g.w/2,Y+g.h/2,t,g.w-10,{g.f,&F18,&F16},lit||hot?ink:MUT,C_,bg); } }
static void more(Cv& c,int x,int y,uint32_t col){ seg(c,x,y-5,x+5,y,1.6f,col); seg(c,x+5,y,x,y+5,1.6f,col); }   // pijltje: hier gaat iets open
static void setBtn(Cv& c,Spot b,const char* s,uint32_t bg,uint32_t ink,bool open){ c.fillSmoothRoundRect(b.x,b.y,b.w,b.h,b.r,K(c,bg)); const int x=b.x+b.w/2-(open?6:0),y=b.y+b.h/2,w=Tmid(c,x,y,s,b.w-(open?30:14),{&F20,&F18,&F16},ink,C_,bg); if(open) more(c,x+w/2+7,y+1,ink); }
static void setBody(Cv& c,const Ui& u,int s){ if(!setCount(s)){ setBtn(c,setPill(c.height()>c.width()),setNow(u,s),FILL,on(FILL),true); return; } const Grid g=gridOf(c,u,s); opts(c,u,s,g,g.top(),g.vis,g.y,false,g.at); }
static void setBar(Cv& c,const Ui& u){ if(c.height()>c.width()) hdrBar(c,u,I_SET,FILL); else railBar(c,u,I_SET,FILL); }
static void setHead(Cv& c,const char* s,int dy=0){ const SetBox b=setBox(c.height()>c.width()); Tmid(c,b.at,b.name+dy,s,b.w,{&F25,&F20,&F18,&F16},FG,b.al,BG); R(c,b.x,b.line,b.w,1,LINE); }
static void settings(Cv& c,const Ui& u){ const SetBox b=setBox(c.height()>c.width()); c.fillScreen(K(c,BG)); setBar(c,u); setHead(c,SET_NAMES[u.setSel]); setBody(c,u,u.setSel); Tmid(c,b.at,b.name+b.pitch,SET_NAMES[setStep(u.setSel,1,u.autoRot)],b.w,{&F18,&F16},MUT,b.al,BG); }

// ---- Naar de telefoon ------------------------------------------------------------
// Elke stap heeft dezelfde vorm als een instelling: naam, knop, lijn en een regel. Alleen de code neemt een eigen vlak, en daar vouwt de knop toe open.
static const char* addTxt(){ return TR("Wifi toevoegen","Add Wi-Fi","Dodaj Wi-Fi"); }
static const char* webName(int s){ return s==SET_NETS?addTxt():SET_NAMES[s]; }
static const char* phoneOn(){ return TR("Telefoon op","Phone on","Telefon w"); }
static const char* stopTxt(){ return "stop"; }              // in alle drie de talen hetzelfde, en het zegt precies wat er gebeurt: de pagina gaat uit en er verandert niets
static int keyTip(Cv& c,int x,int cy,int k,const char* s,int room,Al a){ const char* key=k==1?"KEY1":"KEY2"; Fnt& f=W(c,key,F18)+6+W(c,s,F18)<=room?F18:F16; const int kw=W(c,key,f),w=kw+5+W(c,s,f),l=a==L?x:a==R_?x-w:x-w/2; T(c,l,cy+mid(f),key,f,YEL); T(c,l+kw+5,cy+mid(f),s,f,FG); return w; }
static Spot webCard(bool tall){ return tall?Spot{0,HD,PW,PW,0}:Spot{36,0,135,135,0}; }   // het witte vlak met de code
static void webCode(Cv& c,const Ui& u){ const bool tall=c.height()>c.width(); const Spot q=webCard(tall); R(c,q.x,q.y,q.w,q.h,0xFFFFFF); c.qrcode(u.webUrl,q.x+15,q.y+15,105,1); const char *t=webName(u.webFor),*on_=phoneOn(),*help=TR("hulp","help","info");
  if(tall){ char b[64]; snprintf(b,sizeof b,"%s %s",on_,u.linkNet); Tmid(c,PC,177,t,PT,{&F20,&F18,&F16},FG,C_,BG); if(W(c,b,F16)>PT) TF(c,PC,201,u.linkNet,F16,MUT,PT,C_); else T(c,PC,201,b,F16,MUT,C_);   /* de naam van het netwerk is waar het om gaat */ TF(c,PC,217,u.linkIp,F16,FG,PT,C_); keyTip(c,PX,231,1,help,55); keyTip(c,PR,231,2,stopTxt(),55,R_); return; }
  const int x=176,w=62; const int y=wrap(c,x,17,t,fitWord(c,t,w,F18,F16),FG,w,15,L,2)-15,g=y>17?17:21; Tmid(c,x,y+g-6,on_,w,{&F16},MUT,L,BG); TF(c,x,y+g+14,u.linkNet,F16,FG,w); char a[16]; snprintf(a,sizeof a,"%s",u.linkIp); char* d=strchr(a,'.'); if(d) d=strchr(d+1,'.'); const int z=y+g+14+(y>17?17:21); if(d){ T(c,x,z+14,d+1,F16,FG); d[1]=0; } T(c,x,z,a,F16,FG);
  keyTip(c,x,107,1,help,w); keyTip(c,x,124,2,stopTxt(),w); }
static void tickFoot(Cv& c,const char* s){ const bool tall=c.height()>c.width(); const SetBox b=setBox(tall); const int y=b.name+b.pitch; Fnt& f=fit(c,s,b.w-18,{&F18,&F16}); const int x=tall?PC-(W(c,s,f)+18)/2:45; seg(c,x+1,y,x+5,y+4,1.4f,OK); seg(c,x+5,y+4,x+12,y-5,1.4f,OK); T(c,x+18,y+mid(f),s,f,OK); }
static void handover(Cv& c,const Ui& u){ const bool tall=c.height()>c.width(); const SetBox b=setBox(tall); const Spot p=setPill(tall); c.fillScreen(K(c,BG)); setBar(c,u); if(u.webState==WEB_CODE){ webCode(c,u); return; }
  auto tip=[&](int k,const char* s){ keyTip(c,b.at,b.name+b.pitch,k,s,b.w,b.al); }; const char* own=tall?TR("StickDesk-wifi","StickDesk Wi-Fi","Wi-Fi StickDesk"):TR("Via wifi van StickDesk","Use StickDesk's Wi-Fi","Przez Wi-Fi StickDesk"); char q[64];
  switch(u.webState){
    case WEB_CONN: { const int a=u.ms?(int)(72+28*cosf(u.ms/230.f)):100; setHead(c,u.webLost?TR("Wifi weggevallen","Wi-Fi lost","Utracono Wi-Fi"):webName(u.webFor)); setBtn(c,p,TR("Verbinden…","Connecting…","Łączenie…"),BTN,mix(BTN,FG,a),false); tip(2,stopTxt()); break; }   // de letters ademen zolang hij zoekt
    case WEB_NONE: setHead(c,TR("Geen bekende wifi","No known Wi-Fi","Brak znanego Wi-Fi")); setBtn(c,p,own,FILL,on(FILL),true); tip(2,stopTxt()); break;
    case WEB_HELP: if(tall){ snprintf(q,sizeof q,"%s?",u.linkNet); setHead(c,phoneOn(),-6); Tmid(c,b.at,b.name+18,q,b.w,{&F25,&F20,&F18,&F16},FG,b.al,BG); } else { snprintf(q,sizeof q,"%s %s?",phoneOn(),u.linkNet); setHead(c,q); } setBtn(c,p,own,FILL,on(FILL),true); tip(2,tall?TR("terug","back","wróć"):TR("terug naar de code","back to the code","wróć do kodu")); break;
    default: { const bool s=u.webState==WEB_SAVED; const int k=s?u.webLast:u.webFor; setHead(c,s?SET_NAMES[k]:webName(k)); setBtn(c,p,s&&k==SET_NETS&&u.webNew[0]?u.webNew:setNow(u,k),FILL,on(FILL),false); tickFoot(c,s?TR("Opgeslagen","Saved","Zapisano"):TR("Op je telefoon","On your phone","Na telefonie")); const char* done=TR("klaar","done","gotowe"); if(tall) keyTip(c,PC,186,1,done,b.w,C_); else keyTip(c,b.at+b.w,b.name+b.pitch,1,done,76,R_); } } }
