#pragma once

#include <Arduino.h>

// ES3C40P onboard display (ST7796S, SPI). Purely cosmetic/stealth feature:
// never touches HID, storage, WiFi, or scripting. Safe no-op if disabled.
namespace display {
  // Call once from setup(), after settings::load().
  void begin();

  // Call frequently from loop(); cheap when idle (throttles redraws itself).
  void update();

  // Re-reads settings::getStealthDisplay() and re-applies immediately
  // (used by the web UI settings endpoint so changes take effect without reboot).
  void refreshFromSettings();
}
