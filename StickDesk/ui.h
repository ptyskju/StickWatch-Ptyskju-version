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
enum { GUARD_STOPS=4, CAST_STAYS=3 };                     // standen van "Stoppen op de accu" (Wifi-wacht) en "Verbonden blijven" (Chromecast)
extern uint8_t gLang;
#define TR(nl,en,pl) (gLang==LANG_PL?pl:gLang==LANG_NL?nl:en)
#define DESK_NAME "StickDesk"
#define DESK_VERSION "1.6.0"
#define AP_ADDR "192.0.2.1"                                // de pagina op het eigen netwerk van StickDesk, zie AP_IP in radio.cpp
// Welke tv-bediening meegaat. Standaard allebei; zet er een op 0 om hem weg te laten.
#ifndef DESK_GTV
#define DESK_GTV 1
#endif
#ifndef DESK_CAST
#define DESK_CAST 1
#endif
#define DESK_BUILD (DESK_GTV&&DESK_CAST?"":DESK_GTV?" · Google TV":DESK_CAST?" · Chromecast":"")

enum Screen : uint8_t { S_FACE, S_MENU, S_WIFI, S_WDETAIL, S_GUARD, S_CHAN, S_BLE, S_TRACK, S_REMOTE, S_LEARN,
                        S_SOUND, S_MEMO, S_STEPS, S_STOPW, S_TIMER, S_BATT, S_SETTINGS, S_PAIR, S_MSG, S_ALARM, S_GTV, S_POMO, S_CAST, S_DICE, S_WEATHER, S_BOOT, S_LINK, S_NETS, S_FORGET, S_COUNT, S_WEB };   // S_LINK: verbonden, met het adres; S_NETS: de opgeslagen netwerken; S_WEB: een instelling gaat naar de telefoon. Nieuwe komen achteraan: guideKept bewaart per nummer wat er geleerd is
enum { FACE_TOEREN, FACE_BLOK, FACE_ANALOOG, FACE_NIXIE, FACE_HORIZON, FACE_DIGI, FACE_RINGEN, FACE_RETRO, FACE_WOORD, FACE_CONSOLE, FACE_SYSTEEM, FACE_STANDBY, FACE_COUNT };
enum { MENU_COUNT = 19, SET_COUNT = 30 };   // het laatste menu-item is Instellingen en is nooit te verbergen
// In deze volgorde lopen de instellingen rond op StickDesk.
enum { SET_THEME, SET_FONT, SET_BG, SET_MOTION,          // uiterlijk
       SET_LIGHT, SET_OFF, SET_AUTO, SET_ROT,            // scherm
       SET_WRIST, SET_NRED, SET_NIGHT, SET_SOUND, SET_STYLE,   // wekken, nacht en geluid
       SET_ALARM, SET_ATIME, SET_CLOCK, SET_SYNC, SET_LANG,   // tijd en taal
       SET_TRACK, SET_TV, SET_TEMP, SET_WIND,            // apps
       SET_KEYS, SET_HOLD, SET_CLICK, SET_TIPS,          // knoppen
       SET_PLACE, SET_WEB, SET_PAIR, SET_NETS };         // plaats, browser en verbinden
enum { TV_BRANDS = 7 }; const char* tvBrand(int brand);
int setCount(int set);                                   // aantal standen; 0: hij opent iets, zoals Web
int setNth(int set, int i);                              // de waarde van stand i, in de volgorde waarin KEY1 ze langsgaat
int setAfter(int set, int v);                            // de waarde na v
int setStep(int i, int dir, bool autoRot);               // de volgende (1) of vorige (-1) instelling
// Een instelling overdragen aan de telefoon, scherm S_WEB: verbinden, de code, hulp als de telefoon op een ander netwerk zit, geen bekend netwerk gevonden, de pagina is open, er is iets bewaard.
enum : uint8_t { WEB_CONN, WEB_CODE, WEB_HELP, WEB_NONE, WEB_HERE, WEB_SAVED };
static_assert(SET_NETS == SET_COUNT - 1, "SET_-lijst klopt niet met SET_COUNT");

