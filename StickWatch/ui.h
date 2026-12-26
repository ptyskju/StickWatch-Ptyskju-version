// Tekenwerk. Bevat geen hardware-aanroepen, zodat het ook op een pc te testen is.
#pragma once
#include <stdint.h>
#include "castproto.h"
#include <time.h>
#ifdef HOST_TEST
  #include "host_gfx.h"
#else
  #include <M5Unified.h>
#endif

enum { LANG_EN, LANG_NL, LANG_PL, LANG_COUNT };         // zelfde volgorde als TX in web/settings.html en LANGS in tools/preview.py
extern uint8_t gLang;
#define TR(nl,en,pl) (gLang==LANG_PL?pl:gLang==LANG_NL?nl:en)
#define SW_NAME "StickWatch Ptyskju version"
#define SW_VERSION "1.2.6"
// Welke tv-bediening meegaat. De installatiepagina heeft er een versie van elk; zonder deze vlaggen zitten ze er allebei in.
#ifndef SW_GTV
#define SW_GTV 1
#endif
#ifndef SW_CAST
#define SW_CAST 1
#endif
#define SW_BUILD (SW_GTV&&SW_CAST?"":SW_GTV?" · Google TV":SW_CAST?" · Chromecast":"")

enum Screen : uint8_t { S_FACE, S_MENU, S_WIFI, S_WDETAIL, S_GUARD, S_CHAN, S_BLE, S_TRACK, S_REMOTE, S_LEARN,
                        S_SOUND, S_MEMO, S_STEPS, S_STOPW, S_TIMER, S_BATT, S_SETTINGS, S_PAIR, S_MSG, S_ALARM, S_GTV, S_POMO, S_CAST, S_DICE, S_BOOT };
enum { FACE_TOEREN, FACE_BLOK, FACE_ANALOOG, FACE_NIXIE, FACE_HORIZON, FACE_DIGI, FACE_RINGEN, FACE_RETRO, FACE_WOORD, FACE_CONSOLE, FACE_SYSTEEM, FACE_COUNT };
enum { MENU_COUNT = 17, SET_NEW = 5, SET_COUNT = 16 + SET_NEW };   // het laatste menu-item is Instellingen en is nooit te verbergen
enum { SET_THEME, SET_FONT, SET_BG, SET_MOTION, SET_NRED, SET_LIGHT, SET_OFF, SET_WRIST, SET_ROT, SET_SOUND, SET_ALARM, SET_TRACK, SET_SYNC, SET_NIGHT, SET_TV, SET_CLOCK, SET_LANG, SET_KEYS, SET_HOLD, SET_WEB, SET_PAIR };
static_assert(SET_PAIR == SET_COUNT - 1, "SET_-lijst klopt niet met SET_COUNT");

enum { KEYS_DEFAULT, KEYS_PTYSKJU, KEYS_COUNT };       // knoppensets: zoals het oorspronkelijke project, of KEY1 = kiezen, KEY2 = volgende, aan/uit = terug
enum { HOLD_NONE, HOLD_CLOCK = MENU_COUNT + 1 };        // sneltoets (lang KEY2): geen, een menu-item + 1, of de klok
enum { DICE_1, DICE_2, DICE_COIN, DICE_100, DICE_MODES };
enum { POMO_SETS = 3, POMO_MAX = 99 };
struct Pomo { uint8_t work[POMO_SETS], brk[POMO_SETS]; };   // werk- en pauzetijd in minuten, 1 t/m POMO_MAX
struct Net  { char ssid[33]; uint8_t bssid[6]; int8_t rssi; uint8_t ch; uint8_t auth; }; // auth: 0 open 1 WEP 2 WPA 3 WPA2 4 WPA2/3 5 WPA3 6 bedrijf 7 onbekend
struct Dev  { char name[24]; char kind[26]; int8_t rssi; bool warn; };

enum { CS_WIFI, CS_SEARCH, CS_LIST, CS_CONNECT, CS_ON, CS_NOWIFI, CS_NONE, CS_LOST };   // stand van het scherm Chromecast; vanaf CS_NOWIFI is het mislukt
enum { CAST_LIST = 12 };

