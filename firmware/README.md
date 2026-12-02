# Firmware compilado — EvilDuck S3 para ES3C40P

Binarios listos para flashear, compilados desde el código en `../EvilDuckS3/` (puerto a ES3C40P: SD por SD_MMC, LED en GPIO42).

## Opción recomendada: imagen única fusionada

`EvilDuckS3_ES3C40P_merged.bin` contiene el bootloader, la tabla de particiones, `boot_app0` y la app ya combinados en una sola imagen de flash completa. Se flashea con un solo comando a offset `0x0`:

```bash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  write_flash -z 0x0 EvilDuckS3_ES3C40P_merged.bin
```

Esta es la forma más simple: un archivo, un offset.

## Opción alternativa: binarios separados

Si prefieres flashear solo la app en actualizaciones posteriores (sin re-escribir bootloader/particiones), usa los archivos individuales:

| Archivo | Offset de flasheo | Descripción |
|---|---|---|
| `EvilDuckS3_ES3C40P.bootloader.bin` | `0x0` | Bootloader de segunda etapa |
| `EvilDuckS3_ES3C40P.partitions.bin` | `0x8000` | Tabla de particiones |
| `EvilDuckS3_ES3C40P.bin` | `0x10000` | Aplicación (el firmware en sí) |

El archivo `boot_app0.bin` (offset `0xe000`, selector de partición de arranque) no se incluye por separado porque ya está integrado en la imagen fusionada; si necesitas flashear solo bootloader+particiones sin la app, tómalo de `hardware/esp32/2.0.14/tools/partitions/boot_app0.bin` del core instalado.

## Configuración de compilación

- Core: **Arduino-ESP32 2.0.14** (una de las dos versiones que la ficha técnica de la placa declara soportadas).
- FQBN: `esp32:esp32:esp32s3`
- Opciones:
  - USB Mode: USB-OTG (TinyUSB) — requerido por `USBHIDKeyboard`/`USBMSC`
  - USB CDC On Boot: Enabled
  - Flash Size: 16MB
  - Partition Scheme: `16M Flash (3MB APP/9.9MB FATFS)` — 3MB para la app, resto para SPIFFS/scripts
  - PSRAM: OPI PSRAM
- Librerías: Adafruit NeoPixel 1.15.6, ESPAsyncWebServer 3.1.0 (lacamera), AsyncTCP 1.1.4

Tamaño de la app: ~1.07 MB (33% de 3 MB disponibles). RAM: ~58 KB globales (18% de 320 KB).

Incluye el módulo `display.cpp` (pantalla ST7796S vía LovyanGFX 1.1.12) con tres estados controlados desde "Stealth display" en Configuración:
- Stealth off: pantalla informativa (SSID, IP, estado HID, idle/running).
- Stealth on + idle: pantalla apagada.
- Stealth on + script corriendo: reloj digital simple, disimulando el dispositivo.

No interfiere con HID, SD, WiFi ni el motor de scripts.

## Cómo flashear

Con el dispositivo en modo bootloader (mantener botón BOOT/IO0 al conectar USB si no entra solo) y con [esptool](https://github.com/espressif/esptool) instalado, usa el comando de la imagen fusionada (arriba) o, si prefieres los binarios separados:

```bash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  write_flash -z \
  0x0     EvilDuckS3_ES3C40P.bootloader.bin \
  0x8000  EvilDuckS3_ES3C40P.partitions.bin \
  0x10000 EvilDuckS3_ES3C40P.bin
```

Ajusta `/dev/ttyACM0` al puerto serie real de la placa (en Windows será algo como `COM5`).

Alternativa gráfica: [ESP Web Tools](https://esp.github.io/esp-web-tools/) o la herramienta de flasheo de Espressif, cargando los tres archivos en los mismos offsets.

## Recompilar desde el código fuente

Si cambias algo en `../EvilDuckS3/`, puedes recompilar con Arduino IDE (instala el core `esp32` 2.0.14 vía Boards Manager, selecciona la placa "ESP32S3 Dev Module" y aplica las opciones de arriba) o con `arduino-cli`:

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=cdc,MSCOnBoot=default,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi" \
  --output-dir ./build \
  ../EvilDuckS3
```
