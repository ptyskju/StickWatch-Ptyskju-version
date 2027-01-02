#include "ui.h"
#if DESK_CAST
#include <cJSON.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char NS_CONN[]="urn:x-cast:com.google.cast.tp.connection", NS_BEAT[]="urn:x-cast:com.google.cast.tp.heartbeat",
  NS_RECV[]="urn:x-cast:com.google.cast.receiver", NS_MEDIA[]="urn:x-cast:com.google.cast.media", ME[]="sender-stickdesk", RECV[]="receiver-0";
static constexpr uint32_t PING_MS=5000, LOST_MS=15000, SEEK_MS=2000; static constexpr float POS_MAX=359999;   // POS_MAX: 99:59:59, meer past niet op het scherm

// ---- Protobuf --------------------------------------------------------------
// CastMessage: 1 versie, 2 afzender, 3 ontvanger, 4 namespace, 5 soort inhoud (0 = tekst), 6 tekst
static void pbStr(std::string& o,int field,const char* s,size_t n){ o+=(char)(field<<3|2); size_t v=n; while(v>127){ o+=(char)(v&127|128); v>>=7; } o+=(char)v; o.append(s,n); }
static bool pbNum(const uint8_t*& p,const uint8_t* e,uint64_t& v){ v=0; for(int s=0;s<64&&p<e;s+=7){ uint8_t b=*p++; v|=(uint64_t)(b&127)<<s; if(!(b&128)) return true; } return false; }
struct Part { const char* p; size_t n; bool is(const char* s) const { return n==strlen(s)&&!memcmp(p,s,n); } };
static bool pbRead(const uint8_t* p,size_t n,Part f[7]){
  const uint8_t* e=p+n; uint64_t k,v; while(p<e){ if(!pbNum(p,e,k)) return false; switch(k&7){
    case 0: if(!pbNum(p,e,v)) return false; break;
    case 1: if(e-p<8) return false; p+=8; break; case 5: if(e-p<4) return false; p+=4; break;
    case 2: if(!pbNum(p,e,v)||v>(uint64_t)(e-p)) return false; if(k>>3<7) f[k>>3]={(const char*)p,(size_t)v}; p+=v; break;
    default: return false; } } return true; }

// ---- JSON --------------------------------------------------------------------
static const cJSON* get(const cJSON* o,const char* k){ return cJSON_GetObjectItemCaseSensitive(o,k); }
static const char* str(const cJSON* o,const char* k){ const cJSON* v=get(o,k); return cJSON_IsString(v)?v->valuestring:""; }
static bool num(const cJSON* o,const char* k,double& f){ const cJSON* v=get(o,k); if(!cJSON_IsNumber(v)||!isfinite(v->valuedouble)) return false; f=v->valuedouble; return true; }
static std::string quoted(const std::string& s){ std::string o="\""; char b[8]; for(unsigned char c:s){ if(c=='"'||c=='\\'){ o+='\\'; o+=(char)c; } else if(c<32){ sprintf(b,"\\u%04x",c); o+=b; } else o+=(char)c; } return o+'"'; }

bool CastLink::put(const char* to,const char* ns,const std::string& j){
  std::string m("\x08\x00",2); pbStr(m,2,ME,strlen(ME)); pbStr(m,3,to,strlen(to)); pbStr(m,4,ns,strlen(ns)); m.append("\x28\x00",2); pbStr(m,6,j.data(),j.size());
  size_t n=m.size(); char h[4]={(char)(n>>24),(char)(n>>16),(char)(n>>8),(char)n}; m.insert(0,h,4); if(send_(ctx_,(const uint8_t*)m.data(),m.size())) return true; closed=true; return false; }
static std::string ask(const char* type,uint32_t id,const std::string& more=""){ return std::string("{\"type\":\"")+type+"\",\"requestId\":"+std::to_string(id)+more+"}"; }

void CastLink::begin(Send s,void* ctx,uint32_t ms){
  *this=CastLink(); send_=s; ctx_=ctx; heard=pinged=ms; put(RECV,NS_CONN,"{\"type\":\"CONNECT\"}"); put(RECV,NS_RECV,ask("GET_STATUS",++req)); }
bool CastLink::tick(uint32_t ms){
  if(!closed&&ms-pinged>=PING_MS){ pinged=ms; put(RECV,NS_BEAT,"{\"type\":\"PING\"}"); } return !closed&&ms-heard<LOST_MS; }
