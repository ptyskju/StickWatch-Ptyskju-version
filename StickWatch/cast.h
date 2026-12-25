// Chromecast via het eigen wifi-netwerk: zoeken, verbinden en bedienen in een eigen taak, zodat het scherm doorloopt.
#pragma once
#include "ui.h"
#if SW_CAST
void castStart();
bool castTick(Ui& u);                     // neemt de toestand over; true als er iets te tekenen valt
bool castKey(uint8_t fn);                 // CAST_PLAY t/m CAST_DEVICE
void castPick(uint8_t i);                 // keuze uit u.castList
void castStop();                          // wacht tot de taak klaar is en zet wifi uit
#else
inline void castStart(){} inline bool castTick(Ui&){ return false; } inline bool castKey(uint8_t){ return false; } inline void castPick(uint8_t){} inline void castStop(){}
#endif
