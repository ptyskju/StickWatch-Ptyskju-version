// Al het geluid van StickDesk loopt via deze functies, ook dat van nieuwe apps. Zij wachten tot de speaker echt klaar is, houden zich aan de instelling Geluid en houden het programma niet op.
//   sndPlay({{2200,130}});                       een piep
//   sndPlay({{2200,130},{0,90},{2200,130}});     twee piepen met een pauze; 0 Hz is stilte
// Zet deze include als laatste: daarna weigert de compiler de speaker van M5Unified, zie onderaan.
#pragma once
#include <M5Unified.h>
#include <initializer_list>
struct Note { uint16_t hz, ms; };
enum { SND_NOTES = 8, SND_BUF = 128 };                   // meer noten vallen weg; SND_BUF: halve buffers, dan volgt een tikje de knop binnen 50 ms
void sndSetup();                                         // een keer, bij het opstarten
void sndPlay(std::initializer_list<Note> notes, bool buzz = false);   // vervangt wat er nog klinkt; stil als Geluid uit staat; {} schrapt alleen wat nog moest komen. buzz: klinkt als een zoemer in plaats van een fluit
bool sndReady();                                         // staat hij aan en klinkt hij meteen?
void sndClick(const int16_t* s, size_t n, uint32_t hz);  // een tikje bij een druk. Valt weg als hij niet klaar is of als er nog piepen komen; s moet blijven staan
void sndTick();                                          // elke lus aanroepen
void sndWarm();                                          // er komt zo een geluid: zet de speaker vast aan, dan klinkt het meteen
void sndStop();                                          // stil, de speaker blijft aan
void sndOff();                                           // speaker uit: voor de microfoon, infrarood en slapen
// Een opname afspelen, stuk voor stuk. Klinkt ook als Geluid uit staat, want daar is om gevraagd.
void sndStream(const int16_t* s, size_t n, uint32_t hz); // s moet blijven staan tot het gespeeld is
void sndRest();                                          // scherm uit: de versterker ook, zodra alles geklonken heeft
int  sndLeft();                                          // stukken die nog klinken of wachten; onder de 2 is er plaats
uint8_t sndLevel();                                      // staat in desk.cpp: 0 uit, 1 zacht, 2 normaal
#ifndef SOUND_CPP
#pragma GCC poison Speaker
#endif
