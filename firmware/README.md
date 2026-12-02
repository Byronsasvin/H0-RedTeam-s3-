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
  - Partition Scheme: **tabla personalizada** `partitions_16mb_spiffs.csv` (ver abajo), NO la opción estándar "16M Flash (3MB APP/9.9MB FATFS)"
  - PSRAM: OPI PSRAM
- Librerías: Adafruit NeoPixel 1.15.6, ESPAsyncWebServer 3.1.0 (lacamera), AsyncTCP 1.1.4, LovyanGFX 1.1.12

### ⚠️ Por qué la tabla de particiones es personalizada

El firmware (`storage.cpp`, `spiffs.cpp`, `script_library.cpp`) usa la librería **SPIFFS** de Arduino para guardar y "instalar" los scripts de ejemplo la primera vez que se ejecutan. Esa librería requiere una partición de tipo `spiffs` en la tabla de particiones.

El esquema estándar del menú de Arduino para 16MB, **`app3M_fat9M_16MB`**, reserva esa partición grande como tipo **`fat`** (FATFS), no `spiffs`. Con ese esquema, cualquier intento de escribir en SPIFFS falla, y al presionar "Run" sobre un script de ejemplo desde el panel web se obtiene:

```
run failed 500 failed to install library script
```

`partitions_16mb_spiffs.csv` (en `../EvilDuckS3/`) corrige esto manteniendo el mismo diseño (3MB+3MB para OTA app0/app1) pero con una partición `spiffs` real de ~10MB en vez de `fat`:

```
nvs,      data, nvs,     0x9000,  0x5000,
otadata,  data, ota,     0xe000,  0x2000,
app0,     app,  ota_0,   0x10000, 0x300000,
app1,     app,  ota_1,   0x310000,0x300000,
spiffs,   data, spiffs,  0x610000,0x9D0000,
coredump, data, coredump,0xFE0000,0x20000,
```

Si compilas con Arduino IDE, el selector de menú "Partition Scheme" no ofrece este esquema por defecto. Copia `partitions_16mb_spiffs.csv` a la carpeta de particiones del core (`<arduino-data>/packages/esp32/hardware/esp32/2.0.14/tools/partitions/`) y compila pasando `--build-property "build.partitions=<nombre-sin-.csv>"` con arduino-cli, o usa el truco de "Partition Scheme: Custom" si tu versión del IDE lo soporta; en caso contrario, compílalo con arduino-cli como se muestra más abajo.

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
# 1. Copia la tabla de particiones personalizada a tu instalación del core
cp ../EvilDuckS3/partitions_16mb_spiffs.csv \
  ~/.arduino15/packages/esp32/hardware/esp32/2.0.14/tools/partitions/es3c40p_16mb_spiffs.csv

# 2. Compila usando esa tabla (NOTA: FlashSize/PartitionScheme del FQBN solo
#    fijan el tamaño total de flash reportado; build.partitions fuerza la
#    tabla real que se usa)
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=cdc,MSCOnBoot=default,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi" \
  --build-property "build.partitions=es3c40p_16mb_spiffs" \
  --build-property "upload.maximum_size=3145728" \
  --output-dir ./build \
  ../EvilDuckS3
```