void CastLink::noMedia(){ mediaId=-1; cmds=0; buffering=false; seekTo=-1; rate=1; st.media=st.playing=false; st.title[0]=0; st.pos=st.dur=0; }
void CastLink::noApp(){ noMedia(); transport.clear(); session.clear(); joined=false; st.app=false; st.appName[0]=0; }

bool CastLink::receiver(const void* root){
  const cJSON* s=get((const cJSON*)root,"status"); if(!cJSON_IsObject(s)) return false; ok=true; const cJSON *a,*app=nullptr;
  cJSON_ArrayForEach(a,get(s,"applications")) if(!cJSON_IsTrue(get(a,"isIdleScreen"))&&str(a,"sessionId")[0]){ app=a; break; }   // het startscherm telt niet als app
  if(!app){ noApp(); return true; }
  if(session!=str(app,"sessionId")||transport!=str(app,"transportId")){ noApp(); session=str(app,"sessionId"); transport=str(app,"transportId"); }
  st.app=true; castFold(st.appName,sizeof st.appName,str(app,"displayName")); bool can=false; const cJSON* n; cJSON_ArrayForEach(n,get(app,"namespaces")) if(!strcmp(str(n,"name"),NS_MEDIA)) can=true;
  if(can&&!joined&&!transport.empty()){ joined=true; put(transport.c_str(),NS_CONN,"{\"type\":\"CONNECT\"}"); put(transport.c_str(),NS_MEDIA,ask("GET_STATUS",++req)); }
  return true; }

bool CastLink::media(const void* root,uint32_t ms){
  const cJSON* all=get((const cJSON*)root,"status"); if(!cJSON_IsArray(all)) return false; const cJSON* s=cJSON_GetArrayItem(all,0); const char* ps=str(s,"playerState"); double f;
  if(!s||!strcmp(ps,"IDLE")||!num(s,"mediaSessionId",f)){ noMedia(); return true; }
  if((int64_t)f!=mediaId){ noMedia(); mediaId=(int64_t)f; } st.media=true;
  float was=now(ms); if(num(s,"currentTime",f)) st.pos=f; else st.pos=was; posT=ms;
  if(num(s,"playbackRate",f)&&f>0) rate=f; if(num(s,"supportedMediaCommands",f)) cmds=(uint32_t)f;
  if(ps[0]){ buffering=!strcmp(ps,"BUFFERING")||!strcmp(ps,"LOADING"); st.playing=buffering||!strcmp(ps,"PLAYING"); }
  const cJSON* m=get(s,"media"); if(cJSON_IsObject(m)){                                            // ontbreekt als er niets aan veranderd is
    st.dur=num(m,"duration",f)&&f>0&&strcmp(str(m,"streamType"),"LIVE")?fmin(f,POS_MAX):0; const cJSON* d=get(m,"metadata"); if(cJSON_IsObject(d)) castFold(st.title,sizeof st.title,str(d,"title")); }
  return true; }

// cJSON gaat voor elk haakje een functie dieper, tot 1000 keer, en zo groot is de stapel van de taak niet. Een echte Chromecast blijft onder de tien.
static bool deep(const char* p,size_t n){ int lv=0; bool q=false; for(size_t i=0;i<n;i++){ const char c=p[i]; if(q){ if(c=='\\') i++; else if(c=='"') q=false; } else if(c=='"') q=true; else if(c=='{'||c=='['){ if(++lv>32) return true; } else if(c=='}'||c==']') lv--; } return false; }
bool CastLink::message(const uint8_t* d,size_t n,uint32_t ms){
  Part f[7]={}; heard=ms; if(!pbRead(d,n,f)||!f[2].n||!f[4].n||!f[6].n) return false; const bool fromRecv=f[2].is(RECV),fromApp=joined&&f[2].is(transport.c_str());
  if(!fromRecv&&!fromApp) return false; if(deep(f[6].p,f[6].n)) return false; cJSON* j=cJSON_ParseWithLength(f[6].p,f[6].n); if(!j) return false; const char* t=str(j,"type"); bool draw=false;
  if(f[4].is(NS_BEAT)){ if(!strcmp(t,"PING")) put(fromRecv?RECV:transport.c_str(),NS_BEAT,"{\"type\":\"PONG\"}"); }
  else if(f[4].is(NS_CONN)){ if(!strcmp(t,"CLOSE")){ if(fromRecv) closed=true; else { noMedia(); joined=false; } draw=true; } }
  else if(f[4].is(NS_RECV)&&fromRecv){ if(!strcmp(t,"RECEIVER_STATUS")) draw=receiver(j); }
  else if(f[4].is(NS_MEDIA)&&fromApp){ if(!strcmp(t,"MEDIA_STATUS")) draw=media(j,ms); }
  cJSON_Delete(j); return draw; }

