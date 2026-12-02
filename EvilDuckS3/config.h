#pragma once

#ifndef WIFI_SSID
#define WIFI_SSID "EvilDuck_S3"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "12345678"
#endif

#define SPIFFS_BASE_PATH "/"
#define DUCKSCRIPT_MAX_LINE_LEN 512
#define DEBUG_SERIAL_BAUD 115200

// ===== Status LED (WS2812 / NeoPixel) =====
// ES3C40P (ESP32-S3 N16R8): the onboard WS2812 data line is routed to GPIO42.
// GPIO1 on this board is the ES8311/FM8002E amplifier enable (LOW=on) and
// must stay free for the audio codec, not reused for the LED.
#define LED_ENABLED 1
#define LED_TYPE_NEOPIXEL 1
#define LED_PIN 42
#define LED_NUM_PIXELS 1
#define LED_BRIGHTNESS 40
// WS2812-2020 packages commonly use RGB order. If pure colors are swapped,
// test NEO_GRB, NEO_RGB, NEO_BRG, NEO_BGR, NEO_RBG, or NEO_GBR.
#define LED_NEOPIXEL_ORDER NEO_GRB
// Per-channel correction, 0-255.
#define LED_CORRECT_R 255
#define LED_CORRECT_G 255
#define LED_CORRECT_B 255
#define LED_USE_GAMMA 0
#define LED_PIN_R 25
#define LED_PIN_G 26
#define LED_PIN_B 27
#define LED_ANODE 0

// ===== microSD (SDIO / SD_MMC) =====
// ES3C40P wires the microSD over the SDIO bus (SD_MMC), not SPI: GPIO10-13
// are occupied by the ST7796S display's SPI bus (CS/MOSI/SCK/MISO) and must
// not be reused for the card. 1-bit mode only uses CLK/CMD/D0; D1-D3 are
// wired on the board for optional 4-bit mode.
#define SD_ENABLED 1
#define SD_MMC_CLK 38
#define SD_MMC_CMD 40
#define SD_MMC_D0  39
#define SD_MMC_D1  41
#define SD_MMC_D2  48
#define SD_MMC_D3  47
// Set to 1 to use 4-bit mode (uses D1-D3 too); 0 keeps 1-bit mode (CLK/CMD/D0 only).
#define SD_MMC_4BIT_MODE 0

// ===== Display (ST7796S, SPI) — stealth/clock screensaver =====
// Cosmetic only: shows a plain digital clock while an attack script is
// running (if enabled in Settings), and stays off otherwise. Does not
// touch HID, storage, WiFi, or the DuckScript engine in any way.
#define DISPLAY_ENABLED 1
#define DISPLAY_PIN_SCK  12
#define DISPLAY_PIN_MOSI 11
#define DISPLAY_PIN_MISO 13
#define DISPLAY_PIN_CS   10
#define DISPLAY_PIN_DC   46
#define DISPLAY_PIN_BL   45
// Reset shares the chip's EN line on this board; -1 tells the driver not
// to toggle a dedicated reset pin.
#define DISPLAY_PIN_RST  -1
#define DISPLAY_WIDTH    320
#define DISPLAY_HEIGHT   480
#define DISPLAY_ROTATION 0
#define DISPLAY_INVERT   false
