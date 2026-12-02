#include "display.h"
#include "config.h"
#include "settings.h"
#include "duckscript.h"
#include "attackmode.h"
#include "debug.h"

#if DISPLAY_ENABLED

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <WiFi.h>

namespace {

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel_instance;
  lgfx::Bus_SPI _bus_instance;
  lgfx::Light_PWM _light_instance;

public:
  LGFX() {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = DISPLAY_PIN_SCK;
      cfg.pin_mosi = DISPLAY_PIN_MOSI;
      cfg.pin_miso = DISPLAY_PIN_MISO;
      cfg.pin_dc = DISPLAY_PIN_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = DISPLAY_PIN_CS;
      cfg.pin_rst = DISPLAY_PIN_RST;
      cfg.pin_busy = -1;
      cfg.panel_width = DISPLAY_WIDTH;
      cfg.panel_height = DISPLAY_HEIGHT;
      cfg.invert = DISPLAY_INVERT;
      cfg.rgb_order = false;
      cfg.readable = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl = DISPLAY_PIN_BL;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX gfx;

enum class Mode { OFF, IDLE_INFO, CLOCK };
Mode currentMode = Mode::OFF;
bool initialized = false;
uint32_t lastDrawSecond = 0xFFFFFFFF;
uint32_t bootMillisAtStart = 0;
uint32_t lastIdleRefreshMs = 0;

// ---- Clock (stealth) screen ----

void drawClockFace() {
  gfx.fillScreen(TFT_BLACK);
  gfx.setTextColor(TFT_WHITE, TFT_BLACK);
  gfx.setTextDatum(lgfx::middle_center);
}

void drawClockTime(uint32_t totalSeconds) {
  uint32_t h = (totalSeconds / 3600) % 24;
  uint32_t m = (totalSeconds / 60) % 60;
  uint32_t s = totalSeconds % 60;
  char buf[16];
  snprintf(buf, sizeof(buf), "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);

  gfx.setFont(&fonts::Font7);
  gfx.setTextSize(1);
  gfx.fillRect(0, (gfx.height() / 2) - 30, gfx.width(), 60, TFT_BLACK);
  gfx.drawString(buf, gfx.width() / 2, gfx.height() / 2);
}

// ---- Idle info screen (SSID / IP / status, shown only when the panel
//      is not actively running a script and stealth mode is disabled) ----

void drawIdleInfo() {
  gfx.fillScreen(TFT_BLACK);
  gfx.setTextDatum(lgfx::top_left);
  gfx.setFont(&fonts::Font0);
  gfx.setTextSize(2);

  int16_t x = 16;
  int16_t y = 20;
  const int16_t lineH = 26;

  gfx.setTextColor(TFT_CYAN, TFT_BLACK);
  gfx.drawString("EvilDuck S3", x, y);
  y += lineH + 8;

  gfx.setTextColor(TFT_WHITE, TFT_BLACK);
  gfx.drawString("SSID: " + settings::getSSID(), x, y);
  y += lineH;
  gfx.drawString("IP:   " + WiFi.softAPIP().toString(), x, y);
  y += lineH;

  gfx.setTextColor(attackmode::hidEnabled() ? TFT_GREEN : TFT_RED, TFT_BLACK);
  gfx.drawString(String("HID: ") + (attackmode::hidEnabled() ? "on" : "off"), x, y);
  y += lineH;

  gfx.setTextColor(TFT_WHITE, TFT_BLACK);
  gfx.drawString("Status: idle", x, y);
}

void drawIdleInfoStatusLine(const String &status, uint16_t color) {
  // Redraws only the last line (status) to avoid a full repaint every tick.
  int16_t y = 20 + (26 + 8) + 26 * 3;
  gfx.setTextDatum(lgfx::top_left);
  gfx.setFont(&fonts::Font0);
  gfx.setTextSize(2);
  gfx.fillRect(0, y, gfx.width(), 26, TFT_BLACK);
  gfx.setTextColor(color, TFT_BLACK);
  gfx.drawString(status, 16, y);
}

// ---- Mode transitions ----

void enterOff() {
  if (currentMode == Mode::OFF && initialized) return;
  currentMode = Mode::OFF;
  gfx.fillScreen(TFT_BLACK);
  gfx.setBrightness(0);
  initialized = true;
}

void enterClock() {
  bool wasClock = (currentMode == Mode::CLOCK);
  currentMode = Mode::CLOCK;
  gfx.setBrightness(180);
  if (!wasClock) {
    bootMillisAtStart = millis();
    lastDrawSecond = 0xFFFFFFFF;
    drawClockFace();
  }
  initialized = true;
}

void enterIdleInfo() {
  bool wasIdle = (currentMode == Mode::IDLE_INFO);
  currentMode = Mode::IDLE_INFO;
  gfx.setBrightness(160);
  if (!wasIdle) {
    drawIdleInfo();
    lastIdleRefreshMs = millis();
  }
  initialized = true;
}

} // namespace

namespace display {

void begin() {
  if (!gfx.init()) {
    debug::error("Display init failed");
    return;
  }
  gfx.setRotation(DISPLAY_ROTATION);
  gfx.fillScreen(TFT_BLACK);
  gfx.setBrightness(0);
  bootMillisAtStart = millis();
  currentMode = Mode::OFF;
  initialized = true;
  debug::info("Display initialized");
}

void refreshFromSettings() {
  // Force the next update() call to redraw from scratch, e.g. right after
  // the web settings handler toggles stealth mode on/off.
  currentMode = Mode::OFF;
}

void update() {
  if (!initialized) return;

  bool attacking = duckscript::running();
  bool stealthOn = settings::getStealthDisplay();

  if (stealthOn && attacking) {
    // Hide any trace of the panel: show a plain clock while a script runs.
    if (currentMode != Mode::CLOCK) enterClock();
    uint32_t elapsedSec = (millis() - bootMillisAtStart) / 1000;
    if (elapsedSec != lastDrawSecond) {
      lastDrawSecond = elapsedSec;
      drawClockTime(elapsedSec);
    }
    return;
  }

  if (stealthOn && !attacking) {
    // Stealth armed but idle: keep the screen off so nothing is visible
    // until an attack actually starts.
    if (currentMode != Mode::OFF) enterOff();
    return;
  }

  // Stealth disabled: show the informational idle screen, refreshed
  // roughly once a second (status line only, to limit SPI traffic).
  if (currentMode != Mode::IDLE_INFO) enterIdleInfo();
  uint32_t now = millis();
  if (now - lastIdleRefreshMs >= 1000) {
    lastIdleRefreshMs = now;
    if (attacking) {
      drawIdleInfoStatusLine("Status: running " + duckscript::runningScript(), TFT_YELLOW);
    } else {
      drawIdleInfoStatusLine("Status: idle", TFT_WHITE);
    }
  }
}

} // namespace display

#else

namespace display {
void begin() {}
void update() {}
void refreshFromSettings() {}
}

#endif