float CastLink::now(uint32_t ms) const { float p=st.pos; if(st.playing&&!buffering) p+=(ms-posT)/1000.f*rate; const float top=st.dur>0?st.dur:POS_MAX; return p>0?p<top?p:top:0; }   // een live-uitzending kan vanaf 1970 tellen
CastInfo CastLink::info(uint32_t ms) const {
  CastInfo i=st; i.ready=ok; i.pos=now(ms); i.can=1<<CAST_DEVICE; if(st.app) i.can|=1<<CAST_STOP;
  if(st.media){ if(cmds&1||!st.playing) i.can|=1<<CAST_PLAY; if(cmds&2) i.can|=1<<CAST_BACK|1<<CAST_FWD; } return i; }   // cmds: 1 = pauzeren, 2 = spoelen
bool CastLink::command(uint8_t fn,uint32_t ms){
  if(closed||fn>=CAST_DEVICE||!(info(ms).can>>fn&1)) return false;
  if(fn==CAST_STOP) return put(RECV,NS_RECV,ask("STOP",++req,",\"sessionId\":"+quoted(session)));
  const std::string id=",\"mediaSessionId\":"+std::to_string(mediaId);
  if(fn==CAST_PLAY) return put(transport.c_str(),NS_MEDIA,ask(st.playing?"PAUSE":"PLAY",++req,id));
  // Snel achter elkaar spoelen: doortellen vanaf het vorige doel, want het antwoord daarop is er misschien nog niet.
  float p=(seekTo>=0&&ms-seekT<SEEK_MS?seekTo:now(ms))+(fn==CAST_BACK?-10:30); if(st.dur>0&&p>st.dur-1) p=st.dur-1; if(p<0) p=0;
  char b[40]; snprintf(b,sizeof b,",\"currentTime\":%.2f",p); if(!put(transport.c_str(),NS_MEDIA,ask("SEEK",++req,id+b))) return false; seekTo=st.pos=p; seekT=posT=ms; return true; }

// ---- Tekst -------------------------------------------------------------------
void castFold(char* out,size_t size,const char* s){
  static const char A[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo-ouuuuyty";                       // U+00C0 t/m U+00FF
  static const char B[]="AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";   // U+0100 t/m U+017F
  static_assert(sizeof A==65&&sizeof B==129,"tabel klopt niet"); static const char KEEP[]="°±·É×àáçèéëïöü";                       // deze zitten wel in het lettertype
  const uint8_t* p=(const uint8_t*)s; size_t n=0;
  while(*p){ int len=*p<0x80?1:*p<0xC0?1:*p<0xE0?2:*p<0xF0?3:4; uint32_t c=len==1?*p:*p&(0x7F>>len); for(int i=1;i<len;i++){ if((p[i]&0xC0)!=0x80){ len=i; c=0xFFFD; break; } c=c<<6|(p[i]&0x3F); }
    char b[5]={}; if(c>=32&&c<127) b[0]=(char)c; else if(c<32) b[0]=' '; else if(len==1) b[0]='?'; else if(c==0xA0) b[0]=' ';
    else { memcpy(b,p,len); if(!(len==2&&strstr(KEEP,b))&&c!=0x2013&&c!=0x2026){ b[1]=b[2]=b[3]=0; if(c>=0xC0&&c<=0xFF) b[0]=A[c-0xC0]; else if(c>=0x100&&c<=0x17F) b[0]=B[c-0x100]; else if(c==0x2018||c==0x2019) b[0]='\''; else if(c>=0x201C&&c<=0x201E) b[0]='"'; else if(c==0x2014) b[0]='-';
        else if((c>=0x300&&c<0x370)||(c>=0x200B&&c<=0x200F)||c==0xFE0F) b[0]=0; else b[0]='?'; } }
    size_t k=strlen(b); if(n+k>=size) break; memcpy(out+n,b,k); n+=k; p+=len; }
  out[n]=0; }
#endif
