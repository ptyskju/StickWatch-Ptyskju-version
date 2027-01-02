// Everything StickDesk uses from Arduino, ESP-IDF, M5Unified and NimBLE, as far as it uses it. run.py makes a small header for each library name that points here; emu.cpp does the work.
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/time.h>
#include <time.h>
#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// ---- Arduino --------------------------------------------------------------------------------------------------------------------
using std::max; using std::min;
typedef uint8_t byte; typedef bool boolean;
#define PROGMEM
#define IRAM_ATTR
#define RTC_DATA_ATTR __attribute__((section("rtcmem")))
#define PI 3.1415926535897932384626433832795
#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.017453292519943295
#define RAD_TO_DEG 57.295779513082320876
#endif
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
#define SET_LOOP_TASK_STACK_SIZE(n)
enum { LOW, HIGH }; enum { INPUT = 1, OUTPUT = 3, INPUT_PULLUP = 5 }; enum { RISING = 1, FALLING, CHANGE };
uint32_t millis(); uint32_t micros(); int64_t esp_timer_get_time(); void delay(uint32_t ms); void delayMicroseconds(uint32_t us);
void pinMode(uint8_t p, uint8_t m); int digitalRead(uint8_t p); void digitalWrite(uint8_t p, uint8_t v); void attachInterrupt(uint8_t p, void (*f)(), int mode); void detachInterrupt(uint8_t p); inline void noInterrupts() {} inline void interrupts() {}
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
bool setCpuFrequencyMhz(uint32_t mhz); uint32_t getCpuFrequencyMhz();
inline void* ps_malloc(size_t n) { return malloc(n); }

class String { std::string s; public:
  String() {} String(const char* c): s(c ? c : "") {} String(const std::string& c): s(c) {} String(char c): s(1, c) {}
  template <class T, class = std::enable_if_t<std::is_integral_v<T> || std::is_enum_v<T>>> String(T v): s(std::to_string((long long)v)) {} String(float v, int n = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", n, v); s = b; } String(double v, int n = 2): String((float)v, n) {}
  const char* c_str() const { return s.c_str(); } size_t length() const { return s.size(); } bool reserve(size_t n) { s.reserve(n); return true; } bool isEmpty() const { return s.empty(); } const std::string& std() const { return s; }
  long toInt() const { return atol(s.c_str()); } float toFloat() const { return atof(s.c_str()); } String substring(size_t a, size_t b = std::string::npos) const { return a >= s.size() ? String() : String(s.substr(a, b == std::string::npos ? b : b - a)); }
  int indexOf(char c) const { auto p = s.find(c); return p == std::string::npos ? -1 : (int)p; } bool startsWith(const char* p) const { return !s.compare(0, strlen(p), p); }
  char operator[](size_t i) const { return i < s.size() ? s[i] : 0; } auto begin() const { return s.begin(); } auto end() const { return s.end(); }
  template <class T> String& operator+=(const T& v) { s += String(v).s; return *this; } String& operator+=(const String& v) { s += v.s; return *this; }
  bool operator==(const String& o) const { return s == o.s; } bool operator==(const char* o) const { return s == o; } bool operator!=(const String& o) const { return s != o.s; } };
inline String operator+(const String& a, const String& b) { String r = a; r += b; return r; } inline String operator+(const char* a, const String& b) { return String(a) + b; } inline String operator+(const String& a, const char* b) { return a + String(b); } inline String operator+(const String& a, char b) { return a + String(b); }

struct Print { virtual ~Print() {} virtual size_t write(const uint8_t* d, size_t n) = 0; size_t print(const char* s) { return write((const uint8_t*)s, strlen(s)); } size_t println(const char* s = "") { return print(s) + print("\r\n"); }
  size_t printf(const char* f, ...) __attribute__((format(printf, 2, 3))) { va_list a; va_start(a, f); char b[4096]; const int n = vsnprintf(b, sizeof b, f, a); va_end(a); return write((uint8_t*)b, n < (int)sizeof b ? n : sizeof b - 1); } };
struct HWCDC: Print { using Print::write; static bool isPlugged(); void begin(int) {} void setTxTimeoutMs(int) {} int available(); int read(); long parseInt(); void flush() {} size_t write(const uint8_t* d, size_t n) override; }; extern HWCDC Serial;
struct Esp { uint32_t getFreeHeap() { return 150000; } uint32_t getFreePsram() { return 7000000; } }; extern Esp ESP;
struct IPAddress { uint8_t b[4] = {0, 0, 0, 0}; IPAddress() {} IPAddress(uint8_t x, uint8_t y, uint8_t z, uint8_t w): b{x, y, z, w} {} IPAddress(const uint8_t* p) { memcpy(b, p, 4); } IPAddress(uint32_t v) { memcpy(b, &v, 4); } operator uint32_t() const { uint32_t v; memcpy(&v, b, 4); return v; } bool operator==(const IPAddress& o) const { return !memcmp(b, o.b, 4); } String toString() const { char t[16]; snprintf(t, 16, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]); return t; } };