enum { KEYS_CLASSIC, KEYS_LAUNCHER, KEYS_GUIDE, KEYS_COUNT };   // knoppensets: classic zoals StickWatch 1.1.0, launcher zoals bmorcelli/Launcher, zie launcherKey(), of default (KEYS_GUIDE), voor een nieuwe StickDesk. Launcher staat op de plek van de vroegere set desk
enum { DICE_1, DICE_2, DICE_COIN, DICE_100, DICE_MODES };
enum { POMO_SETS = 3, POMO_MAX = 99 };
struct Pomo { uint8_t work[POMO_SETS], brk[POMO_SETS]; };   // werk- en pauzetijd in minuten, 1 t/m POMO_MAX
enum { CNT_SETS = 3, CNT_REPS = 99, CNT_ROUNDS = 10, CNT_MAX = 99999 };   // Teller: aantal voorkeuzes, meeste herhalingen en sets, en hoe ver de gewone teller gaat
struct Count { uint8_t reps[CNT_SETS], sets[CNT_SETS]; };
struct Net  { char ssid[33]; uint8_t bssid[6]; int8_t rssi; uint8_t ch; uint8_t auth; bool saved; }; // auth: 0 open 1 WEP 2 WPA 3 WPA2 4 WPA2/3 5 WPA3 6 bedrijf 7 onbekend
struct Dev  { char name[24]; char kind[26]; int8_t rssi; bool warn; };

enum { SAVED_MAX = 5 };                                   // zoveel wifi-netwerken onthoudt StickDesk
enum : uint8_t { PS_QR, PS_PHONE, PS_TEST, PS_OK, PS_FAIL, PS_HOT, PS_SCAN };   // koppelen: qr-code, telefoon verbonden, testen, gelukt, mislukt, wachten tot de hotspot aangaat, netwerken zoeken
enum : uint8_t { PW_NONE, PW_PASS, PW_GONE };             // waarom het mislukte: geen antwoord, verkeerd wachtwoord, netwerk niet gevonden
enum { CS_WIFI, CS_SEARCH, CS_LIST, CS_CONNECT, CS_ON, CS_NOWIFI, CS_NONE, CS_LOST };   // stand van het scherm Chromecast; vanaf CS_NOWIFI is het mislukt
enum { CAST_LIST = 12 };

// Het weer. Temperaturen in tienden °C; het scherm rekent om.
enum : uint8_t { WX_CLEAR, WX_PARTLY, WX_CLOUDY, WX_FOG, WX_DRIZZLE, WX_RAIN, WX_SNOW, WX_STORM, WX_NIGHT = 16 };   // WX_NIGHT komt erbij als het donker is
enum : uint8_t { WXM_NONE, WXM_BUSY, WXM_OK, WXM_FAIL };   // wxMark: wat de hond zegt na een verzoek om nieuw weer
enum : uint8_t { WXS_OK, WXS_PLACE, WXS_PAIR, WXS_WAIT, WXS_FAIL };   // te zien: het weer, geen plaats ingevuld, geen wifi gekoppeld, bezig, mislukt
enum : uint8_t { LOC_NONE, LOC_GUESS, LOC_OWN };         // de plaats: geen, geraden uit de tijdzone bij het koppelen, of zelf ingevuld. Het weer gebruikt alleen de laatste
enum { PLACE_LEN = 40 };                                 // ruimte voor de plaatsnaam, met de afsluitende 0
enum { WX_STRIP = 6 };                                   // uren in de strook
enum : uint8_t { WXP_MAIN, WXP_DAY, WXP_FEEL, WXP_WIND, WXP_RAIN, WXP_COUNT };   // de schermen van de app Weer, in volgorde
enum : uint8_t { WU_KMH, WU_MS, WU_MPH, WU_COUNT };      // eenheid voor de wind
enum : uint8_t { WXT_DRY, WXT_TODRY, WXT_TOWET, WXT_WET };   // neerslag: blijft droog, wordt droog om turnH, begint om turnH, houdt aan
struct WxNow { int16_t t, hi, lo, next[WX_STRIP]; uint8_t c; bool night, old; uint8_t atH, atM;   // old: niet meer bijgewerkt sinds atH:atM
  uint8_t has; int16_t feel; uint8_t hum, wind, gust, dir, rain, turn, turnH; };   // has: bit per WXP_ waarvoor gegevens zijn; wind en gust in km/u, gust 0 = onbekend; dir: windstreek 0 t/m 7 waar de wind vandaan komt, 0 = noord; rain: kans in dit uur, %
