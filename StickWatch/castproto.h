// Het Google Cast-protocol (CASTV2), los van wifi en scherm zodat het ook op een pc te testen is.
// Elk bericht is een protobuf CastMessage met een lengte van 4 bytes ervoor; de inhoud is JSON.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>

enum { CAST_PLAY, CAST_BACK, CAST_FWD, CAST_STOP, CAST_DEVICE, CAST_FN };   // de knoppen op het scherm; CAST_DEVICE kiest een ander apparaat
enum { CAST_MAX = 65536 };                // grootste bericht dat een Chromecast stuurt

struct CastInfo {
  bool ready;                             // het apparaat heeft zijn toestand gestuurd
  bool app, media, playing;               // app: er draait iets; media: er is iets te bedienen
  uint8_t can;                            // bit per knop: nu bruikbaar
  char appName[32], title[64];
  float pos, dur;                         // seconden; dur 0 = onbekend of live
};

class CastLink {
 public:
  typedef bool (*Send)(void* ctx, const uint8_t* data, size_t n);
  void begin(Send s, void* ctx, uint32_t ms);
  bool message(const uint8_t* d, size_t n, uint32_t ms);   // een bericht zonder de lengte ervoor; true als er iets te tekenen valt
  bool tick(uint32_t ms);                 // regelmatig aanroepen; false: verbinding weg
  bool command(uint8_t fn, uint32_t ms);  // false: kan nu niet
  CastInfo info(uint32_t ms) const;
 private:
  bool put(const char* to, const char* ns, const std::string& json);
  bool receiver(const void* root);
  bool media(const void* root, uint32_t ms);
  void noMedia(); void noApp();
  float now(uint32_t ms) const;
  Send send_ = nullptr; void* ctx_ = nullptr; bool closed = false, ok = false;
  uint32_t heard = 0, pinged = 0, req = 0, posT = 0, seekT = 0; float seekTo = -1, rate = 1;
  std::string transport, session; bool joined = false, buffering = false; int64_t mediaId = -1; uint32_t cmds = 0;
  CastInfo st = {};
};
void castFold(char* out, size_t size, const char* utf8);   // vervangt letters die niet in het lettertype zitten (ł wordt l)