// ---- FreeRTOS -------------------------------------------------------------------------------------------------------------------
typedef int BaseType_t; typedef void* TaskHandle_t; struct EmuLock; struct EmuQueue; typedef EmuLock* SemaphoreHandle_t; typedef EmuQueue* QueueHandle_t; enum { pdFALSE, pdTRUE, pdPASS = 1, pdFAIL = 0 };
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(ms) (ms)
BaseType_t xTaskCreatePinnedToCore(void (*f)(void*), const char* name, uint32_t stack, void* arg, int prio, TaskHandle_t* h, int core); void vTaskDelete(TaskHandle_t); inline void vTaskDelay(uint32_t t) { delay(t); } inline uint32_t uxTaskGetStackHighWaterMark(TaskHandle_t) { return 9999; }
SemaphoreHandle_t xSemaphoreCreateMutex(); BaseType_t xSemaphoreTake(SemaphoreHandle_t, uint32_t); BaseType_t xSemaphoreGive(SemaphoreHandle_t);
QueueHandle_t xQueueCreate(int n, int size); BaseType_t xQueueSend(QueueHandle_t, const void*, uint32_t); BaseType_t xQueueReceive(QueueHandle_t, void*, uint32_t); BaseType_t xQueueReset(QueueHandle_t);

// ---- ESP-IDF --------------------------------------------------------------------------------------------------------------------
typedef int esp_err_t; enum { ESP_OK = 0, ESP_FAIL = -1 }; typedef int gpio_num_t;
enum esp_sleep_wakeup_cause_t { ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_ALL, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1, ESP_SLEEP_WAKEUP_TIMER }; enum { ESP_EXT1_WAKEUP_ANY_LOW };
esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause(); uint64_t esp_sleep_get_ext1_wakeup_status(); void esp_sleep_enable_timer_wakeup(uint64_t us); void esp_sleep_enable_ext1_wakeup(uint64_t mask, int mode); [[noreturn]] void esp_deep_sleep_start(); int esp_reset_reason();
uint32_t esp_random(); uint32_t esp_cpu_get_cycle_count(); enum { ESP_MAC_WIFI_STA }; void esp_read_mac(uint8_t* m, int);
enum { MALLOC_CAP_INTERNAL = 1, MALLOC_CAP_8BIT = 2, MALLOC_CAP_DMA = 4 }; inline void* heap_caps_malloc(size_t n, int) { return malloc(n); }
inline int rtc_gpio_deinit(gpio_num_t) { return 0; } struct GpioDev {}; extern GpioDev GPIO; int gpio_ll_get_level(GpioDev*, gpio_num_t p); inline void gpio_ll_input_enable(GpioDev*, gpio_num_t) {}
enum { GPIO_DRIVE_CAP_3 = 3, GPIO_INTR_POSEDGE = 1 }; inline int gpio_set_drive_capability(gpio_num_t, int) { return 0; } inline int gpio_install_isr_service(int) { return 0; } inline int gpio_set_intr_type(gpio_num_t, int) { return 0; } inline int gpio_isr_handler_add(gpio_num_t, void (*)(void*), void*) { return 0; } inline int gpio_isr_handler_remove(gpio_num_t) { return 0; } inline int gpio_intr_enable(gpio_num_t) { return 0; } inline int gpio_intr_disable(gpio_num_t) { return 0; }
struct rmt_data_t { uint32_t duration0 : 15, level0 : 1, duration1 : 15, level1 : 1; }; enum { RMT_TX_MODE = 1, RMT_MEM_NUM_BLOCKS_2 = 2 }; bool rmtInit(int pin, int dir, int mem, uint32_t hz); bool rmtSetCarrier(int pin, bool on, bool low, uint32_t hz, float duty); bool rmtWrite(int pin, rmt_data_t* d, size_t n, uint32_t ms); inline bool rmtDeinit(int) { return true; }
// the unpacker in the chip's ROM
typedef struct { int x; } tinfl_decompressor; enum { TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF = 4 }; enum { TINFL_STATUS_FAILED = -1, TINFL_STATUS_DONE = 0 }; inline void tinfl_init(tinfl_decompressor*) {} int tinfl_decompress(tinfl_decompressor*, const uint8_t* in, size_t* inN, uint8_t* out, uint8_t* at, size_t* outN, int flags);
enum { MBEDTLS_MD_SHA1 = 4 }; int mbedtls_pkcs5_pbkdf2_hmac_ext(int, const uint8_t* p, size_t pn, const uint8_t* s, size_t sn, unsigned it, uint32_t n, uint8_t* out);
// time over the network
enum sntp_sync_status_t { SNTP_SYNC_STATUS_RESET, SNTP_SYNC_STATUS_COMPLETED, SNTP_SYNC_STATUS_IN_PROGRESS }; bool esp_sntp_enabled(); void esp_sntp_stop(); void sntp_set_sync_status(sntp_sync_status_t); sntp_sync_status_t sntp_get_sync_status(); void configTzTime(const char* tz, const char* a, const char* b = nullptr);
// Wi-Fi, the lower layer
enum wifi_auth_mode_t { WIFI_AUTH_OPEN, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK, WIFI_AUTH_WPA2_ENTERPRISE, WIFI_AUTH_WPA3_PSK, WIFI_AUTH_WPA2_WPA3_PSK };
enum wifi_promiscuous_pkt_type_t { WIFI_PKT_MGMT, WIFI_PKT_CTRL, WIFI_PKT_DATA, WIFI_PKT_MISC }; enum { WIFI_PROMIS_FILTER_MASK_MGMT = 1, WIFI_PROMIS_FILTER_MASK_CTRL = 2, WIFI_PROMIS_FILTER_MASK_DATA = 4 }; enum { WIFI_PS_NONE, WIFI_PS_MIN_MODEM }; enum { WIFI_SECOND_CHAN_NONE };
struct wifi_pkt_rx_ctrl_t { int rssi; unsigned rate, sig_mode, mcs, cwb, channel, sig_len; }; struct wifi_promiscuous_pkt_t { wifi_pkt_rx_ctrl_t rx_ctrl; uint8_t payload[2400]; }; struct wifi_promiscuous_filter_t { uint32_t filter_mask; }; typedef void (*wifi_promiscuous_cb_t)(void*, wifi_promiscuous_pkt_type_t);
struct wifi_ap_record_t { uint8_t bssid[6]; int rssi; uint8_t primary; wifi_auth_mode_t authmode; };
int esp_wifi_set_country_code(const char*, bool); int esp_wifi_set_promiscuous(bool); int esp_wifi_set_promiscuous_filter(const wifi_promiscuous_filter_t*); int esp_wifi_set_promiscuous_rx_cb(wifi_promiscuous_cb_t); int esp_wifi_set_channel(uint8_t, int); int esp_wifi_set_ps(int); int esp_wifi_disconnect(); int esp_wifi_scan_stop(); int esp_wifi_sta_get_ap_info(wifi_ap_record_t*);
enum { WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT = 15, WIFI_REASON_NO_AP_FOUND = 201, WIFI_REASON_AUTH_FAIL = 202, WIFI_REASON_HANDSHAKE_TIMEOUT = 204 };
// mDNS
enum { ESP_IPADDR_TYPE_V4 = 0, MDNS_TYPE_PTR = 12 }; struct mdns_txt_item_t { const char *key, *value; }; struct mdns_ip_addr_t { struct { int type; union { struct { uint32_t addr; } ip4; } u_addr; } addr; mdns_ip_addr_t* next; };
struct mdns_result_t { mdns_result_t* next; char* instance_name; uint16_t port; mdns_txt_item_t* txt; size_t txt_count; mdns_ip_addr_t* addr; }; struct mdns_search_once_t;
int mdns_init(); void mdns_free(); int mdns_query_ptr(const char*, const char*, uint32_t ms, size_t max, mdns_result_t**); void mdns_query_results_free(mdns_result_t*); mdns_search_once_t* mdns_query_async_new(const char*, const char*, const char*, int, uint32_t ms, size_t max, void*); bool mdns_query_async_get_results(mdns_search_once_t*, uint32_t ms, mdns_result_t**, uint8_t* n); int mdns_query_async_delete(mdns_search_once_t*);

