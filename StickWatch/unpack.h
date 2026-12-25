// Lettertypen en Nixie-cijfers staan ingepakt in flash en worden bij het eerste gebruik uitgepakt in PSRAM. Na diepe slaap is dat weer leeg.
#pragma once
#include <stddef.h>
#include <stdint.h>
uint8_t* unpack(const uint8_t* z, size_t zn, size_t n);   // geeft n bytes, of nullptr als er geen geheugen is; blijft staan tot de volgende slaap
extern uint32_t unpackUs, unpackN;                        // hoe lang het uitpakken tot nu toe duurde, en hoeveel keer
