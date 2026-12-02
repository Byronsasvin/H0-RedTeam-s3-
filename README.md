# H0-RedTeam-s3-

Puerto de [EvilDuck S3](https://github.com/cifertech/EvilDuck) (USB rubber ducky sobre ESP32-S3) adaptado para correr en la placa **ES3C40P** (ESP32-S3 N16R8).

## Cambios respecto al proyecto original

El firmware original asumía una microSD por SPI en GPIO 10-13 y un LED WS2812 en GPIO 1, pines que en la ES3C40P están ocupados por la pantalla ST7796S y por el enable del amplificador de audio FM8002E respectivamente. Se adaptó para que use el hardware real de la placa:

- **microSD**: migrada de SPI (`SD.h`) a SDIO (`SD_MMC.h`), usando los pines reales del bus SD_MMC de la placa (CLK 38, CMD 40, D0 39, D1 41, D2 48, D3 47). Por defecto en modo 1-bit (CLK/CMD/D0); hay un flag en `config.h` para pasar a 4-bit.
- **LED de estado (WS2812)**: movido de GPIO 1 a GPIO 42, que es donde está cableado el LED en esta placa. GPIO 1 queda libre para el enable del amplificador de audio.
- Pantalla (ST7796S), touch (FT6336U) y audio (ES8311 + FM8002E) no son usados por este firmware; sus pines quedan reservados y sin conflicto con el ducky.

## Estructura

- `EvilDuckS3/` — sketch de Arduino IDE (ESP32-S3), HID USB + WiFi AP + control web + scripts DuckScript + almacenamiento SPIFFS/SD.

## Créditos

Basado en el proyecto original de [cifertech/EvilDuck](https://github.com/cifertech/EvilDuck), licencia MIT (ver `LICENSE`).