// ---- Arduino libraries ----------------------------------------------------------------------------------------------------------
class Preferences { std::string ns; bool ro = true, ok = false; public: bool begin(const char* n, bool readOnly = false); void end() { ok = false; } bool isKey(const char* k); bool remove(const char* k); size_t getBytesLength(const char* k); size_t getBytes(const char* k, void* b, size_t n); size_t putBytes(const char* k, const void* b, size_t n);
  uint8_t getUChar(const char* k, uint8_t d = 0); size_t putUChar(const char* k, uint8_t v); int16_t getShort(const char* k, int16_t d = 0); size_t putShort(const char* k, int16_t v); uint16_t getUShort(const char* k, uint16_t d = 0); size_t putUShort(const char* k, uint16_t v); uint32_t getUInt(const char* k, uint32_t d = 0); size_t putUInt(const char* k, uint32_t v); String getString(const char* k, const String& d = String()); size_t putString(const char* k, const String& v); };
class File { struct In; std::shared_ptr<In> p; friend struct EmuFs; public: explicit operator bool() const { return !!p; } size_t size(); int read(uint8_t* b, size_t n); size_t write(const uint8_t* b, size_t n); void close(); }; struct EmuFs { bool begin(bool format = false); bool exists(const char* f); bool remove(const char* f); File open(const char* f, const char* mode); }; extern EmuFs LittleFS;

