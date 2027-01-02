// Stands in for M5Unified. The drawing library, the display driver and the button logic are the real ones.
#pragma once
#include "fake.h"
#include <M5GFX.h>
#include "utility/Button_Class.hpp"
enum i2c_port_t { I2C_NUM_0, I2C_NUM_1 };
#include <lgfx/v1/Bus.hpp>
namespace lgfx { struct Bus_SPI: IBus { struct config_t { uint32_t freq_read = 16000000; } cfg; const config_t& config() const { return cfg; } void config(const config_t& c) { cfg = c; } }; }   // only what hw.cpp uses
namespace m5 {
enum class board_t { board_unknown, board_M5StickS3 = 153 };
struct Bus { bool begin(i2c_port_t, int, int); void release(); uint8_t readRegister8(uint8_t dev, uint8_t r, uint32_t hz); bool writeRegister8(uint8_t dev, uint8_t r, uint8_t v, uint32_t hz); bool readRegister(uint8_t dev, uint8_t r, uint8_t* b, size_t n, uint32_t hz); bool writeRegister(uint8_t dev, uint8_t r, const uint8_t* b, size_t n, uint32_t hz); };
struct speaker_config_t { size_t dma_buf_len = 256, dma_buf_count = 8; uint32_t sample_rate = 48000; };
struct Speaker_Class { speaker_config_t c; speaker_config_t config() const { return c; } void config(const speaker_config_t& k) { c = k; } bool begin(); void end(); bool isRunning(); size_t isPlaying(uint8_t ch); void setVolume(uint8_t v); bool tone(float hz, uint32_t ms, int ch = -1); void stop(); bool playRaw(const int16_t* s, size_t n, uint32_t hz = 44100, bool stereo = false, uint32_t times = 1, int ch = -1, bool stopNow = false); };
struct Mic_Class { bool begin(); void end(); bool isRunning(); size_t isRecording(); bool record(int16_t* b, size_t n, uint32_t hz); };
struct Panel: lgfx::LGFX_Device { int bright = 0; void setBrightness(uint8_t b); uint8_t getBrightness() const { return bright; } void sleep(); void waitDisplay() {} };   // drawing goes through M5GFX's own display driver, see the display in emu.cpp
struct config_t { bool internal_imu = true, pmic_button = true, output_power = true, clear_display = true; uint8_t led_brightness = 0; board_t fallback_board = board_t::board_unknown; };
struct Power_Class { void setExtOutput(bool on); }; struct Rtc_Class { bool isEnabled() { return false; } };
struct M5Unified { Bus In_I2C; Speaker_Class Speaker; Mic_Class Mic; Panel Display; Button_Class BtnA, BtnB; Power_Class Power; Rtc_Class Rtc; config_t config() { return {}; } void begin(const config_t&); void update(); board_t getBoard() { return board_t::board_M5StickS3; } };
}
extern m5::M5Unified M5;
// A picture that goes to the display takes time. ui.h names this class, so it gets ours.
void emuFrame();
namespace lgfx { struct EmuSprite: LGFX_Sprite { using LGFX_Sprite::LGFX_Sprite; void pushSprite(int x, int y) { LGFX_Sprite::pushSprite(x, y); emuFrame(); } }; }
#define LGFX_Sprite EmuSprite
