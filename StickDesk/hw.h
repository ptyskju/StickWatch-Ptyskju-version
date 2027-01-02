// Hardware van de StickS3: voedingschip M5PM1, bewegingssensor BMI270, infrarood.
#pragma once
#include <M5Unified.h>
#define PIN_KEY1 11
#define PIN_KEY2 12
#define PIN_IRQ  13
#define PIN_IR_TX 46
#define PIN_IR_RX 42

void     i2cStart();                       // alleen nodig als M5.begin() niet is aangeroepen
void     pm1Wake();
void     pm1Setup();                       // bewegingssignaal doorgeven aan GPIO13
void     pm1ClearIrq();
void     pm1BeforeSleep();                 // scherm- en geluidsvoeding uit, voedingschip laten slapen
void     pwrAwake(bool own);               // wakker: aan/uit-knop zelf afhandelen, of (own=false) het fabrieksgedrag houden
void     pwrWakes();                       // na pm1Setup(): een druk op de aan/uit-knop wekt StickDesk in plaats van hem te herstarten
void     pm1Wakes(bool wrist);             // na pm1Setup(): de lader insteken wekt StickDesk; wrist: de polsbeweging ook
void     pwrAsleep(bool own);              // klik = herstart, dubbelklik = uit, 2 s = downloadstand; own: die laatste op slot
enum { PWR_NONE, PWR_CLICK, PWR_HOLD };
enum { PWR_HOLD_MS = 3000 };              // zo lang vasthouden = uit; staat ook in web/settings.html en de README's
bool     pwrHeld();                        // wordt nu ingedrukt, nog geen PWR_HOLD: dan niet gaan slapen, anders gaat StickDesk niet uit
int      pwrPoll();                        // elke lus aanroepen; altijd PWR_NONE bij fabrieksgedrag
bool     pwrHolds();                       // false: oude chip die vasthouden niet kan melden, daar is dubbelklik = uit
const char* pwrInfo();                     // chipversie en laatste knopstand, voor onderzoek
void     pwrOff();                         // wacht op loslaten en schakelt de voeding uit
uint16_t batteryMv();
uint16_t usbMv();
void     lcdDrain();
uint8_t  pwrCause();
bool     pwrNow();
void     pwrAgain();
uint8_t  lcdState();
bool     usbPower();
bool     charging();                       // de lader is bezig; false als de accu vol is of er geen lader aan zit
void     chargeLed(bool on);               // de groene led
uint8_t  batteryPct(uint16_t mv);

bool     imuSetup(uint8_t wristWake, uint8_t rot);
bool     imuSteps(uint32_t& count);
void     imuDump();
uint8_t  imuPoll(int16_t* v);
int      imuTurn(uint8_t rot);             // welke stand past bij hoe StickDesk nu staat; rot zelf als dat niet duidelijk is
void     wakeRead(uint8_t* o);

enum { FAST_BOOT = 1, FAST_DRAW = 2, FAST_CAST = 4, FAST_WX = 8 };
void     cpuFast(uint8_t who, bool on);    // 240 MHz zolang iemand dat nodig heeft, anders 80

void     irPower(bool on);
bool     irSendRaw(const uint16_t* us, uint16_t n, uint32_t hz = 38000);
int      irSelfTest();                     // zendt en luistert tegelijk; aantal ontvangen pulsen
bool     irSendKey(uint8_t brand, uint8_t key);
void     irLearnStart();
bool     irLearnPoll(uint16_t* us, uint16_t& n, uint16_t maxN);  // true zodra er een code binnen is
void     irLearnStop();
void     irSniff(uint32_t ms);
int      irMirror(uint32_t code, uint32_t* seenCode);
bool     irDecode32(const uint16_t* us, uint16_t n, uint32_t& code);
bool     irValid(const uint16_t* us, uint16_t n);