enum wl_status_t { WL_IDLE_STATUS, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED, WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_DISCONNECTED }; enum wifi_mode_t { WIFI_OFF, WIFI_STA, WIFI_AP, WIFI_AP_STA }; enum { WIFI_SCAN_RUNNING = -1, WIFI_SCAN_FAILED = -2 };
enum arduino_event_id_t { ARDUINO_EVENT_WIFI_STA_DISCONNECTED = 5 }; struct arduino_event_info_t { struct { uint8_t reason; } wifi_sta_disconnected; };
struct EmuWiFi { bool mode(wifi_mode_t); wifi_mode_t getMode(); void persistent(bool) {} bool disconnect(bool off = false, bool erase = false); void setAutoReconnect(bool); void setSleep(bool); int begin(const char* ssid, const char* pass = nullptr, int ch = 0, const uint8_t* bssid = nullptr); wl_status_t status();
  int scanNetworks(bool async = false, bool hidden = false, bool passive = false, uint32_t ms = 300); int scanComplete(); void scanDelete(); String SSID(); String SSID(int i); int RSSI(int i); int channel(int i); uint8_t* BSSID(int i); wifi_auth_mode_t encryptionType(int i); IPAddress localIP(); void onEvent(std::function<void(arduino_event_id_t, arduino_event_info_t)>, arduino_event_id_t);
  bool softAP(const char* ssid, const char* pass, int ch = 1, int hidden = 0, int max = 4); bool softAPConfig(IPAddress, IPAddress, IPAddress, IPAddress = IPAddress(), IPAddress = IPAddress()); bool softAPdisconnect(bool off = false); uint8_t softAPgetStationNum(); }; extern EmuWiFi WiFi;
class NetworkClientSecure: public Print { struct In; std::shared_ptr<In> p; uint32_t hs = 120; int open(const std::string& at, int ms); public: NetworkClientSecure(); ~NetworkClientSecure(); void setInsecure() {} void setHandshakeTimeout(uint32_t s) { hs = s; } int connect(const char* host, uint16_t port, int ms = 3000); int connect(IPAddress ip, uint16_t port, int ms = 3000); int read(uint8_t* b, size_t n); using Print::write; size_t write(const uint8_t* b, size_t n) override; int available(); bool connected(); void stop(); };
struct AsyncUDPPacket { const uint8_t* d; size_t n; std::vector<uint8_t>* out; uint8_t* data() { return (uint8_t*)d; } size_t length() { return n; } size_t write(const uint8_t* b, size_t k) { out->assign(b, b + k); return k; } }; struct AsyncUDP { std::function<void(AsyncUDPPacket&)> f; void onPacket(std::function<void(AsyncUDPPacket&)> g) { f = g; } bool listen(uint16_t port); void close(); };
enum HTTPMethod { HTTP_GET, HTTP_POST }; enum HTTPClientStatus { HC_NONE, HC_WAIT_READ, HC_WAIT_CLOSE }; enum { HTTP_MAX_DATA_WAIT = 5000 };
class WebServer { protected: struct Cl { int available() { return 0; } } _currentClient; struct Sv { bool hasClient() { return false; } } _server; HTTPClientStatus _currentStatus = HC_NONE; unsigned long _statusChange = 0; public: struct In; In* p; WebServer(int port); virtual ~WebServer(); void on(const char* path, HTTPMethod m, std::function<void()> f); void onNotFound(std::function<void()> f); void begin(); void stop(); virtual void handleClient();
  void collectHeaders(const char** h, size_t n); bool hasHeader(const char* h); String header(const char* h); String hostHeader(); String uri(); bool hasArg(const char* k); String arg(const char* k); void sendHeader(const char* k, const String& v); void send(int code, const char* type, const String& body); void send_P(int code, const char* type, const char* b, size_t n); };