struct Ui {
  tm now; bool timeOk, h12, trackOn;
  uint8_t bat; bool charging; float daysLeft; float mAhScreen, mAhRadio, mAhSleep;
  uint32_t steps, goal; uint16_t hist[24];
  uint8_t face, menu, theme, font, bg; uint16_t hide; uint32_t ms;   // ms: tijd voor de animaties, 0 = stilstaand
  // wifi
  Net nets[24]; uint8_t netCount, sel; bool busy; int8_t pmf;      // pmf: -1 onbekend, 0 uit, 1 optioneel, 2 verplicht
  uint8_t chanLoad[13], chanAps[13]; int8_t myChan; uint8_t chanNow, chanBest;
  // wacht
  uint16_t guardHist[13]; uint16_t guardRate; bool guardAlert; uint8_t guardCh; char guardTarget[33]; uint32_t guardSecs; uint32_t guardTotal;
  // ble
  Dev devs[24]; uint8_t devCount;
  bool trackFound; uint16_t trackMin; int8_t trackRssi; char trackKind[26];
  // ir
  uint8_t fn; uint8_t irFlash; const char* tvName; uint16_t learned; uint8_t learnState; uint8_t learnFn; const uint16_t* raw; uint16_t rawLen;
  uint8_t gfn, gtvState, gtvFlash; bool gtvSlow;                               // google tv: 0 koppelen 1 verbinden 2 verbonden
  // chromecast
  uint8_t castState, castFn, castFlash, castCount, castSel, castCan; bool castMedia, castPlaying, castLink; uint32_t castPos, castDur;
  char castList[CAST_LIST][32], castDev[32], castApp[32], castTitle[64];
  // geluid
  uint8_t db, dbPeak, dbHist[20];
  uint8_t memoState; uint32_t memoSecs, memoMax; uint8_t memoHist[24]; bool memoHas; // 0 klaar 1 opnemen 2 afspelen 3 opslaan
  // klok
  uint32_t swMs; bool swRun; uint32_t laps[3]; uint8_t lapCount;
  uint32_t timerLeft, timerTotal; bool timerRun; bool alarmOn; uint8_t alarmH, alarmM, alarmDays; // dagen: bit0 = zondag
  const char* alarmText;
  uint32_t pomoLeft, pomoTotal; bool pomoRun, pomoBrk; uint8_t pomoSel; Pomo pomo;
  // dobbelen: munt is 1 kop, 2 munt; diceTurn is de cosinus van de draaiende munt, onder nul zie je de andere kant
  uint8_t dice, diceVal[2]; bool diceLit; float diceTurn;
  // instellingen
  uint8_t keys, setSel; const char* setVal[SET_COUNT];
  // koppelen
  char apSsid[24], apPass[16], qr[80]; uint8_t pairState; char pairNet[33]; uint16_t pairLeft; // 0 qr 1 telefoon verbonden 2 testen 3 gelukt 4 mislukt
  char msg1[40], msg2[48]; float boot;                                         // boot: balk op het opstartscherm, 0 t/m 1
  int sunsetMin, sunriseMin;
};
typedef lgfx::LGFX_Sprite Cv;
enum { THEME_COUNT = 9, THEME_RED = 6 }; enum { BG_UIT, BG_STERREN, BG_GOLVEN, BG_SNEEUW, BG_CODE, BG_LICHT, BG_COUNT }; const char* bgName(int i);
const char* themeName(int i); const char* fontName(int i); int fontCount(); const char* faceName(int i);
const char* menuName(int i); const char* setName(int i); const char* setOpt(int set, int v);   // zelfde teksten op het horloge en op de webpagina
enum { MENU_GTV = 5, MENU_CAST = 6, MENU_MISSING = (SW_GTV ? 0 : 1 << MENU_GTV) | (SW_CAST ? 0 : 1 << MENU_CAST) };   // MENU_MISSING: niet in deze versie, altijd verborgen
int menuStep(uint16_t hide, int from, int dir);   // volgend (1) of vorig (-1) zichtbaar menu-item
enum { FACE_ALL = (1 << FACE_COUNT) - 1 };         // alle wijzerplaten verborgen: mag niet
int faceStep(uint16_t hide, int from);            // volgende zichtbare wijzerplaat; from als er geen andere is
enum { THEME_WEB = 9 }; uint32_t themeWeb(int i, int k);   // kleuren voor de webpagina: achtergrond, tekst, accent 1 en 2, de vijf menukleuren
bool uiAnimated(const Ui& u); void uiInit();
void uiDraw(Cv& c, Screen s, const Ui& u);
