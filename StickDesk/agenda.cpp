#include "agenda.h"
#include <time.h>
#include <algorithm>
using std::min; using std::max;

static uint32_t ring(const Agenda& a){ uint32_t r=0; for(int i=AG_TIMER;i<=AG_ALARM;i++) if(a.at[i]&&(!r||a.at[i]<r)) r=a.at[i]; return r; }   // de eerste melding, 0 = geen
static bool busy(uint32_t r,uint32_t t){ return r&&r<=t+AG_ROOM; }   // kan de radio op tijdstip t niet aan, omdat r dan te laat zou komen?
uint8_t agDue(const Agenda& a,uint32_t now){ uint8_t d=0; for(int i=0;i<AG_COUNT;i++) if(a.at[i]&&a.at[i]<=now) d|=1<<i;
  if(d&AGB_NET){ for(int i=0;i<AG_COUNT;i++) if(a.ride[i]&&a.ride[i]<=now) d|=1<<i; }
  return busy(ring(a),now)?d&~AGB_RADIO:d; }
uint32_t agWake(const Agenda& a,uint32_t now){ const uint32_t r=ring(a); uint32_t w=r?r:UINT32_MAX;
  for(int i=AG_HOUR;i<AG_COUNT;i++){ uint32_t x=a.at[i]; if(!x) continue; if(AGB_RADIO>>i&1){ x=max(x,now+AG_GAP); if(busy(r,x)) continue; } w=min(w,x); }   // kan de radio niet voor de melding, dan komt hij erna
  return max(w,now+1); }
int64_t agSleepUs(uint32_t w,int64_t nowMs,float ppm){ return max<int64_t>(1000000,(int64_t)(((int64_t)w*1000-nowMs)*1000/(1+ppm/1e6))); }

uint32_t agLocal(uint32_t from,int h,int m,uint8_t days){ const time_t f=from; for(int i=0;i<9;i++){ tm l; localtime_r(&f,&l); l.tm_mday+=i; l.tm_hour=h; l.tm_min=m; l.tm_sec=0; l.tm_isdst=-1; time_t a=mktime(&l); const int w=l.tm_wday; const time_t b=a-3600; localtime_r(&b,&l); if(l.tm_hour==h&&l.tm_min==m) a=b; if(a>f&&days>>w&1) return a; } return 0; }   // gaat de klok terug, dan is h:m er twee keer: de eerste telt, zodat hij niet nog eens gaat
uint32_t agAlarm(uint32_t seen,uint32_t t,int h,int m,uint8_t days){ return agLocal(seen>t+AG_LATE?t:max<uint32_t>(seen,t-AG_LATE),h,m,days); }
uint32_t agSeen(uint32_t seen,uint32_t t){ return seen>t+AG_LATE?t:max(seen,t); }
uint32_t agHour(uint32_t now){ const time_t t=now; tm l; localtime_r(&t,&l); return now+3601-l.tm_min*60-l.tm_sec; }   // niet elke tijdzone heeft hele uren
// Om 4 uur: dan ligt StickDesk thuis en kijkt er niemand. Lukte dat niet, dan om 12 uur. Gaat de tijd met het weer mee, dan is dit alleen voor als dat een dag lang niet lukte. Is de tijd nog nooit gelijkgezet en is er geen weer, dan vaker.
uint32_t agClock(uint32_t last,uint32_t asked,uint32_t went,bool rides){ enum { H=3600 }; if(!last) return max<uint32_t>(went+(rides?30*H:H*3/2),asked+6*H); const uint32_t tried=max(asked,went); return min(agLocal(max<uint32_t>(last+(rides?30:6)*H,tried),4,0),agLocal(max<uint32_t>(last+(rides?30:20)*H,tried),12,0)); }

uint32_t downLeft(const Down& d,uint32_t t,uint32_t full){ return d.run?d.end>t?d.end-t:0:d.left?d.left:full; }
bool downStart(Down& d,uint32_t t,uint32_t full){ if(d.run) return false; if(!d.left) d.left=d.total=full; d.end=t+d.left; return d.run=true; }
bool downStop(Down& d,uint32_t t){ if(!d.run||d.end<=t) return false; d.left=d.end-t; d.run=false; return true; }
void downReset(Down& d){ d.run=d.brk=false; d.left=0; }
void downAge(Down& d,uint32_t t){ if(!d.run) return; if(t>d.end+3600) downReset(d); else d.end=min(d.end,t+d.total); }
bool clockSmall(int64_t err,int64_t last,int64_t now){ return last&&now>last&&(err<0?-err:err)<(now-last)/20; }
int64_t clockFix(int64_t err,int64_t start,int64_t last,int64_t now){ return clockSmall(err,last,now)?(int64_t)(err*max(0.,min(1.,(double)(start-last)/(now-last)))):err; }
void downFix(Down& d,int64_t err,int64_t last,int64_t now){ if(d.run){ const int64_t s=clockFix(err,((int64_t)d.end-d.left)*1000,last,now); d.end+=(s+(s<0?-500:500))/1000; } }
