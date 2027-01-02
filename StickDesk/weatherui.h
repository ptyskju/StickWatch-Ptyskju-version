// Het weer, liggend en staand. Hoort bij ui.cpp en wordt alleen daar ingevoegd.
// Een hond loopt door een landschap in de kleur van de temperatuur, boven een strook met de komende uren. Zijn kleren volgen de afgeronde temperatuur in °C.
#pragma once

// ---- Plaatjes ------------------------------------------------------------------
// Een teken is een beeldpunt, zie pxCol(). Vacht: o rand, b basis, l licht, s schaduw, e oor, E schaduw van het oor, n zwart, w glans, c halsband, y penning.
// Trui: G basis, H licht, D donker, O rand. Jas: Y basis, Z licht, X donker, R reflecterend, K rand. De kleren gaan over de hond heen.
struct Spr { uint8_t w,h; const char* px; };
static const Spr SP_WALK_A={34,29,
  "......................ooooo......."
  "....................oobbbbbo......"
  "...................obbbbbbbbo....."
  "...................obbbbbbbbbo...."
  "..................ooobbbbbwnbo...."
  ".................oeeeobbbbnnbooo.."
  "oo...............oeeeobbbbbbbllnn."
  "obo.............oeeeEobbbbbllllnno"
  "obbo............oeeeEobbbblllllllo"
  ".obbo...........oeeEEobbbbllooooo."
  ".obbbo..........oeEEobbbbbllllo..."
  "..obbbo..........ooobcbbbboooo...."
  "...obbbboooooooooobbbcccbbo......."
  "....obbbbbbbbbbbbbbbbbccyco......."
  ".....obbbbbbbbbbbbbbbbbbbbbo......"
  ".....obbbbbbbbbbbbbbbbbbbbbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbsbbblbbo......"
  ".....obbbbbbsssssssssbbbbbo......."
  ".....obbbbbsoooooooosbbbbbo......."
  "....obbbbbsso......obbbbbso......."
  "....obbbbosso......obbbbosso......"
  "...obbbbo.osso....obbbbo.osso....."
  "...obbbo...osso...obbbo...osso...."
  "...obbbo...osso...obbbo...osso...."
  "...ollbbo..olsso..ollbbo..olsso..."
  "...oooooo..ooooo..oooooo..ooooo..."};
static const Spr SP_WALK_B={34,29,
  "......................ooooo......."
  "....................oobbbbbo......"
  "...................obbbbbbbbo....."
  "...................obbbbbbbbbo...."
  "..................ooobbbbbwnbo...."
  ".................oeeeobbbbnnbooo.."
  "oo...............oeeeobbbbbbbllnn."
  "obo.............oeeeEobbbbbllllnno"
  "obbo............oeeeEobbbblllllllo"
  ".obbo...........oeeEEobbbbllooooo."
  ".obbbo..........oeEEobbbbbllllo..."
  "..obbbo..........ooobcbbbboooo...."
  "...obbbboooooooooobbbcccbbo......."
  "....obbbbbbbbbbbbbbbbbccyco......."
  ".....obbbbbbbbbbbbbbbbbbbbbo......"
  ".....obbbbbbbbbbbbbbbbbbbbbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbbbbbllbo......"
  ".....obbbbbbbbbbbbbbsbbblbbo......"
  ".....obbbbbbsssssssssbbbbbo......."
  ".....obbbbbsoooooooosbbbbbo......."
  ".....osbbbso.......osbbbbo........"
  "......obbbso.......osbbbo........."
  "......obbbso........obbbo........."
  "......osbbo.........obbbo........."
  "......osbbo.........obbbo........."
  "......ollbbo........ollbbo........"
  "......oooooo........oooooo........"};