int wxStep(const WxNow& w, int page, int dir = 1);       // het volgende (1) of vorige (-1) scherm waarvoor er gegevens zijn

// Stukjes voor de vakken van een wijzerplaat. De volgorde ligt vast: ze staan zo in het geheugen van StickDesk.
enum Piece : uint8_t { P_NONE, P_STEPS, P_BAT, P_DAY, P_SEC, P_SUN, P_TEMP, P_DATE, P_WDAY, P_DM, P_MON, P_ALARM, P_HILO, P_LEFT, P_WEEK, P_FEEL, P_WIND, P_RAIN, P_DOG, P_COUNT };
enum : uint8_t { PG_NONE, PG_TIME, PG_WX, PG_APPS, PG_BAT };   // waar een stukje zijn waarde vandaan haalt; de instellingenpagina zet ze zo bij elkaar: leeg, tijd en datum, weer en zon, apps, accu
enum : uint8_t { K_TEXT, K_GAUGE, K_SMALL, K_DOG };      // vak: alles behalve de hond, alleen iets met een meter, alleen korte waarden, of alles en hoog genoeg voor de hond
enum { SLOTS = 6 };
struct Zone { uint8_t x, y, w, h; };                      // w 0: dit vak bestaat niet in deze stand
struct Slot { uint8_t kind, def; Zone land, tall; };
extern const Slot SLOT[FACE_COUNT][SLOTS];
bool pieceFits(uint8_t piece, uint8_t kind); const char* pieceName(uint8_t piece); uint8_t pieceGroup(uint8_t piece); bool pieceWx(uint8_t piece);   // pieceWx: heeft het opgehaalde weer nodig
void slotsReset(uint8_t s[FACE_COUNT][SLOTS]);          // de standaardstukjes: zo ziet elke wijzerplaat eruit als er niets gekozen is

