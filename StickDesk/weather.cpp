#include "weather.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ---- Uitlezen ------------------------------------------------------------------
static const char* after(const char* p,const char* key){ if(p) p=strstr(p,key); return p?p+strlen(key):nullptr; }
// n getallen vanaf p, met komma's ertussen. Een ontbrekende waarde staat er als null en telt als fout.
static bool nums(const char* p,int n,double lo,double hi,double* v){ if(!p) return false; for(int i=0;i<n;i++){ char* e; v[i]=strtod(p,&e); if(e==p||!(v[i]>=lo&&v[i]<=hi)) return false; p=e; if(i<n-1?*p++!=',':!*p) return false; } return true; }
// Hetzelfde, maar wat ontbreekt of niet klopt wordt NAN: zonder deze waarden is er nog gewoon weer.
static void loose(const char* p,int n,double lo,double hi,double* v){ for(int i=0;i<n;i++) v[i]=NAN; for(int i=0;p&&i<n;i++){ char* e; const double x=strtod(p,&e); if(e!=p){ if(x>=lo&&x<=hi) v[i]=x; } else if(!strncmp(p,"null",4)) e=(char*)p+4; else return; if(*e!=',') return; p=e+1; } }
static void more(const char* p,bool list,int n,WxMore* m){ double v[WX_HOURS]; auto get=[&](const char* k,double lo,double hi){ char b[40]; snprintf(b,sizeof b,list?"\"%s\":[":"\"%s\":",k); loose(after(p,b),n,lo,hi,v); }; auto u8=[](double x){ return (uint8_t)(isnan(x)?WX_NONE:x>250?250:lround(x)); };
  get("apparent_temperature",-120,90); for(int i=0;i<n;i++) m[i].feel=isnan(v[i])?INT16_MIN:(int16_t)lround(v[i]*10); get("relative_humidity_2m",0,100); for(int i=0;i<n;i++) m[i].hum=u8(v[i]);
  get("wind_speed_10m",0,500); for(int i=0;i<n;i++) m[i].wind=u8(v[i]); get("wind_gusts_10m",0,500); for(int i=0;i<n;i++) m[i].gust=u8(v[i]); get("wind_direction_10m",0,360); for(int i=0;i<n;i++) m[i].dir=isnan(v[i])?WX_NONE:(uint8_t)(lround(v[i]/45)&7); }
static uint8_t kind(int c,bool day){   // WMO-weercode
  const uint8_t k=c<=1?WX_CLEAR:c==2?WX_PARTLY:c==3?WX_CLOUDY:c<=48?WX_FOG:c<=57?WX_DRIZZLE:c<=67?WX_RAIN:c<=77?WX_SNOW:c<=82?WX_RAIN:c<=86?WX_SNOW:WX_STORM; return day?k:k|WX_NIGHT; }
bool wxParse(const char* json,Wx& w){
  const char *cur=after(json,"\"current\":{"),*hr=after(json,"\"hourly\":{"),*dy=after(json,"\"daily\":{"); double v[WX_HOURS],d[WX_HOURS]; auto ten=[](double x){ return (int16_t)lround(x*10); };
  if(!nums(after(cur,"\"time\":"),1,1,4e9,v)) return false; w.at=(uint32_t)v[0]; if(!nums(after(cur,"\"temperature_2m\":"),1,-90,60,v)) return false; w.t=ten(v[0]);
  if(!nums(after(cur,"\"weather_code\":"),1,0,99,v)||!nums(after(cur,"\"is_day\":"),1,0,1,d)) return false; w.c=kind((int)v[0],d[0]>0);
  if(!nums(after(hr,"\"time\":["),1,1,4e9,v)) return false; w.h0=(uint32_t)v[0]; if(!nums(after(hr,"\"temperature_2m\":["),WX_HOURS,-90,60,v)) return false; for(int i=0;i<WX_HOURS;i++) w.ht[i]=ten(v[i]);
  if(!nums(after(hr,"\"weather_code\":["),WX_HOURS,0,99,v)||!nums(after(hr,"\"is_day\":["),WX_HOURS,0,1,d)) return false; for(int i=0;i<WX_HOURS;i++) w.hc[i]=kind((int)v[i],d[i]>0);
  if(!nums(after(dy,"\"temperature_2m_max\":["),2,-90,60,v)||!nums(after(dy,"\"temperature_2m_min\":["),2,-90,60,d)) return false; for(int i=0;i<2;i++){ w.hi[i]=ten(v[i]); w.lo[i]=ten(d[i]); }
  more(cur,false,1,&w.m); more(hr,true,WX_HOURS,w.hm); loose(after(hr,"\"precipitation_probability\":["),WX_HOURS,0,100,v); for(int i=0;i<WX_HOURS;i++) w.hr[i]=isnan(v[i])?WX_NONE:(uint8_t)lround(v[i]);
  return true; }

