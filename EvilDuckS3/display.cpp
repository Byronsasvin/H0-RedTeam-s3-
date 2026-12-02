#include "display.h"
#include "config.h"
#include "settings.h"
#include "duckscript.h"
#include "debug.h"

#if DISPLAY_ENABLED

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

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

enum class Mode { OFF, CLOCK };
Mode currentMode = Mode::OFF;
bool initialized = false;
uint32_t lastDrawSecond = 0xFFFFFFFF;
uint32_t bootMillisAtStart = 0;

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
  debug::info("Display initialized (stealth clock ready)");
}

void refreshFromSettings() {
  // Re-evaluated every update() call anyway; kept as a named hook so the
  // web settings handler has an explicit, self-documenting call site.
}

void update() {
  if (!initialized) return;

  bool wantClock = settings::getStealthDisplay() && duckscript::running();

  if (wantClock) {
    if (currentMode != Mode::CLOCK) enterClock();
    uint32_t elapsedSec = (millis() - bootMillisAtStart) / 1000;
    if (elapsedSec != lastDrawSecond) {
      lastDrawSecond = elapsedSec;
      drawClockTime(elapsedSec);
    }
  } else {
    if (currentMode != Mode::OFF) enterOff();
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