struct Ui {
  uint8_t slot[FACE_COUNT][SLOTS];
  tm now; bool timeOk, h12, trackOn;
  uint8_t bat; bool charging; float daysLeft; float mAhScreen, mAhRadio, mAhSleep;
  uint8_t batPage; uint16_t batMv, batUsb, batFull, batCalc; uint8_t lcd[3];   // tweede bladzijde van Accu, in mV: gemeten, de kabel, waar deze accu vol is, en waar het percentage uit komt
  uint32_t steps, goal; uint16_t hist[24];
  uint8_t face, menu, theme, font, bg; uint32_t hide; uint32_t ms;   // ms: tijd voor de animaties, 0 = stilstaand
  // wifi
  Net nets[24]; uint8_t netCount, sel; bool busy; int8_t pmf;      // pmf: -1 onbekend, 0 uit, 1 optioneel, 2 verplicht
  uint8_t chanLoad[13], chanAps[13]; int8_t myChan; uint8_t chanNow, chanBest;
  // wacht
  bool guardStop; uint16_t guardHist[13]; uint16_t guardRate; bool guardAlert; uint8_t guardCh; char guardTarget[33]; uint32_t guardSecs; uint32_t guardTotal;
  // ble
  Dev devs[24]; uint8_t devCount;
  bool trackFound; uint16_t trackMin; int8_t trackRssi; char trackKind[26];
  // ir
  uint8_t fn; uint8_t irFlash; const char* tvName; uint16_t learned; uint8_t learnState; uint8_t learnFn; const uint16_t* raw; uint16_t rawLen;
  uint8_t gfn, gtvState, gtvFlash; bool gtvSlow;                               // google tv: 0 koppelen 1 verbinden 2 verbonden
  // chromecast
  uint8_t castState, castFn, castFlash, castCount, castSel, castCan, castNets; bool castMedia, castPlaying, castLink; uint32_t castPos, castDur;
  char castList[CAST_LIST+1][32], castNet[33], castDev[32], castApp[32], castTitle[64];
  // geluid
  uint8_t db, dbPeak, dbHist[20];
  uint8_t memoState; uint32_t memoSecs, memoMax; uint8_t memoHist[24]; bool memoHas; // 0 klaar 1 opnemen 2 afspelen 3 opslaan
  // klok
  uint32_t swMs; bool swRun; uint32_t laps[3]; uint8_t lapCount;
  uint32_t timerLeft, timerTotal; bool timerRun; bool alarmOn; uint8_t alarmH, alarmM, alarmDays; // dagen: bit0 = zondag
  const char* alarmText; uint8_t alarmApp;               // alarmApp: menu-item waar de melding bij hoort, voor kleur en icoon
  uint32_t pomoLeft, pomoTotal; bool pomoRun, pomoBrk; uint8_t pomoSel; Pomo pomo;
  uint32_t cntN; uint8_t cntSel, cntReps, cntSets; Count cnt;   // teller: aantal klikken; keuze 0 telt gewoon door, daarna komen de voorkeuzes. cntReps en cntSets: waar hij nu mee telt
  // dobbelen: munt is 1 kop, 2 munt; diceTurn is de cosinus van de draaiende munt, onder nul zie je de andere kant
  uint8_t dice, diceVal[2]; bool diceLit; float diceTurn;
  // weer
  WxNow wx; uint8_t wxState; bool wxBusy, fahr; uint8_t wxMark, wxPage, windUnit;
  // instellingen
  bool rev;                                              // de laatste druk ging naar de vorige keuze: dan beweegt alles de andere kant op
  uint8_t glide; int8_t dotFrom;                          // de actieve stip is onderweg: hoe ver, 1 t/m 100 (0 = staat stil), en waar hij vandaan komt
  uint8_t keys, setSel, rot; bool autoRot; uint8_t setAt[SET_COUNT]; const char* setVal[SET_COUNT];   // setAt: de waarde van een instelling met standen; setVal: de tekst bij een instelling die iets opent
  uint8_t webState, webFor, webLast; bool webLost; char webUrl[32], webNew[33];   // S_WEB: WEB_, voor welke instelling, welke er het laatst bewaard is, of wifi net wegviel, het adres in de code en de naam van een nieuw netwerk
  // koppelen
  char apSsid[24], apPass[16], qr[80]; uint8_t pairState; char pairNet[33]; uint16_t pairLeft; uint8_t pairWhy; bool pairHot, pairClock, linkNoNet;   // pairState: PS_, pairWhy: PW_, pairClock: de tijd is net gelijkgezet, linkNoNet: verbonden, maar er is geen internet
  char linkNet[33], linkIp[16], linkUrl[40];                                   // het netwerk waar StickDesk op zit en het adres van de instellingenpagina
  char saved[SAVED_MAX][33]; uint8_t savedCount, savedSel, savedHot;           // savedSel: 0 is Wifi toevoegen, daarna de netwerken; savedHot: bit per netwerk dat een hotspot is
  char msg1[40], msg2[48]; float boot;                                         // boot: balk op het opstartscherm, 0 t/m 1
  int sunsetMin, sunriseMin;
};
typedef lgfx::LGFX_Sprite Cv;
enum { THEME_COUNT = 10, THEME_NEON = 1, THEME_RED = 6, THEME_OLD = 9 }; enum { BG_UIT, BG_STERREN, BG_GOLVEN, BG_SNEEUW, BG_CODE, BG_LICHT, BG_COUNT }; const char* bgName(int i);
const char* themeName(int i); const char* fontName(int i); int fontCount(); const char* faceName(int i);
const char* menuName(int i); const char* setName(int i); const char* setOpt(int set, int v);   // zelfde teksten op StickDesk en op de webpagina
enum { MENU_GTV = 5, MENU_CAST = 6, MENU_WEATHER = 10, MENU_TIMER = 13, MENU_POMO = 14, MENU_COUNTER = 15, MENU_MISSING = (DESK_GTV ? 0 : 1 << MENU_GTV) | (DESK_CAST ? 0 : 1 << MENU_CAST) };   // MENU_MISSING: niet in deze versie, altijd verborgen
int menuStep(uint32_t hide, int from, int dir);   // volgend (1) of vorig (-1) zichtbaar menu-item
enum { FACE_ALL = (1 << FACE_COUNT) - 1 };         // alle wijzerplaten verborgen: mag niet
int faceStep(uint16_t hide, int from, int dir = 1);   // volgende (1) of vorige (-1) zichtbare wijzerplaat; from als er geen andere is
enum { THEME_WEB = 10 }; uint32_t themeWeb(int i, int k);   // kleuren voor de webpagina: achtergrond, tekst, accent 1 en 2, de vijf menukleuren en die van COL_ACC
int uiDots(Screen s, const Ui& u, int& at);  // aantal dingen waar je hier doorheen loopt en welke er staat; onder de 2 zijn er geen stippen
enum { DOTS = 5 };                                       // zoveel stippen passen er; is er meer, dan schuiven ze door
enum { DOG_STEP = 220 };                                 // ms per stap van de hond
int uiAnimated(const Ui& u, bool tall);                  // beweegt er iets op deze wijzerplaat? Zo ja: ms per beeld, anders 0
void uiInit();
void uiDraw(Cv& c, Screen s, const Ui& u);               // het scherm in rust
bool uiShow(Cv& c, Screen s, Ui& u, uint32_t t, bool on);  // hetzelfde, met de beweging erheen; true: nog onderweg, dus meteen weer aanroepen. on=false: niets beweegt
// Knoppenset guide, zie guide.h. Per scherm staat er een lijst van wat elke knop doet; labels, infoscherm en actie lezen allemaal dezelfde.
struct Act { const char* word; void (*run)(); int ms; const char* no; };   // word: nullptr = niets. ms: zo lang vasthouden, bij een druk 0. no: waarom het nu niet kan
struct View { Act tap[3], hold[3]; bool live, watch; uint8_t out; };  // [0] KEY1, [1] KEY2, [2] aan/uit; daar is ms 0 bij hold: twee keer drukken. live: er loopt hier iets waar je naar kijkt, dan geen uitleg eroverheen. watch: classic en launcher, de knoppen doen zelf hun werk en guide.h legt alleen uit. out: bit 0 KEY1, bit 1 KEY2: lang ingedrukt sluit die het infoscherm
enum { TIPS_ON, TIPS_OFF=2 }; enum { GS_TICK, GS_LAND, GS_NO, GS_COUNT };   // geluid: ingedrukt, vasthouden gelukt, kan niet
enum { GUIDE_VER=4, GUIDE_OLD=2, GUIDE_SCREENS=32, GUIDE_DONE=80 }; struct GuideSaved { uint8_t ver, click, tips, back, n[GUIDE_SCREENS][3]; }; extern GuideSaved guideKept;   // bewaard: knopgeluid, uitleg, hoe vaak je al terugging, en per scherm hoe ver elk label geleerd is; zie gLearn() in guide.h
void guideInit(View (*view)(), void (*play)(int sound));
void guidePress(int k, uint32_t t);                      // 1 = KEY1, 2 = KEY2, 3 = aan/uit-knop
bool guideRelease(int k, uint32_t t);                    // true: de aan/uit-knop is kort ingedrukt
bool guideTick(Screen s, uint32_t t, bool rest, bool quiet);   // elke lus; true: er is iets te tekenen. rest: het scherm staat stil, quiet: hier geen uitleg
void guideClean(Cv& c); void guideDraw(Cv& c, const Ui& u, bool move);   // de labels weghalen voor uiShow(), en erna weer erop
void guideHeld(int k, uint32_t t);                     // alleen bij watch: vasthouden is gelukt, vlak voor de knop zijn werk doet
void guideReset(); bool guideInfo(), guideBusy(), guideDown();   // alles weg; infoscherm open; er loopt iets waar het scherm voor aan moet blijven; knop ingedrukt
size_t bmpSize(int w, int h); void bmpWrite(uint8_t* out, const uint8_t* px, int w, int h);   // px: de punten van een Cv van 16 bits, als bmp voor de instellingenpagina
