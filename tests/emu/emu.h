// An emulated StickS3, so StickDesk's real code runs on a computer: desk.cpp, ui.cpp, hw.cpp, radio.cpp, cast.cpp, weather.cpp and sound.cpp, unchanged.
//
// Time is virtual: a night takes a fraction of a second, and every run is the same. Deep sleep is real in the way that matters: all variables go back to
// their start values, only RTC_DATA_ATTR and flash survive, and setup() runs again. The power chip (M5PM1) and the motion sensor (BMI270) answer on the
// I2C bus with registers, so hw.cpp and the Bosch driver run too. Buttons go through M5Unified's own Button_Class. The display is a chip too (ST7789):
// M5GFX's own driver sends it commands and pixels, so a wrong rotation, offset or colour order shows.
//
// What it can't tell you: real current, radio range, drawing speed, and anything the chip manuals got wrong. The mAh it reports come from fixed
// assumptions (see Current below). Use them to compare two versions, not as a promise.
#pragma once
#include <stdint.h>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace emu {
enum { KEY1 = 1, KEY2 = 2, POWER = 3 };
using Bytes = std::vector<uint8_t>;

// ---- The world around the device. Change it from a test at any moment. -------------------------------------------------------------
struct Ap { std::string ssid, pass; int rssi = -55, ch = 6; bool internet = true, hidden = false, up = true; uint8_t auth = 3, pmf = 1; uint8_t mac[6] = {2, 0, 0, 0, 0, 1}; };   // auth as wifi_auth_mode_t; pmf 0 none, 1 optional, 2 required
struct Tag { uint8_t addr[6]; int rssi = -60; std::string name; Bytes maker; std::vector<uint16_t> services; std::vector<std::pair<uint16_t, Bytes>> data; uint8_t type = 1; bool near = true; };   // a Bluetooth LE device; maker: manufacturer data, company id first
struct ChromeDev { std::string id, name, ssid; uint8_t ip[4] = {192, 168, 1, 50}; uint16_t port = 8009; bool up = true; };
// The far end of a TLS connection. got() receives what StickDesk sends; what you append to out arrives at StickDesk. Set closed to hang up.
struct Peer { std::string out; bool closed = false; virtual ~Peer() {} virtual void got(const std::string& bytes) = 0; virtual void tick() {} };
struct Tone { int64_t us; uint16_t hz, ms; bool own; }; struct Click { int64_t us; std::vector<int16_t> wave; uint32_t hz; };   // own: with a wave of its own instead of the library's
struct Ir { int64_t us; uint32_t hz; std::vector<uint16_t> t; };
struct Event { int64_t us; std::string what; };            // the log: wakes, sleeps, Wi-Fi, Bluetooth, flash writes
struct Reply { int code = 0; std::string type, body; std::map<std::string, std::string> head; };
struct Stats { uint32_t boots, wakes, joins, scans, bleScans, tls, flash, frames, sntp; double wifiS, bleS, awakeS, sleepS, litS, fastS, mAh; };   // since the last call of stats(true)

// Assumed current in mA. Sleep, CPU, backlight and radio are the figures StickDesk uses for its own Battery screen.
struct Current { double sleep = .11, cpu = 28, fast = 22, light = .09, wifi = 70, modem = 15, ble = 57, led = 1, sound = 8; };

struct World {
  std::deque<Ap> aps; std::vector<Tag> tags; std::vector<ChromeDev> casts; std::map<std::string, std::function<std::shared_ptr<Peer>()>> servers;   // servers: "host:port"
  bool ntp = true, tvNear = false; double ppm = 0;           // ppm: how fast the sleep clock runs, + is fast
  double pct = 80; bool usb = false, host = false, lazy = false; double chargeMa = 180, liftMv = 110, afterMv = 0, topMv = 4150;   // topMv: where this battery rests when it is full   // usb: 5 V on the cable, host: a computer on it, lazy: the charger does nothing
  int16_t acc[3] = {0, 8192, 0}; uint32_t steps = 0; std::function<int16_t(double)> mic;   // acc: 8192 = 1 g, this is upright; mic: sample at this time in s
  bool ledHigh = true;                                       // the LED is lit when the power chip drives its pin high. So says the schematic (Q3, R28), and the owner saw it lit all the time on the old firmware, which fits only this way round
  uint8_t pmFw = 6;                                         // firmware of the power chip; below 6 it can't report a held button
  std::function<std::string(const std::string& request)> meteo;   // the weather service: request in, the whole HTTP answer out. Empty = a good default
  Current mA;
  std::vector<Tone> tones; std::vector<Click> clicks; std::vector<Ir> ir; std::vector<Event> log; std::string serial; std::map<std::string, Bytes> files;
  std::map<std::string, std::map<std::string, Bytes>> nvs;   // flash, by namespace and key
};
extern World& W;