// ---- Omrekenen -----------------------------------------------------------------
// De verwachting loopt door zonder nieuwe gegevens: de strook schuift mee met de klok, en na drie kwartier geldt de verwachting voor dit uur in plaats van de laatste meting.
bool wxView(const Wx& w,uint32_t now,uint32_t oldAfter,WxNow& v){
  if(!w.at) return false; const int32_t s=(int32_t)(now-w.h0); if(s<-3600) return false; const int i=s<0?0:s/3600; if(i+WX_STRIP>=WX_HOURS) return false;
  const int32_t age=(int32_t)(now-w.at); const bool fresh=age<2700; const uint8_t c=fresh?w.c:w.hc[i]; v.t=fresh?w.t:w.ht[i]; v.c=c&~WX_NIGHT; v.night=c&WX_NIGHT; for(int k=0;k<WX_STRIP;k++) v.next[k]=w.ht[i+1+k];
  time_t a=w.at,n=now; tm x,y; localtime_r(&a,&x); localtime_r(&n,&y); const int d=age>0&&x.tm_yday!=y.tm_yday; v.hi=w.hi[d]>v.t?w.hi[d]:v.t; v.lo=w.lo[d]<v.t?w.lo[d]:v.t;
  v.old=age>(int32_t)oldAfter; v.atH=x.tm_hour; v.atM=x.tm_min;
  const WxMore& m=fresh?w.m:w.hm[i]; v.feel=m.feel; v.hum=m.hum; v.wind=m.wind; v.gust=m.gust==WX_NONE?0:m.gust; v.dir=m.dir; v.rain=w.hr[i+1]; v.has=1<<WXP_MAIN|1<<WXP_DAY|(m.feel!=INT16_MIN)<<WXP_FEEL|(m.wind!=WX_NONE)<<WXP_WIND|(v.rain!=WX_NONE)<<WXP_RAIN;
  // Wanneer slaat het om? De grens is 30%; droog telt pas na twee droge uren. Regent het nu, dan is dit uur nat, wat de kans ook zegt.
  auto wet=[&](int k){ const uint8_t p=w.hr[i+1+k]; return p!=WX_NONE&&p>=30; }; const bool now_=v.c>=WX_DRIZZLE||wet(0); v.turn=now_?WXT_WET:WXT_DRY; v.turnH=0;
  for(int k=1;k<=12&&i+2+k<WX_HOURS&&w.hr[i+1+k]!=WX_NONE;k++) if(now_?!wet(k)&&!wet(k+1):wet(k)){ v.turn=now_?WXT_TODRY:WXT_TOWET; time_t q=w.h0+(i+k)*3600; tm z; localtime_r(&q,&z); v.turnH=z.tm_hour; break; }
  return true; }

