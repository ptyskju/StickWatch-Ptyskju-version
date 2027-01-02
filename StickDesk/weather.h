// Het weer van Open-Meteo: ophalen, uitlezen en omrekenen naar nu. Uitlezen en omrekenen bevatten geen hardware-aanroepen, zodat het ook op een pc te testen is.
#pragma once
#include "ui.h"
enum { WX_HOURS = 30 };
enum : uint8_t { WX_NONE = 255 };                        // onbekende waarde in WxMore
struct WxMore { int16_t feel; uint8_t hum, wind, gust, dir; };   // gevoel in tienden °C, vocht in %, wind en vlagen in km/u, dir als in WxNow
struct Wx { uint32_t at, h0; int16_t t, hi[2], lo[2], ht[WX_HOURS]; uint8_t c, hc[WX_HOURS]; WxMore m, hm[WX_HOURS]; uint8_t hr[WX_HOURS]; };   // tijden in UTC, temperaturen in tienden °C. at: opgehaald, 0 = niets; h0: uur van ht[0]; hi en lo: vandaag en morgen; c en hc: WX_ met WX_NIGHT; m en hm: de rest, nu en per uur; hr: kans op neerslag in het uur VOOR dat tijdstip, zo levert Open-Meteo die
bool wxParse(const char* json, Wx& w);                       // false als er iets ontbreekt; w is dan niet bruikbaar. Gevoel, wind en neerslag mogen ontbreken
bool wxView(const Wx& w, uint32_t now, uint32_t oldAfter, WxNow& v);   // false als er voor nu geen verwachting meer is
#ifndef HOST_TEST
bool wxFetch(float lat, float lon, Wx& w);                   // via de verbinding die er al is
enum : uint8_t { WX_OWN, WX_LENT, WX_TAKE };                  // wifi: zelf verbinden, geleend van een ander, of overgenomen van een ander (en dan ook zelf uitzetten)
void wxStart(float lat, float lon, uint8_t shared, bool clock, bool weather = true, bool calm = false);   // in een eigen taak, zodat het scherm doorloopt; shared: WX_OWN enzovoort; clock: ook de tijd gelijkzetten; calm: er wacht niemand op, zie wifiOnline()
enum { WXR_IDLE, WXR_BUSY, WXR_OK, WXR_FAIL, WXR_DEAD };                // DEAD: mislukt, en dit netwerk heeft geen internet
enum : uint8_t { WXC_NO, WXC_ASKED, WXC_SET }; extern uint8_t wxClock;   // na wxPoll: is om de tijd gevraagd, en is hij gelijkgezet?
uint8_t wxPoll(Wx& w);                                       // de uitslag komt een keer
bool wxHalt();                                               // vraagt de taak op te houden, zonder te wachten; true: hij is klaar. Daarna wxStop()
void wxStop();                                               // wacht tot de taak klaar is
#endif