// ---- Driving it -------------------------------------------------------------------------------------------------------------------
void date(const char* utc);                                // the real time, "2026-12-22 15:51:36". The device only learns it over Wi-Fi or from deviceClock()
int64_t trueMs(); int64_t deviceMs(); void deviceClock();  // deviceClock: set the clock of the device to the real time
void on();                                                 // power on from nothing: RTC memory empty. Returns when setup() is done
void reset();                                              // what the power chip does after a click in the factory setting
void run(double ms);                                       // let time pass; the device runs or sleeps
bool until(const std::function<bool()>& ok, double maxMs); // run until ok() is true, looked at every 5 ms
void press(int key, double ms = 80); void hold(int key, double ms = 700); void both(double ms = 400);   // press and release, and a little time after it
void down(int key); void up(int key);
void plug(bool usb, bool host = false); void wrist(); void walk(uint32_t steps); void turnTo(int rot);   // wrist: the sensor sees a wrist turn. turnTo: 0 to 3, as cfg.rot
void pmPoke(uint8_t r, uint8_t v); bool asleep(); bool off(); bool displayOk(); bool ledLit(); int backlight(); bool power5v(); bool speakerOn(); // off: the power chip has cut the power; displayOk: the display was started properly, so what is drawn can be seen; power5v: the infrared LED and receiver have power; speakerOn: the amplifier draws current, sound or not
double batteryPct();
void type(const std::string& s);                           // over USB serial
Reply http(const std::string& method, const std::string& path, const std::vector<std::pair<std::string, std::string>>& args = {}, const std::map<std::string, std::string>& head = {});   // the phone's browser, code 0 = nobody answers
bool pageUp();                                             // is a web server running?
void phone(bool connected);                                // a phone on StickDesk's own network
Bytes dns(const Bytes& query);
void irCode(const std::vector<uint16_t>& us);              // another remote, pointed at StickDesk
void air(const Bytes& frame, int ch, int rssi = -50, int type = 0);   // a Wi-Fi frame passes by; type as wifi_promiscuous_pkt_type_t
void tvLink(bool up);                                      // the Google TV connects or goes away
std::vector<uint16_t> tvKeys();                            // what it received, without the releases
Stats stats(bool restart = false);
int count(const char* what);                               // log lines that start with this
std::string shown();                                       // the log as text, for a failing test
struct Picture { int w, h; std::vector<uint16_t> px; };    // 16 bits per pixel, red in the high bits
std::vector<uint16_t> glass();                             // what the display really shows, 135 x 240 with KEY1 below it, however StickDesk is held. Black while it sleeps
Picture held();                                            // the same, as you see it: with the side on top that the motion sensor says is up
Picture lookAt(int rot);                                   // the same, held in this position, 0 to 3 as cfg.rot
void shot(const char* file);                               // what the display shows, as PNG, turned the way StickDesk draws it
uint32_t picture();                                        // its checksum, so the same picture upside down counts as the same
uint8_t pm(uint8_t reg);                                   // a register of the power chip
std::string meteoJson(int64_t nowS, double temp = 4, int code = 3, int hours = 30);   // what Open-Meteo would send

// ---- Tests ------------------------------------------------------------------------------------------------------------------------
struct Test { const char *name, *file; int line; void (*fn)(); const char* known; }; std::vector<Test>& tests();
struct Add { Add(const char* n, const char* f, int l, void (*fn)(), const char* known = nullptr) { tests().push_back({n, f, l, fn, known}); } };
struct Stop {}; void failed(const char* file, int line, const std::string& what, bool stop);
template <class T> std::string str(const T& v) { if constexpr (std::is_same_v<T, bool>) return v ? "true" : "false"; else if constexpr (std::is_enum_v<T>) return std::to_string((long long)v); else if constexpr (std::is_arithmetic_v<T>) return std::to_string(v); else return std::string("\"") + std::string(v) + "\""; }
}
#define EMU_CAT2(a, b) a##b
#define EMU_CAT(a, b) EMU_CAT2(a, b)
// TEST("what should be true") { ... }        each test starts with a new device, in its own process
// KNOWN("issue or reason", "what should be true") { ... }   a test for a bug that isn't fixed yet: it has to fail, and the run tells you when it no longer does
#define TEST(name) static void EMU_CAT(t_, __LINE__)(); static emu::Add EMU_CAT(a_, __LINE__)(name, __FILE__, __LINE__, EMU_CAT(t_, __LINE__)); static void EMU_CAT(t_, __LINE__)()
#define KNOWN(why, name) static void EMU_CAT(t_, __LINE__)(); static emu::Add EMU_CAT(a_, __LINE__)(name, __FILE__, __LINE__, EMU_CAT(t_, __LINE__), why); static void EMU_CAT(t_, __LINE__)()
#define CHECK(x) do { if (!(x)) emu::failed(__FILE__, __LINE__, #x, false); } while (0)
#define REQUIRE(x) do { if (!(x)) emu::failed(__FILE__, __LINE__, #x, true); } while (0)
#define CHECK_EQ(a, b) do { auto a_ = (a); auto b_ = (b); if (!(a_ == b_)) emu::failed(__FILE__, __LINE__, #a " == " #b ", but it is " + emu::str(a_) + ", not " + emu::str(b_), false); } while (0)
#define CHECK_NEAR(a, b, d) do { double a_ = (a), b_ = (b); if (!(a_ >= b_ - (d) && a_ <= b_ + (d))) emu::failed(__FILE__, __LINE__, #a " is near " #b ", but it is " + std::to_string(a_) + ", not " + std::to_string(b_), false); } while (0)