// ---- NimBLE ---------------------------------------------------------------------------------------------------------------------
struct NimBLEUUID { uint16_t v; NimBLEUUID(uint16_t x = 0): v(x) {} bool operator==(const NimBLEUUID& o) const { return v == o.v; } }; struct NimBLEAddress { uint8_t a[6]; uint8_t t; const uint8_t* getVal() const { return a; } uint8_t getType() const { return t; } };
struct NimBLEAdvertisedDevice { NimBLEAddress a; int rssi; std::string name, maker; std::vector<uint16_t> services; std::vector<std::pair<uint16_t, std::string>> sd; bool haveManufacturerData() const { return !maker.empty(); } std::string getManufacturerData() const { return maker; } bool isAdvertisingService(const NimBLEUUID& u) const { for (auto s : services) if (s == u.v) return true; return false; } int getServiceDataCount() const { return sd.size(); } NimBLEUUID getServiceDataUUID(int i) const { return sd[i].first; } std::string getServiceData(const NimBLEUUID& u) const { for (auto& s : sd) if (s.first == u.v) return s.second; return ""; } const NimBLEAddress& getAddress() const { return a; } int getRSSI() const { return rssi; } bool haveName() const { return !name.empty(); } std::string getName() const { return name; } };
struct NimBLEScanCallbacks { virtual ~NimBLEScanCallbacks() {} virtual void onResult(const NimBLEAdvertisedDevice*) {} };
struct NimBLEScan { NimBLEScanCallbacks* cb = nullptr; bool on = false, active = false; uint32_t n = 0; bool isScanning() { return on; } bool stop(); void setScanCallbacks(NimBLEScanCallbacks* c, bool) { cb = c; } void setDuplicateFilter(int) {} void setMaxResults(int) {} void setActiveScan(bool a) { active = a; } void setInterval(int) {} void setWindow(int) {} bool start(uint32_t ms, bool, bool); };
struct NimBLEConnInfo { uint16_t getConnHandle() const { return 1; } NimBLEAddress getIdAddress() const { return {}; } bool isEncrypted() const { return true; } }; class NimBLEServer; struct NimBLEServerCallbacks { virtual ~NimBLEServerCallbacks() {} virtual void onConnect(NimBLEServer*, NimBLEConnInfo&) {} virtual void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) {} virtual void onAuthenticationComplete(NimBLEConnInfo&) {} };
class NimBLEServer { public: NimBLEServerCallbacks* cb = nullptr; int n = 0; void setCallbacks(NimBLEServerCallbacks* c, bool) { cb = c; } void advertiseOnDisconnect(bool) {} void start() {} int getConnectedCount() { return n; } bool disconnect(uint16_t); }; struct NimBLEService { NimBLEUUID getUUID() { return 0x1812; } };
struct NimBLEAdvertising { bool on = false; void setAppearance(uint16_t) {} void addServiceUUID(const NimBLEUUID&) {} void enableScanResponse(bool) {} void setName(const char*) {} bool start() { return on = true; } bool stop() { on = false; return true; } };
struct NimBLECharacteristic { bool notify(const uint8_t* d, size_t n); }; struct NimBLEHIDDevice { NimBLECharacteristic c; NimBLEService s; NimBLEHIDDevice(NimBLEServer*) {} void setManufacturer(const char*) {} void setPnp(uint8_t, uint16_t, uint16_t, uint16_t) {} void setHidInfo(uint8_t, uint8_t) {} void setReportMap(const uint8_t*, size_t) {} NimBLECharacteristic* getInputReport(int) { return &c; } void setBatteryLevel(uint8_t) {} NimBLEService* getHidService() { return &s; } };
enum { BLE_HS_IO_NO_INPUT_OUTPUT = 3 }; struct NimBLEDevice { static bool init(const char*); static bool deinit(bool); static void setPower(int) {} static void setSecurityAuth(bool, bool, bool) {} static void setSecurityIOCap(int) {} static int getNumBonds(); static bool isBonded(const NimBLEAddress&); static bool deleteAllBonds(); static bool startSecurity(uint16_t); static NimBLEServer* createServer(); static NimBLEServer* getServer(); static NimBLEAdvertising* getAdvertising(); static NimBLEScan* getScan(); };