#ifndef HOST_TEST
// ---- Ophalen -------------------------------------------------------------------
#include "radio.h"
#include "hw.h"
#include <Arduino.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
static std::atomic<bool> quit,running; static uint8_t shared_; static bool ok_,dead_,fresh_,clock__,weather_,calm_; uint8_t wxClock; static float la_,lo_; static Wx out;
static constexpr char HOST[]="api.open-meteo.com"; static constexpr size_t MAX_=6144;
bool wxFetch(float lat,float lon,Wx& w){
  cpuFast(FAST_WX,true); bool ok=false; char* b=(char*)malloc(MAX_);   /* de versleuteling is op 80 MHz traag */
  { NetworkClientSecure net; net.setInsecure(); net.setHandshakeTimeout(6);   // het certificaat wordt niet nagekeken: er gaat alleen een afgeronde plaats overheen
    if(b&&!quit&&net.connect(HOST,443,4000)&&!quit){   // HTTP/1.0, dan komt het antwoord in een stuk. Twee cijfers achter de komma is ongeveer een kilometer
      net.printf("GET /v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,is_day,apparent_temperature,relative_humidity_2m,wind_speed_10m,wind_gusts_10m,wind_direction_10m&hourly=temperature_2m,weather_code,is_day,apparent_temperature,relative_humidity_2m,wind_speed_10m,wind_gusts_10m,wind_direction_10m,precipitation_probability&daily=temperature_2m_max,temperature_2m_min&forecast_hours=%d&forecast_days=3&timeformat=unixtime&timezone=auto HTTP/1.0\r\nHost: %s\r\nUser-Agent: StickDesk\r\nConnection: close\r\n\r\n",lat,lon,(int)WX_HOURS,HOST);
      size_t n=0; const uint32_t t0=millis(); while(n<MAX_-1&&!quit&&millis()-t0<8000){ int r=net.read((uint8_t*)b+n,MAX_-1-n); if(r>0) n+=r; else if(!net.connected()) break; else delay(10); } b[n]=0;
      const char* body=strstr(b,"\r\n\r\n"); ok=!quit&&n>12&&!strncmp(b+9,"200",3)&&body&&wxParse(body,w); } }
  free(b); cpuFast(FAST_WX,false); return ok; }
// Haalt het weer op. false = geen internet: ook de tijdserver zwijgt. Doet alleen de weerdienst het niet, dan helpt een ander netwerk niet.
static bool clockGet(uint32_t ms){ const bool ok=timeSync(ms,&quit); wxClock=ok?WXC_SET:WXC_ASKED; return ok; }
static bool work(){ if(clock__) clockGet(5000); if(quit) return false; if(!weather_) return wxClock==WXC_SET; ok_=wxFetch(la_,lo_,out); if(ok_||wxClock==WXC_SET) return true; if(quit||clock__||knownCount<2) return false; return clockGet(4000); }
static void task(void*){ dead_=!(shared_?work():wifiOnline(work,calm_)); if(quit) ok_=false; running=false; vTaskDelete(nullptr); }
void wxStart(float lat,float lon,uint8_t shared,bool clock,bool weather,bool calm){ wxStop(); calm_=calm; clock__=clock; weather_=weather; wxClock=WXC_NO; la_=lat; lo_=lon; shared_=shared; ok_=dead_=false; quit=false; wifiStop=false; fresh_=true; running=true; if(xTaskCreatePinnedToCore(task,"weer",14*1024,nullptr,1,nullptr,0)!=pdPASS) running=false; }
uint8_t wxPoll(Wx& w){ if(running) return WXR_BUSY; if(!fresh_) return WXR_IDLE; fresh_=false; if(shared_!=WX_LENT) radioOff(); if(!ok_) return dead_?WXR_DEAD:WXR_FAIL; w=out; return WXR_OK; }
bool wxHalt(){ if(!fresh_) return true; quit=true; if(!shared_) wifiStop=true; return !running; }
void wxStop(){ if(!fresh_) return; quit=true; if(!shared_) wifiStop=true; while(running) delay(5); quit=false; wifiStop=false; fresh_=false; if(shared_!=WX_LENT) radioOff(); }
#endif
