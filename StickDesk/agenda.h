// De agenda: alles wat op een tijd moet gebeuren, op een plek. Ook hier geen hardware-aanroepen: de tijd komt mee, zodat elke nacht op een pc na te spelen is.
// Er valt niets aan te melden en er staat niets dubbel. plan() in desk.cpp vult de tabel elke keer opnieuw uit de stand zelf (rt.timer, rt.pomo, wxNext, ...); deepSleep(), background() en loop() lezen allemaal dezelfde.
#pragma once
#include <stdint.h>
enum : uint8_t { AG_TIMER, AG_POMO, AG_ALARM, AG_HOUR, AG_TRK, AG_WX, AG_CLOCK, AG_COUNT };   // meldingen in de volgorde waarin ze gaan; AG_HOUR: stappen per uur, zonder radio. Dan kijkt plan() ook opnieuw naar nacht, zomertijd en accu
enum : uint8_t { AGB_RING = 1<<AG_TIMER|1<<AG_POMO|1<<AG_ALARM, AGB_BLE = 1<<AG_TRK, AGB_NET = 1<<AG_WX|1<<AG_CLOCK, AGB_RADIO = AGB_BLE|AGB_NET };
enum { AG_GAP = 30, AG_ROOM = 60, AG_LATE = 600 };       // s. GAP: pas zo lang na het inslapen de radio aan; ROOM: geen radio als er zo snel een melding komt; LATE: zo lang na zijn tijd gaat de wekker nog
struct Agenda { uint32_t at[AG_COUNT], ride[AG_COUNT]; };   // at: dan moet het, 0 = nooit; ride: vanaf dan mag het mee als de wifi toch aangaat, 0 = nooit
uint8_t  agDue(const Agenda& a, uint32_t now);           // wat er nu moet, een bit per AG_. Een melding gaat voor: dan blijft de radio uit
uint32_t agWake(const Agenda& a, uint32_t now);          // wanneer StickDesk wakker moet worden, altijd na now
int64_t  agSleepUs(uint32_t wake, int64_t nowMs, float ppm);   // hoe lang dat is op de slaapklok, die ppm naast de echte tijd loopt; minstens 1 s
uint32_t agLocal(uint32_t from, int h, int m, uint8_t days = 0x7F);   // de eerste keer na from dat het hier h:m is, op een van deze dagen (bit 0 = zondag); 0 = nooit
uint32_t agAlarm(uint32_t seen, uint32_t now, int h, int m, uint8_t days);   // de wekker die nu moet of de eerstvolgende. seen: tot en met dan is hij bekeken, zie agSeen()
uint32_t agSeen(uint32_t seen, uint32_t now);            // er is nu gekeken. Een kleine stap terug van de klok maakt niets ongedaan; een grote wel, want dan stond hij fout
uint32_t agHour(uint32_t now);                           // het volgende hele uur hier, plus een seconde
uint32_t agClock(uint32_t last, uint32_t asked, uint32_t went, bool rides);   // wanneer de tijd zelf wifi mag aanzetten. last: laatst gelijkgezet, 0 = nooit; asked: laatst een tijdserver gevraagd die zweeg; went: laatst wifi voor aangezet; rides: kan met het weer mee

// Aftellen, voor Timer en Pomodoro. Ligt vast: staat als geheel onder "pomo" in flash.
struct Down { uint32_t end, left, total; bool run, brk; };   // end: hoe laat klaar, als hij loopt; left: wat er stond bij de laatste keer starten of stoppen, 0 = nog niet begonnen; brk: alleen Pomodoro, dit is de pauze
static_assert(sizeof(Down) == 16, "Pomodoro uit flash past niet meer");
uint32_t downLeft(const Down& d, uint32_t now, uint32_t full);   // full: de hele tijd, voor als hij nog niet begonnen is
bool downStart(Down& d, uint32_t now, uint32_t full);    // begint, of gaat verder; false: liep al
bool downStop(Down& d, uint32_t now);                    // pauze; false: stond al stil, of is net klaar en moet dat nog melden
void downReset(Down& d);
void downAge(Down& d, uint32_t now);                     // net uit flash: te oud is vergeten, en loopt de klok achter, dan nooit meer dan de hele tijd
bool     clockSmall(int64_t err, int64_t last, int64_t now);   // kan dit de slaapklok zijn, die er langzaam naast loopt?
int64_t  clockFix(int64_t err, int64_t start, int64_t last, int64_t now);   // alles in ms. De klok is err verzet, naar now, en liep gelijk op last (0 = nooit): hoeveel schuift mee wat op start begon? Liep hij er langzaam naast, dan alleen wat hij er toen al naast zat; stond hij gewoon fout, dan alles
void downFix(Down& d, int64_t err, int64_t last, int64_t now);
