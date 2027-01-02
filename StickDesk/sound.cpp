// De enige plek die de speaker aanstuurt, zie sound.h.
#define SOUND_CPP
#include "sound.h"
#include <Arduino.h>

// De versterker en de omzetter hebben na het aanzetten even nodig, en de omzetter loopt op de klok die pas met het geluid meekomt. Een korte piep viel dan weg. Daarom eerst WARM_MS stilte.
static constexpr uint32_t WARM_MS=300; enum { CH_STREAM, CH_NOTE, CH_CLICK };
static uint32_t warmT; static Note list[SND_NOTES]; static uint8_t count, pos; static bool buzz_; static uint32_t nextT;
static void on(uint8_t volume){ if(!M5.Speaker.isRunning()){ static const int16_t hush[80]={}; M5.Mic.end(); M5.Speaker.begin(); M5.Speaker.playRaw(hush,80,8000,false,WARM_MS/10,CH_STREAM); warmT=millis(); } M5.Speaker.setVolume(volume); }   // ruim onder 75%
static uint8_t volume(){ return sndLevel()==1?70:150; }

void sndSetup(){ auto k=M5.Speaker.config(); k.dma_buf_len=SND_BUF; M5.Speaker.config(k); }
bool sndReady(){ return M5.Speaker.isRunning()&&millis()-warmT>=WARM_MS; }
void sndWarm(){ if(sndLevel()&&!M5.Speaker.isRunning()) on(volume()); }   // staat hij al aan, dan blijft ook het volume van een tikje dat nog klinkt
void sndClick(const int16_t* s,size_t n,uint32_t hz){ if(!sndLevel()||!sndReady()||pos<count) return; on(sndLevel()==1?110:150); M5.Speaker.playRaw(s,n,hz,false,1,CH_CLICK,true); }   // op zacht iets harder dan een piep, want zo kort klinkt het zachter
void sndPlay(std::initializer_list<Note> notes,bool buzz){ count=pos=0; buzz_=buzz; if(!sndLevel()) return; for(auto& q:notes) if(count<SND_NOTES) list[count++]=q; if(!count) return; on(volume()); nextT=millis(); sndTick(); }
void sndTick(){ const uint32_t t=millis(); if(pos>=count||(int32_t)(t-nextT)<0||(M5.Speaker.isRunning()&&t-warmT<WARM_MS)) return; if(!sndLevel()){ count=0; return; }
  const Note q=list[pos++]; if(q.hz){ on(volume()); if(buzz_){ static const uint8_t SQ[16]={218,218,218,218,218,218,218,218,38,38,38,38,38,38,38,38}; M5.Speaker.tone(q.hz,q.ms,CH_NOTE,true,SQ,16); } /* een blokgolf, net zo sterk als de gewone toon */ else M5.Speaker.tone(q.hz,q.ms,CH_NOTE); } nextT=t+q.ms; }
void sndStop(){ count=0; if(M5.Speaker.isRunning()) M5.Speaker.stop(); }
void sndOff(){ count=0; M5.Speaker.end(); }
void sndRest(){ if(!count&&!sndLeft()&&M5.Speaker.isRunning()) M5.Speaker.end(); }
void sndStream(const int16_t* s,size_t n,uint32_t hz){ on(170); M5.Speaker.playRaw(s,n,hz,false,1,CH_STREAM); }
int sndLeft(){ return M5.Speaker.isPlaying(CH_STREAM); }
