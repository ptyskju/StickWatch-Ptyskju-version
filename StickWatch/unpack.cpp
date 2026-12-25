#include "unpack.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <rom/miniz.h>          // zit in het ROM van de chip en kost dus geen flash

uint32_t unpackUs=0,unpackN=0;
uint8_t* unpack(const uint8_t* z,size_t zn,size_t n){
  uint32_t t=micros(); uint8_t* out=(uint8_t*)ps_malloc(n); auto* s=(tinfl_decompressor*)heap_caps_malloc(sizeof(tinfl_decompressor),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT); if(!s) s=(tinfl_decompressor*)malloc(sizeof(tinfl_decompressor));   // intern is sneller
  bool ok=false; if(out&&s){ tinfl_init(s); size_t in=zn,got=n; ok=tinfl_decompress(s,z,&in,out,out,&got,TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF)==TINFL_STATUS_DONE&&got==n; }
  free(s); if(!ok){ free(out); out=nullptr; } unpackUs+=micros()-t; unpackN++; return out; }
