// Wifi, bluetooth, koppelen en tijd. De scanners luisteren alleen; er wordt niets verstoord.
#pragma once
#include "ui.h"
#include <atomic>
struct Known { char ssid[33]; char pass[65]; };
#define MAX_KNOWN SAVED_MAX
extern Known known[MAX_KNOWN]; extern uint8_t knownCount, knownRev; extern bool knownHot[MAX_KNOWN];   // knownHot: hotspot van een telefoon, komt altijd als laatste aan de beurt; knownRev verandert bij elke wijziging
void knownDel(const char* ssid);

void radioOff();
void knownLoad();
// scan
void wifiScanStart();
bool wifiScanPoll(Ui& u);                 // true zodra de uitslag klaar is
int8_t pmfMeasure(const Net& n);          // luistert maximaal 0,6 s naar het baken van dit netwerk
// wacht
void guardStart();
bool guardTick(Ui& u);                    // elke lus aanroepen; true als er een seconde voorbij is
// kanaalmeter: meet live hoeveel zendtijd er op elk kanaal gebruikt wordt
void chanStart();
bool chanTick(Ui& u);
// Google TV: StickDesk is een gewone bluetooth-afstandsbediening
#if DESK_GTV
void gtvStart(Ui& u);
bool gtvTick(Ui& u);                      // true als de toestand verandert
bool gtvKey(uint8_t fn);
void gtvForget();
void gtvStop();
#else
inline void gtvStart(Ui&){} inline bool gtvTick(Ui&){ return false; } inline bool gtvKey(uint8_t){ return false; } inline void gtvForget(){} inline void gtvStop(){}
#endif
// bluetooth
enum { TAG_NONE, TAG_FINDMY, TAG_SMART, TAG_TILE, TAG_GOOGLE, TAG_OTHER };
struct Seen { uint8_t addr[6]; uint8_t tag; int8_t rssi; };
extern Seen seen[12]; extern volatile uint8_t seenCount;
const char* tagName(uint8_t tag);
void bleStart(uint32_t ms, bool active);
bool bleBusy();
void bleFill(Ui& u);
void bleFollow(const uint8_t* addr);      // volg een adres; bleFollowRssi geeft de laatste sterkte
int  bleFollowRssi(uint32_t maxAgeMs);
void bleStop();
// tijd
extern char gTz[48]; extern uint8_t gRegion;   // tijdzone (POSIX) en wifi-regio: 0 onbekend, 1 kanaal 1-13, 2 Noord-Amerika
bool wifiConnectKnown(uint32_t ms, char* name);   // probeert eerst het vorige toegangspunt, dan alle bekende netwerken die er zijn, het sterkste eerst en hotspots als laatste; ms per netwerk
// Hetzelfde, maar dan netwerk voor netwerk, voor wie iets zoekt dat niet op elk netwerk zit. Bevat wachtwoorden: na afloop wissen.
struct WifiHop { Known list[MAX_KNOWN]; struct { char ssid[33]; int rssi, ch; uint8_t mac[6]; } at[MAX_KNOWN]; int8_t wish; uint8_t count, tried, slot; uint8_t dead, cur; bool hot[MAX_KNOWN], quick, begun, scanned, hidden, any, gone, calm; };
enum : uint8_t { HOP_WEB, HOP_CAST, HOP_NET, HOP_COUNT };   // waarvoor: de instellingenpagina, Chromecast, of iets wat internet nodig heeft
void wifiHop(WifiHop& h, const char* wish, uint8_t use, bool quick);   // wish: dit netwerk eerst, "" = geen voorkeur; quick: alleen het vorige toegangspunt
bool wifiNext(WifiHop& h, uint32_t ms, char* name);   // verbreekt de verbinding en neemt het volgende netwerk; false = er is er geen meer
bool wifiMore(WifiHop& h);                 // is er nog een te proberen? Zoekt zo nodig, de verbinding blijft
extern std::atomic<bool> wifiStop;         // true: wifiConnectKnown en wifiOnline moeten er meteen mee ophouden. Er is er een voor het weer, Chromecast en de instellingenpagina samen, dus die draaien nooit tegelijk, zie settle()
bool timeSync(uint32_t ms, const std::atomic<bool>* stop = nullptr);
bool wifiOnline(bool (*work)(), bool calm = false);           // gaat de netwerken langs tot work() internet vindt; de verbinding blijft dan staan
bool pairLate();                           // na het koppelen: de tijd kwam alsnog
enum { SYNC_SCAN, SYNC_CONN, SYNC_TIME };
extern void (*syncStep)(int step, float part);   // voortgang van die twee voor het opstartscherm, part = deel van de wachttijd; buiten het opstarten nullptr
// koppelen
enum { WX_EVERY = 5 };                    // standen voor Weer bijwerken, zie wxSecs()
struct PairCfg { uint8_t alarmOn, alarmH, alarmM, alarmDays; uint32_t goal; uint8_t lang, h12, region, locSet; float lat, lon; char tz[48], place[PLACE_LEN];   // zelfde namen als in Cfg
  uint8_t light, off, wrist, rot, autoRot, sound, style, trackers, sync, night, tv, face, theme, font, bg, motion, nred, keys, hold, click, tips, fahr, wind, wxEvery, guardStop, castStay; uint32_t hide; uint16_t faceHide; Pomo pomo; Count cnt; uint8_t slot[FACE_COUNT][SLOTS]; };
extern const uint8_t* (*facePic)(uint8_t face, size_t& n);   // tekent een wijzerplaat voor de instellingenpagina, als bmp; nullptr als er geen geheugen is
void pairStart(Ui& u, const PairCfg& c);
bool pairTick(Ui& u, PairCfg& c, bool& cfgChanged);   // false als het koppelen klaar of verlopen is
void pairStop();
void pairHome(uint32_t max);              // na een gelukte koppeling (PS_OK): sluit het eigen netwerk van StickDesk en zet de instellingenpagina op het nieuwe adres; zonder gebruik gaat die na max ms uit
// instellingenpagina via het eigen wifi-netwerk. Netwerken toevoegen en vergeten kan daar ook, wachtwoorden zijn er niet te zien
enum : uint8_t { HOME_BUSY, HOME_OK, HOME_FAIL };
void homeAsk();                           // begint te verbinden, in een eigen taak
uint8_t homePoll(char* ip);               // hoe het gaat. HOME_OK: de pagina staat aan, op ip (minstens 16 tekens); HOME_FAIL: geen bekend netwerk, radio uit
bool homeHalt();                          // breekt het verbinden af zonder te wachten. Blijf dit vragen: pas bij true is de radio uit en vrij
bool homeOpened();                        // heeft de telefoon sinds de vorige keer een pagina geopend?
bool homeAdded(char* ssid);               // is er sinds de vorige keer via de pagina een netwerk bijgekomen? ssid: minstens 33 tekens
bool homeTick(char* ip, PairCfg& c, bool& cfgChanged);   // c = huidige instellingen; false na 5 minuten stilte of als wifi wegvalt
bool homeLost();                          // na die false: kwam het doordat wifi wegviel?
void homeStop();