static const Spr SP_WALK_SWEATER={34,29,
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".........OOOOOOOOOOO.............."
  "........OHDGGGGGGGGGHOO..........."
  "........ODHGGDGGGDGGGHDHDHO......."
  "........OHDGGGGGGGGGGGHHHGO......."
  "........ODHGDGGGDGGGDGGGDGO......."
  "........OHDGGGGGGGGGGGGGGGO......."
  "........ODHGGDGGGDGGGDGGGDO......."
  "........OHDGGGGGGGGGGGGGGGO......."
  "........OODDDDDDDDDDDGGGGO........"
  "..........OOOOOOOOOODGGGGO........"
  "...................OHDHDHO........"
  "...................OOOOOOO........"
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."};
static const Spr SP_WALK_JACKET={34,29,
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".................................."
  ".........KKKKKKKKKKKK............."
  "........KZZZXZZZXZZZXHHKy........."
  ".......KYYYYXYYYXYYYXYHHHHK......."
  ".......KYYYYXYYYXYYYXYYYXYK......."
  ".......KYYYYXYYYXYYYXYYYXYK......."
  ".......KYYYYXYYYXYYYXYYYXYK......."
  ".......KYYYYXYYYXYYYXYYYXYK......."
  ".......KRRRRRRRRRRRRYYYYXYK......."
  ".......KXXXXXXXXXXXXYYYYXXK......."
  "........KKKKKKKKKKKKYYYYXK........"
  "...................KRRRRRK........"
  "...................KXXXXXK........"
  "...................KKKKKKK........"
  ".................................."
  ".................................."
  ".................................."
  ".................................."};
// Dezelfde hond en kleren voor de wijzerplaten, kleiner overgetekend: verkleinen door de computer maakt er een vlek van. Verander je hierboven iets, doe het dan ook hier.
static const Spr SP_MINI_A={25,22,
  "................ooooo...."
  "..............oobbbbbo..."
  ".............obbbbbbbbo.."
  "............ooobbbbwnbo.."
  "...........oeeeobbbnnboo."
  "oo.........oeeEobbbbbllnn"
  "obo........oeeEobbbblllnn"
  ".obo.......oeEEobbbllooo."
  ".obbo......oEEobbbbblllo."
  "..obbo......oobcbbbooo..."
  "...obbooooooobbbcccbbo..."
  "....obbbbbbbbbbbbbcyco..."
  "....obbbbbbbbbbbbbbbbo..."
  "....obbbbbbbbbbbbbbllo..."
  "....obbbbbbbbbbbbbbllo..."
  "....obbbbbbbbbbbsbbllo..."
  "....obbbbsssssssbbbbo...."
  "....obbbsoooooosbbbbo...."
  "...obbboso....obbboso...."
  "..obbbo.oso..obbbo.oso..."
  "..olbbo.olso.olbbo.olso.."
  "..ooooo.oooo.ooooo.oooo.."};
static const Spr SP_MINI_B={25,22,
  "................ooooo...."
  "..............oobbbbbo..."
  ".............obbbbbbbbo.."
  "............ooobbbbwnbo.."
  "...........oeeeobbbnnboo."
  "oo.........oeeEobbbbbllnn"
  "obo........oeeEobbbblllnn"
  ".obo.......oeEEobbbllooo."
  ".obbo......oEEobbbbblllo."
  "..obbo......oobcbbbooo..."
  "...obbooooooobbbcccbbo..."
  "....obbbbbbbbbbbbbcyco..."
  "....obbbbbbbbbbbbbbbbo..."
  "....obbbbbbbbbbbbbbllo..."
  "....obbbbbbbbbbbbbbllo..."
  "....obbbbbbbbbbbsbbllo..."
  "....obbbbsssssssbbbbo...."
  "....obbbsoooooosbbbo....."
  ".....obbso.....obbbo....."
  ".....osbbo......obbo....."
  ".....olbbo......olbbo...."
  ".....ooooo......ooooo...."};
static const Spr SP_MINI_SWEATER={25,22,
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  ".......OOOOOOOO.........."
  "......OHGGGGGGGGOO......."
  "......ODGGDGGDGGDHDHDO..."
  "......OHGGGGGGGGGGHHGO..."
  "......ODGDGGDGGDGGDGDO..."
  "......OHGGGGGGGGGGGGGO..."
  "......OODDDDDDDDGGGGO...."
  "........OOOOOOOODHDHO...."
  "...............OOOOOO...."
  "........................."
  "........................."
  "........................."};
static const Spr SP_MINI_JACKET={25,22,
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  "........................."
  ".......KKKKKKKKK........."
  "......KZZXZZXZZXHHK......"
  ".....KYYYXYYXYYXYYHHHK..."
  ".....KYYYXYYXYYXYYXYXK..."
  ".....KYYYXYYXYYXYYXYXK..."
  ".....KRRRRRRRRRRYYXYXK..."
  ".....KXXXXXXXXXXYYXYK...."
  "......KKKKKKKKKKRRRRK...."
  "...............KKKKKK...."
  "........................."
  "........................."
  "........................."};
static const Spr SP_SUN={14,15,
  "......yy......"
  "......yy......"
  ".y....yy....y."
  "..y........y.."
  "....yyyyyy...."
  "...yywwyyyy..."
  "...ywyyyyyy..."
  "yy.ywyyyyyy.yy"
  "yy.yyyyyyyy.yy"
  "...yyyyyyyy..."
  "....yyyyyy...."
  "..y........y.."
  ".y....yy....y."
  "......yy......"
  "......yy......"};
static const Spr SP_MOON={10,11,
  "....mmmm.."
  "..mmm....."
  ".mmm......"
  ".mmm......"
  "mmm......."
  "mmm......."
  "mmmm......"
  ".mmmm...m."
  ".mmmmmmmm."
  "..mmmmmm.."
  "....mm...."};
static const Spr SP_CLOUD={22,9,
  "........wwww.........."
  ".......wwwwwwww......."
  "...www.wwwwwwwww......"
  "..wwwwwwwwwwwwwwwww..."
  ".wwwwwwwwwwwwwwwwwwww."
  "wwwwwwwwwwwwwwwwwwwwww"
  "wwwwwwwwwwwwwwwwwwwwww"
  ".vvvvvvvvvvvvvvvvvvvv."
  "..vvvvvvvvvvvvvvvvvv.."};
static const Spr SP_BOLT={6,9,
  "...yyy"
  "..yyy."
  ".yyy.."
  "yyyyyy"
  "..yyy."
  ".yyy.."
  ".yy..."
  "yy...."
  "y....."};

// ---- Kleuren -------------------------------------------------------------------
// Acht stappen, van onder de -10 tot vanaf 30 °C, voor elk thema apart gemengd.
enum { BANDS=8 }; static int band(int t){ static const int8_t e[BANDS-1]={-10,0,6,12,18,24,30}; int i=0; while(i<BANDS-1&&t>=e[i]) i++; return i; }
static const uint32_t RAMP[THEME_COUNT][BANDS]={
 {0x4E3FA8,0x2C5FC4,0x7CC4F2,0x6CCDBE,0x9BD46A,0xF2C230,0xFF9140,0xC2301C},   // Origineel
 {0x5320D6,0x2B4DF0,0x2BB4FF,0x2BE4D4,0x5CF58F,0xF6F36B,0xFF9A3D,0xFF3D7A},   // Neon
 {0x2C3587,0x1A5C9E,0x63B8EA,0x35D6C4,0x86E0A8,0xD6EB9A,0xF4BE76,0xFF7D66},   // Zee
 {0x47508A,0x33667F,0x93C6D2,0x7FC2A0,0xA4D65E,0xDCCB58,0xE3984A,0xA83F22},   // Bos
 {0x3E2C6B,0x5C3F8C,0xA395DA,0xCDA2C4,0xEDB592,0xFFC93C,0xFF7A1A,0xC22F0B},   // Vuur
 {0xB9B2EE,0x9FBBF2,0xAEDAF3,0xA9DFD2,0xC6E3A2,0xF6E088,0xF8BE82,0xF19C8C},   // Papier
 {0x0C0000,0x140302,0x1C0403,0x240604,0x2D0705,0x370906,0x420B07,0x4E0E09},   // Nachtrood: warmer is iets lichter, maar donker genoeg voor de nacht
 {0,0,0,0,0,0,0,0},                                                           // Zwart-wit: blijft zwart
 {0x6A4A9C,0x5A74DC,0x99B4FF,0x9AD0D0,0xBBD996,0xFFCC66,0xFF9A2E,0xE8674A},
 {0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C,0x9DC51C}};  // LCARS
static int cel(int t){ return (int)lroundf(t/10.f); }   // tienden naar hele graden, zoals op het scherm
static bool mono(){ return th==&THEMES[7]||old(); }
static uint32_t tempCol(int t){ return RAMP[th-THEMES][band(cel(t))]; }
static uint32_t chip(int t){ if(old()) return BG; static const uint8_t g[BANDS]={18,24,30,38,46,56,68,82}; return th->one?mix(BG,FG,g[band(cel(t))]):tempCol(t); }   // voor kleuren naast elkaar; Zwart-wit en Nachtrood verschillen daar in helderheid
static float wlum(uint32_t v){ float o=0; static const float f[3]={.0722f,.7152f,.2126f}; for(int k=0;k<3;k++){ float q=(v>>k*8&255)/255.f; o+=f[k]*(q<=.04045f?q/12.92f:powf((q+.055f)/1.055f,2.4f)); } return o; }
static float contrast(uint32_t a,uint32_t b){ float x=wlum(a)+.05f,y=wlum(b)+.05f; return x>y?x/y:y/x; }
static uint32_t wink(uint32_t v){ return contrast(v,BG)>=contrast(v,FG)?BG:FG; }   // nauwkeuriger dan on(): deze vlakken liggen dichter bij de grens
static uint32_t seam(){ return old()?FG:mono()?BG:0x101418; }   // naad tussen balk, landschap en uren, want de balk kan dezelfde kleur hebben als het weer
static uint32_t pxCol(char ch){ uint32_t v; switch(ch){
  case 'o': v=0x4A2E14; break; case 'b': v=0xE9C27C; break; case 'l': v=0xF8E4B8; break; case 's': v=0xC8944E; break; case 'e': v=0xCF9548; break; case 'E': v=0xA86F30; break; case 'n': v=0x1E1410; break; case 'w': v=0xFFFFFF; break; case 'c': v=0xC8372D; break; case 'y': v=0xFFD24A; break;
  case 'G': v=0x8F979F; break; case 'H': v=0xBAC1C7; break; case 'D': v=0x69717A; break; case 'O': v=0x30353B; break; case 'Y': v=0xD9291C; break; case 'Z': v=0xF2574A; break; case 'X': v=0xA5190F; break; case 'R': v=0xF2F6F8; break; case 'K': v=0x3E0B08; break; case 'm': v=0xF4F1EA; break; default: v=0xC9D6DE; }
  if(th->one){ int l=((v>>16)*30+(v>>8&255)*59+(v&255)*11)/255; if(old()) return ch=='y'||ch=='m'?mix(BG,FG,50):strchr("oblseEnwcGHDOYZXRK",ch)?l<38?FG:l<72?mix(BG,FG,50):BG:FG; v=mix(BG,FG,l<14&&mono()?14:l); } return v; }
static void spr(Cv& c,const Spr& s,int x,int y,int32_t one=-1,int z=2){ const char* p=s.px; for(int j=0;j<s.h;j++) for(int i=0;i<s.w;){ const char ch=p[i+j*s.w]; int n=1; while(i+n<s.w&&p[i+n+j*s.w]==ch) n++; if(ch!='.') R(c,x+i*z,y+j*z,n*z,z,one>=0?(uint32_t)one:pxCol(ch)); i+=n; } }   // z keer vergroot
// De hond, aangekleed voor de temperatuur. De app Weer (groot) en de wijzerplaten (klein) kiezen zijn kleren allebei hier, dus hij draagt overal hetzelfde.
struct Dog { const Spr *a,*b,*sweater,*jacket; int z; };
static const Dog BIG={&SP_WALK_A,&SP_WALK_B,&SP_WALK_SWEATER,&SP_WALK_JACKET,2},MINI={&SP_MINI_A,&SP_MINI_B,&SP_MINI_SWEATER,&SP_MINI_JACKET,1};
static void dressed(Cv& c,int x,int y,const Dog& d,const Ui& u){ const int t=cel(u.wx.t); spr(c,u.ms/DOG_STEP&1?*d.b:*d.a,x,y,-1,d.z); if(t<=5) spr(c,t<0?*d.jacket:*d.sweater,x,y,-1,d.z); }
static void walk(Cv& c,int x,int gy,const Ui& u){ dressed(c,x,gy-54+2*(u.ms/DOG_STEP&1),BIG,u); }   // poten op gy
// Op een wijzerplaat: midden op mid, poten net boven foot. Zonder weer weet hij niet wat hij aan moet: dan alleen zijn omtrek, in kleur none.
static void dog(Cv& c,const Ui& u,int mid,int foot,uint32_t none){ const int x=mid-SP_MINI_A.w/2,y=foot-SP_MINI_A.h; if(u.wxState==WXS_OK) dressed(c,x,y,MINI,u); else spr(c,SP_MINI_A,x,y,none,1); }

// Tekstwolkje van de hond na een verzoek om nieuw weer: puntjes zolang het ophalen loopt, dan een vinkje of kruisje. x en gy als bij walk(); de punt wijst naar zijn bek, met wat lucht ertussen, en gaat met zijn stappen mee. Rechts van x is 119 pixels nodig.
static void mark(Cv& c,int bx,int by,const Ui& u){ const uint32_t wit=mono()?FG:0xFFFFFF,ink=mono()?BG:0x101418; c.fillSmoothRoundRect(bx,by,36,25,9,K(c,wit)); const int m=bx+18,n=by+12;
  if(u.wxMark==WXM_BUSY){ const int at=u.ms?u.ms/250%3:1; for(int i=0;i<3;i++) c.fillSmoothCircle(m-9+i*9,n,i==at?4:3,K(c,i==at?ink:mix(wit,ink,45))); return; }
  const uint32_t k=th->one?ink:u.wxMark==WXM_OK?0x1C7340:0xC22733;
  if(u.wxMark==WXM_OK){ seg(c,m-7,n,m-2,n+5,1.6f,k); seg(c,m-2,n+5,m+7,n-5,1.6f,k); } else { seg(c,m-5,n-5,m+5,n+5,1.6f,k); seg(c,m+5,n-5,m-5,n+5,1.6f,k); } }
static void say(Cv& c,int x,int gy,const Ui& u){ if(!u.wxMark) return; const int bx=x+83,by=gy-64; c.fillTriangle(bx+4,by+15,bx+16,by+22,x+77,gy-54+2*(u.ms/DOG_STEP&1)+20,K(c,mono()?FG:0xFFFFFF)); mark(c,bx,by,u); }

// ---- Getallen ------------------------------------------------------------------
static int deg(const Ui& u,int t){ return u.fahr?(int)lroundf(t*.18f+32):cel(t); }
static void degTxt(char* b,const Ui& u,int t){ const int v=deg(u,t); sprintf(b,"%s%d°",v<0?"−":"",abs(v)); }
// De temperatuur in het groot. Minteken en gradenteken zijn getekend, want de cijferletters hebben geen gradenteken en maar een klein minteken. Geeft de breedte.
static int num(Cv& c,int x,int y,int v,Fnt& f,int h,uint32_t ink,Al a=L,bool draw=true){
  char b[8]; sprintf(b,"%d",abs(v)); const int mw=v<0?h*26/100:0,mg=v<0?h*8/100+1:0,w=W(c,b,f),r=(h*12+50)/100,rt=(h*5+50)/100,dg=h*4/100+1,all=mw+mg+w+dg+2*r+1;
  if(!draw) return all; if(a==C_) x-=(all-(v<0?0:dg+r))/2; else if(a==R_) x-=all; if(old()) R(c,x-4,y-h-4,all+8,h+8,BG);   // geen sneeuw tegen de cijfers
  if(v<0){ if(old()) block(c,x,y-h/2-h*5/100,mw/3,h>60?3:2,3,FG); else R(c,x,y-h/2-h*5/100,mw,h*11/100+1,ink); } T(c,x+mw+mg,y,b,f,ink); if(old()){ const int n=h>60?5:4,X=x+mw+mg+w+dg,Y=y-h; block(c,X,Y,n,1,3,FG); block(c,X,Y+n*3-3,n,1,3,FG); block(c,X,Y+3,1,n-2,3,FG); block(c,X+n*3-3,Y+3,1,n-2,3,FG); } else c.fillArc(x+mw+mg+w+dg+r,y-h+r,r-rt,r,0,360,K(c,ink)); return all; }

// ---- Balk en landschap ------------------------------------------------------------
struct Box { int x0,y0,x1,y1,gy; int w() const { return x1-x0; } };   // het landschap, met de grond op gy
// Lucht, heuvels, grond en wat er valt. u.ms is 0 als Beweging uit staat: dan staat alles stil.
static void scene(Cv& c,const Ui& u,const Box& a){ const WxNow& w=u.wx; const uint32_t bg=tempCol(w.t),hz=th->one?mix(bg,FG,mono()?0:6):mix(bg,0xFFFFFF,wlum(wink(bg))>.5f?16:42); const float t=u.ms/1000.f; const int H=a.gy-a.y0,WI=a.w();
  for(int i=0;i<5;i++) R(c,a.x0,a.y0+H*i/5,WI,H/5+1,mix(bg,hz,i*25)); const uint32_t far=th->one?mix(BG,FG,9):mix(hz,bg,70),near=th->one?mix(BG,FG,14):mix(bg,0x101418,16);
  for(int x=a.x0;x<a.x1;x+=2){ int h=(int)(16+6*sinf((x+t*4)*.031f)+4*sinf((x+t*4)*.013f+2)),g=(int)(5+4*sinf((x+t*9)*.045f+1)+3*sinf((x+t*9)*.021f)); R(c,x,a.gy-h,2,h,far); R(c,x,a.gy-g,2,g,near); }
  const bool snow=w.c==WX_SNOW; const uint32_t gr=snow?(th->one?mix(BG,FG,mono()?82:24):0xEEF4F8):th->one?mix(BG,FG,mono()?20:12):mix(bg,0x14181C,62),tuft=mix(gr,th->one&&!snow?FG:bg,45); R(c,a.x0,a.gy,WI,a.y1-a.gy,gr);
  for(int i=0;i<8;i++){ const int S=WI+20,x=a.x0-10+(int)fmodf(i*37+S*2-fmodf(u.ms*.026f,S),S); if(x>=a.x0) R(c,x,a.gy+2+(i%2)*3,6,2,tuft); }
  if(snow) for(int i=0;i<30;i++){ const uint32_t q=rnd(i*131+9); const int y=(int)fmodf((q>>8)%H+t*(14+i%3*7),H),x=(q%WI+(int)(sinf(t+i)*4)+WI)%WI,s=i%3?2:4; R(c,a.x0+(x&~1),a.y0+(y&~1),s,s,mix(bg,th->one?FG:0xFFFFFF,62)); }
  if(w.c==WX_DRIZZLE||w.c==WX_RAIN||w.c==WX_STORM){ const uint32_t k=th->one?mix(BG,FG,60):mix(bg,contrast(bg,0x1B4F9C)>contrast(bg,0xDDF1FF)?0x1B4F9C:0xDDF1FF,75); for(int i=0;i<(w.c==WX_DRIZZLE?16:34);i++){ const uint32_t q=rnd(i*77+5); const int y=(int)fmodf((q>>8)%H+t*(90+i%3*20),H),x=(q%(WI+20)-y/4+WI*2)%WI; R(c,a.x0+(x&~1),a.y0+(y&~1),2,6,k); } } }
static void sky(Cv& c,const Ui& u,int x,int y){ const WxNow& w=u.wx; const int dx=(int)(sinf(u.ms/1000.f*.3f)*4)&~1; const bool dark=w.c==WX_STORM||w.c==WX_RAIN||w.c==WX_DRIZZLE; const Spr& orb=w.night?SP_MOON:SP_SUN; const int32_t grey=old()?(int32_t)FG:!dark?-1:th->one?(int32_t)mix(BG,FG,45):0x7D8893;
  if(w.c==WX_CLEAR){ spr(c,orb,x+10,y,w.night||band(cel(w.t))!=5||th->one?-1:0xFFF6D0); return; }   // lichter op het gele vlak
  if(w.c==WX_PARTLY) spr(c,orb,x+22,y-2); else spr(c,SP_CLOUD,x+30-dx,y-2,grey); spr(c,SP_CLOUD,x+dx,y+10,grey); if(w.c==WX_STORM) spr(c,SP_BOLT,x+20+dx,y+28); }
static void strip(Cv& c,const Ui& u,int x0,int x1,int y,int h,int n){ R(c,x0,y-2,x1-x0,h+2,seam()); Fnt* f=&F20; for(int i=0;i<n;i++){ char b[10]; degTxt(b,u,u.wx.next[i]); while(f!=&F16&&W(c,b,*f)>(x1-x0)/n-4) f=f==&F20?&F18:&F16; }   // een lettergrootte voor alle uren, en elk uur in zijn eigen kleur: boven het uur, onder de temperatuur
  for(int i=0;i<n;i++){ const int a=x0+(x1-x0)*i/n+(i?1:0),z=x0+(x1-x0)*(i+1)/n,m=(a+z)/2; const uint32_t v=chip(u.wx.next[i]),q=wink(v); char b[10]; R(c,a,y,z-a,h,v); sprintf(b,"%d",H12(u,(u.now.tm_hour+1+i)%24)); T(c,m,y+14,b,F16,q,C_); degTxt(b,u,u.wx.next[i]); T(c,m+1,y+h-3,b,*f,q,C_); } }

// ---- De schermen -----------------------------------------------------------------
static void wxText(char* b,size_t n,const Ui& u){ const WxNow& w=u.wx; const char* s; switch(w.c){ case WX_CLEAR: s=w.night?TR("Helder","Clear","Bezchmurnie"):TR("Zonnig","Sunny","Słonecznie"); break; case WX_PARTLY: s=TR("Half bewolkt","Partly cloudy","Trochę chmur"); break; case WX_CLOUDY: s=TR("Bewolkt","Cloudy","Pochmurno"); break; case WX_FOG: s=TR("Mist","Fog","Mgła"); break; case WX_DRIZZLE: s=TR("Lichte regen","Light rain","Lekki deszcz"); break; case WX_RAIN: s=TR("Regen","Rain","Deszcz"); break; case WX_SNOW: s=TR("Sneeuw","Snow","Śnieg"); break; default: s=TR("Onweer","Thunderstorm","Burza"); }
  if(u.wxBusy&&!u.wxMark) snprintf(b,n,"%s…",s); else if(w.old) snprintf(b,n,"%s · %d:%02d",s,H12(u,w.atH),w.atM); else snprintf(b,n,"%s",s); }   // met de tijd erbij: zo oud zijn de gegevens
static bool wxNone(const Ui& u,const char*& a,const char*& b){ switch(u.wxState){   // nog geen weer om te laten zien
    case WXS_PLACE: a=TR("Waar ben je?","Where are you?","Gdzie jesteś?"); b=TR("Vul je plaats in met je telefoon","Enter your location with your phone","Wpisz położenie telefonem"); return true;
    case WXS_PAIR: a=TR("Geen wifi","No Wi-Fi","Brak Wi-Fi"); b=TR("Voeg je netwerk toe met je telefoon","Add your network with your phone","Dodaj swoją sieć telefonem"); return true;
    case WXS_WAIT: a=TR("Weer ophalen…","Getting weather…","Pobieram…"); b=TR("een paar seconden","a few seconds","kilka sekund"); return true;
    case WXS_FAIL: a=TR("Niet gelukt","Didn't work","Nie udało się"); b=TR("Druk op KEY1 om het opnieuw te proberen","Press KEY1 to try again","Naciśnij KEY1, aby spróbować ponownie"); return true; default: return false; } }
// ---- Dag, gevoel, wind en neerslag -------------------------------------------------------
// Een groot getal, een advies en een feit, op een vlak waarvan de kleur zegt hoe erg het is. De kleuren zijn die van de temperatuur, dus elk thema heeft de zijne.
int wxStep(const WxNow& w,int page,int dir){ do page=(page+dir+WXP_COUNT)%WXP_COUNT; while(page&&!(w.has>>page&1)); return page; }
static int windIn(const Ui& u,int kmh){ return u.windUnit==WU_MS?(int)lroundf(kmh/3.6f):u.windUnit==WU_MPH?(int)lroundf(kmh/1.609344f):kmh; }
static void pageIcon(Cv& c,int m,int x,int y,bool snow,uint32_t k,uint32_t b){   // 28 x 28
  if(old()){ oico(c,x+14,y+14,m==WXP_FEEL?PX_FEEL:m==WXP_DAY?PX_DAY:m==WXP_WIND?PX_WIND:snow?PX_FLAKE:PX_DROP,1,k); return; }
  if(m==WXP_FEEL){ seg(c,x+14,y+6,x+14,y+19,4.5f,k); c.fillSmoothCircle(x+14,y+21,7,K(c,k)); seg(c,x+14,y+7,x+14,y+19,1.6f,b); c.fillSmoothCircle(x+14,y+21,4,K(c,b)); seg(c,x+14,y+14,x+14,y+20,1.4f,k); c.fillSmoothCircle(x+14,y+21,2,K(c,k)); }
  else if(m==WXP_DAY){ c.fillTriangle(x+14,y+2,x+5,y+12,x+23,y+12,K(c,k)); c.fillTriangle(x+14,y+26,x+5,y+16,x+23,y+16,K(c,k)); }
  else if(m==WXP_WIND){ seg(c,x+3,y+10,x+18,y+10,1.3f,k); c.fillArc(x+18,y+6,3,5,-90,90,K(c,k)); c.fillArc(x+18,y+6,3,5,180,270,K(c,k)); seg(c,x+3,y+15,x+24,y+15,1.3f,k); seg(c,x+6,y+20,x+16,y+20,1.3f,k); c.fillArc(x+16,y+24,3,5,-90,90,K(c,k)); }
  else if(snow){ for(int i=0;i<3;i++){ const float a=i*(float)M_PI/3+(float)M_PI/6,X=cosf(a)*11,Y=sinf(a)*11; seg(c,x+14-X,y+14-Y,x+14+X,y+14+Y,1.3f,k); } }
  else { c.fillSmoothCircle(x+14,y+17,8,K(c,k)); c.fillTriangle(x+14,y+1,x+7,y+13,x+21,y+13,K(c,k)); } }
static void pageBar(Cv& c,const Ui& u,bool snow=false){ if(old()){ const bool tall=c.height()>c.width(); R(c,0,0,tall?PW:38,tall?32:135,BG); orail(c,u,-2); if(u.wxPage==WXP_MAIN) wxIcon(c,tall?5:4,tall?2:5,tall?26:28,u.wx.c,u.wx.night,FG,BG); else pageIcon(c,u.wxPage,tall?5:4,tall?1:5,snow,FG,BG); return; } const uint32_t col=th->m[3],k=on(col); char h[4],m[4],b[8]; hhmm(h,m,u); const bool tall=c.height()>c.width();   // dezelfde balk als in de andere apps; de stippen komen van uiDraw
  if(tall){ R(c,0,0,PW,HD,col); R(c,0,HD,PW,2,seam()); sprintf(b,"%s:%s",h,m); T(c,PR,22,b,F20,k,R_); } else { R(c,0,0,36,135,col); R(c,36,0,2,135,seam()); T(c,18,106,h,D23,k,C_); T(c,18,127,m,D23,k,C_); }
  if(u.wxPage==WXP_MAIN) wxIcon(c,tall?2:4,tall?2:5,tall?26:28,u.wx.c,u.wx.night,k,col); else pageIcon(c,u.wxPage,tall?2:4,tall?1:5,snow,k,col); }
// De hoogste en laagste temperatuur van vandaag, elk op een vlak in de eigen kleur.
static const char* dayTip(const WxNow& w){ const int h=cel(w.hi),l=cel(w.lo); return h>=30?TR("Drink genoeg water","Drink some water","Pij dużo wody"):h<0?TR("De hele dag vorst","Freezing all day","Mróz cały dzień"):l<0?TR("Pas op voor gladheid","Watch out for ice","Uważaj na lód"):h-l>=12?TR("Kleed je in laagjes","Dress in layers","Weź coś na wierzch"):h-l<=4?TR("Weinig verschil","Hardly any change","Prawie bez zmian"):TR("Een gewone dag","Nothing unusual","Dzień jak co dzień"); }
static void dayFact(const Ui& u,char* b,size_t n,bool tall){ const WxNow& w=u.wx; char a[12]; if(w.old) sprintf(a,"%d:%02d",H12(u,w.atH),w.atM); else degTxt(a,u,w.t); const char* f=w.old?tall?TR("Stand van %s","As of %s","Stan z %s"):"%s":TR("Nu %s","Now %s","Teraz %s"); const int q=snprintf(b,n,f,a); if(!tall) snprintf(b+q,n-q," · %s",dayTip(w)); }
static void dayPage(Cv& c,const Ui& u){ const bool tall=c.height()>c.width(); const uint32_t low=old()?BG:th->one?mix(BG,FG,mono()?18:4):0x101418,txt=th->one?FG:0xF4F1EA; char f[64]; R(c,tall?0:38,32*tall,PW+67*!tall,240,seam());
  for(int i=0;i<2;i++){ const int t=i?u.wx.lo:u.wx.hi,x=tall?0:38+i*102,y=tall?32+i*81:0,w=tall?PW:100,m=x+w/2; const uint32_t v=chip(t),q=wink(v); R(c,x,y,w,tall?79:104,v); T(c,m,y+(tall?19:26),i?TR("Laagste","Low","Najniższa"):TR("Hoogste","High","Najwyższa"),F20,q,C_); num(c,m,y+(tall?75:86),deg(u,t),Z0M,49,q,C_); }
  dayFact(u,f,sizeof f,tall); if(tall){ R(c,0,192,PW,48,low); Tfit(c,PX,210,dayTip(u.wx),PT,{&F20,&F18,&F16},txt); Tfit(c,PX,232,f,PT,{&F18,&F16},txt); if(u.wxMark) mark(c,95,214,u); } else { R(c,38,104,202,31,low); if(old()) R(c,45,104,187,1,LINE); Tfit(c,46,126,f,188,{&F20,&F18,&F16},txt); if(u.wxMark) mark(c,200,107,u); }
  pageBar(c,u); }
struct Say { const char *name,*unit,*tip; char fact[56],brief[40]; int v; uint8_t b; bool snow; };   // name: wat het getal is, voluit; brief: het feit voor het smalle, staande scherm; b: stap in RAMP
static void pageText(const Ui& u,Say& s){ const WxNow& w=u.wx; char a[12],b[12]; s.snow=false; s.unit="";
  if(u.wxPage==WXP_FEEL){ const int f=cel(w.feel),d=f-cel(w.t); s.name=TR("Voelt als","Feels like","Odczuwalna"); s.v=deg(u,w.feel); s.b=band(f);
    s.tip=f<-10?TR("Blijf lekker binnen","Stay in if you can","Zostań w domu"):f>=35?TR("Zoek de schaduw op","Stay in the shade","Szukaj cienia"):d<=-3?TR("Kouder dan het lijkt","Colder than it looks","Zimniej, niż się wydaje"):d>=3?TR("Warmer dan het lijkt","Warmer than it looks","Cieplej, niż się wydaje"):f<0?TR("Muts op, sjaal om","Hat and gloves on","Załóż ciepłą czapkę"):f<10?TR("Warme jas aan","Wear a warm coat","Załóż ciepłą kurtkę"):f<18?TR("Neem een jas mee","Take a jacket","Weź kurtkę"):f<27?TR("Precies goed","Just right","W sam raz"):TR("Drink genoeg water","Drink some water","Pij dużo wody");
    degTxt(a,u,w.t); snprintf(s.brief,sizeof s.brief,TR("Lucht %s","Air is %s","Powietrze %s"),a); if(w.hum<=100) snprintf(s.fact,sizeof s.fact,TR("Lucht %s, vocht %d%%","Air %s, humidity %d%%","Powietrze %s, wilg. %d%%"),a,w.hum); else strcpy(s.fact,s.brief); }
  else if(u.wxPage==WXP_WIND){ static const char* const D[3][8]={{"N","NO","O","ZO","Z","ZW","W","NW"},{"N","NE","E","SE","S","SW","W","NW"},{"N","NE","E","SE","S","SW","W","NW"}}; const char* from=w.dir<8?D[gLang==LANG_NL?0:gLang==LANG_PL?2:1][w.dir]:nullptr; const int g=w.gust?w.gust:w.wind*3/2,e=g*3/5>w.wind?g*3/5:w.wind;   // vlagen tellen mee in de kleur
    s.name=TR("Windsnelheid","Wind speed","Prędkość wiatru"); s.unit=setOpt(SET_WIND,u.windUnit); s.v=windIn(u,w.wind); s.b=e<20?4:e<39?5:e<62?6:7;
    s.tip=g>=90?TR("Blijf binnen","Stay indoors","Zostań w domu"):g>=62?TR("Pas op voor takken","Mind the branches","Uważaj na gałęzie"):w.wind>=29||g>=45?TR("Hou je hoed vast","Hold on to your hat","Trzymaj kapelusz"):w.wind>=12?TR("Een frisse bries","A fresh breeze","Rześki wiatr"):w.wind>=6?TR("Een zacht briesje","A light breeze","Lekki wietrzyk"):TR("Bijna windstil","Hardly a breath","Prawie nie wieje");
    const int q=windIn(u,w.gust); if(w.gust&&from){ snprintf(s.fact,sizeof s.fact,TR("Vlagen %d %s uit %s","Gusts %d %s from %s","Porywy %d %s, z %s"),q,s.unit,from); snprintf(s.brief,sizeof s.brief,TR("Vlagen %d, uit %s","Gusts %d, from %s","Porywy %d, z %s"),q,from); }
    else { if(w.gust) snprintf(s.fact,sizeof s.fact,TR("Vlagen %d %s","Gusts %d %s","Porywy %d %s"),q,s.unit); else if(from) snprintf(s.fact,sizeof s.fact,TR("Uit %s","From the %s","Z kierunku %s"),from); else s.fact[0]=0; snprintf(s.brief,sizeof s.brief,"%s",s.fact); } }
  else { const bool now=w.c>=WX_DRIZZLE,sn=s.snow=w.c==WX_SNOW||(!now&&cel(w.t)<=0); s.name=sn?TR("Kans op sneeuw","Chance of snow","Szansa na śnieg"):TR("Kans op regen","Chance of rain","Szansa na deszcz"); s.unit="%"; s.v=w.rain; s.b=now||w.rain>=80?(w.rain>=80?1:2):w.rain>=30?2:3;
    s.tip=now||w.rain>=60?(sn?TR("Trek laarzen aan","Put your boots on","Załóż ciepłe buty"):TR("Neem een paraplu mee","Take the umbrella","Weź parasol")):w.rain>=30?(sn?TR("Kans op sneeuw","Snow is possible","Może spaść śnieg"):TR("Misschien word je nat","You may get wet","Możesz zmoknąć")):w.turn==WXT_TOWET?TR("Nu nog droog","Dry for now","Na razie sucho"):sn?TR("Het blijft droog","It stays dry","Będzie sucho"):TR("Laat de paraplu thuis","No umbrella needed","Zostaw parasol");
    sprintf(b,"%d:00",H12(u,w.turnH)); switch(w.turn){
      case WXT_TODRY: snprintf(s.fact,sizeof s.fact,TR("Weer droog rond %s","Dry again around %s","Znów sucho ok. %s"),b); snprintf(s.brief,sizeof s.brief,TR("Droog rond %s","Dry by %s","Sucho od %s"),b); break;
      case WXT_TOWET: snprintf(s.fact,sizeof s.fact,sn?TR("Sneeuw rond %s","Snow around %s","Śnieg ok. %s"):TR("Regen rond %s","Rain around %s","Deszcz ok. %s"),b); strcpy(s.brief,s.fact); break;
      case WXT_WET: strcpy(s.fact,TR("Het houdt nog uren aan","No end in sight yet","Szybko nie przejdzie")); strcpy(s.brief,TR("Nog uren zo","No end in sight","Potrwa godziny")); break;
      default: strcpy(s.fact,TR("De komende uren droog","Dry for the next hours","Kilka godzin bez opadów")); strcpy(s.brief,TR("Blijft droog","Stays dry","Bez opadów")); } }
  if(w.old){ char t[56]; sprintf(a,"%d:%02d",H12(u,w.atH),w.atM); snprintf(t,sizeof t,"%s · %s",a,s.brief); strcpy(s.fact,t); snprintf(s.brief,sizeof s.brief,TR("Stand van %s","As of %s","Stan z %s"),a); } }   // zo oud zijn de gegevens; staand is er alleen plaats voor de tijd
static void page(Cv& c,const Ui& u){ if(u.wxPage==WXP_DAY){ dayPage(c,u); return; } Say s; pageText(u,s); const bool tall=c.height()>c.width(),feel=u.wxPage==WXP_FEEL; const uint32_t bg=RAMP[th-THEMES][s.b],k=wink(bg),low=old()?BG:th->one?mix(BG,FG,mono()?18:4):0x101418,txt=th->one?FG:0xF4F1EA; uint32_t hi=th->one?FG:bg; for(int i=0;i<10&&contrast(hi,low)<4.5f;i++) hi=mix(hi,0xFFFFFF,15);
  char b[8]; sprintf(b,"%d",s.v); const int uw=s.unit[0]?W(c,s.unit,F20)+8:0;
  if(tall){ R(c,0,32,PW,132,bg); R(c,0,164,PW,76,low); if(old()) R(c,PX,166,PT,1,LINE); Tfit(c,PC,52,s.name,PT+8,{&F20,&F18,&F16},k,C_); const bool big=(feel?num(c,0,0,s.v,D102,74,0,L,false):W(c,b,D102))<=PW-6; Fnt& f=big?D102:Z0M; const int h=big?74:49,y=(feel?137:131)-(big?0:12);   // lange getallen kleiner
    if(feel) num(c,PC,y,s.v,f,h,k,C_); else { T(c,PC,y,b,f,k,C_); T(c,PC,155,s.unit,F20,k,C_); }
    Fnt& q=!old()&&wraps(c,s.tip,F25,PT)<=2&&&fitWord(c,s.tip,PT,F25,F20)==&F25?F25:F20; wrap(c,PX,186,s.tip,q,txt,PT,22,L,2); Tfit(c,PX,232,s.brief,PT,{&F18,&F16},hi); if(u.wxMark) mark(c,95,213,u); }
  else { R(c,38,0,202,104,bg); R(c,38,104,202,31,low); if(old()) R(c,45,104,187,1,LINE); Tfit(c,48,23,s.name,186-uw,{&F20,&F18,&F16},k); if(uw) T(c,234,23,s.unit,F20,k,R_); if(feel) num(c,48,88,s.v,Z0M,49,k); else T(c,48,88,b,Z0M,k);
    Fnt& q=fitWord(c,s.tip,86,F18,F16); wrap(c,150,54,s.tip,q,k,86,18,L,3); Tfit(c,46,126,s.fact,188,{&F20,&F18,&F16},hi); if(u.wxMark) mark(c,200,107,u); }
  pageBar(c,u,s.snow); }

static void weather(Cv& c,const Ui& u){ const char *a,*b; char s[40]; if(wxNone(u,a,b)){ rail(c,u,I_WEATHER,th->m[3]); T(c,138,56,a,F25,FG,C_); wrap(c,138,82,b,F18,MUT,187,20,C_,3); return; } if(u.wxPage){ page(c,u); return; }
  const uint32_t ink=wink(tempCol(u.wx.t)); scene(c,u,{38,0,240,96,88}); wxText(s,sizeof s,u); if(W(c,s,F18)<=108) sky(c,u,44,5);   /* geen wolken onder een lange tekst */ Tfit(c,234,21,s,134,{&F20,&F18,&F16},ink,R_); num(c,236,78,deg(u,u.wx.t),Z0M,49,ink,R_); walk(c,42,91,u); say(c,42,91,u); strip(c,u,38,240,98,37,6); pageBar(c,u); }
static void p_weather(Cv& c,const Ui& u){ const char *a,*b; char s[40]; if(wxNone(u,a,b)){ hdr(c,u,I_WEATHER,th->m[3]); pwait(c,a,b,110); return; } if(u.wxPage){ page(c,u); return; }
  const uint32_t ink=wink(tempCol(u.wx.t)); const int v=deg(u,u.wx.t); scene(c,u,{0,32,PW,200,191}); wxText(s,sizeof s,u); Tfit(c,PC,53,s,PT,{&F25,&F20,&F18,&F16},ink,C_);
  if(abs(v)<100&&num(c,0,0,v,D102,74,0,L,false)<=131) num(c,PC,134,v,D102,74,ink,C_); else num(c,PC,122,v,Z0M,49,ink,C_);
  static int dx=33; const int to=u.wxMark?14:33; dx=!u.ms||abs(to-dx)<=5?to:dx<to?dx+5:dx-5;   // rechts van hem is te weinig plaats voor het wolkje: hij stapt eerst opzij en praat dan
  walk(c,dx,194,u); if(dx==14) say(c,dx,194,u); strip(c,u,0,PW,202,38,4); pageBar(c,u); }
