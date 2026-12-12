# Guition JC3248W535 (ESP32-S3, 3.5" 320x480, AXS15231B)

Environment: `guition-jc3248w535_16MB` in `guition-jc3248w535.ini`.
Based on openHASP 0.7.2 (upstream commit `c4fb5a7`).

## Hardware

| Item | Value |
| --- | --- |
| MCU | ESP32-S3, 16 MB flash, 8 MB OPI PSRAM |
| Display | AXS15231B, 320x480, QSPI (CS 45, SCK 47, D0-D3 21/48/40/39), backlight GPIO 1 (PWM) |
| Touch | AXS15231B built in, I2C 0x3B, SDA 4, SCL 8, polled (no interrupt used) |
| Free GPIOs | P2: 5, 6, 7, 15, 16, 46, 9, 14. P3/P4: 17, 18. P1: UART0 TX/RX |

## Status

Tested on one board:

- display (landscape, correct colors, smooth updates), touch, backlight on/off and brightness
- WiFi, MQTT and Home Assistant integration

Not tested: OTA, sleep/wake behaviour, GIF/animations, screenshot, SD card, audio, battery.

## How it works

- The AXS15231B in QSPI mode only accepts whole frames, so the driver keeps a full frame in PSRAM
  (`Arduino_Canvas`) and sends it after the last LVGL area of each refresh.
- Rotation is done by LVGL (`HASP_LV_USE_SW_ROTATE`). The panel itself stays in portrait.
  `HASP_DEFAULT_ROTATION` sets the default (1 or 3 for landscape).
- Arduino_GFX 1.4.7 (the version pinned by openHASP) is used with the init table of the vendor demo.

## Things learned on the hardware

- SPI mode must be 0. Mode 3 (used by the vendor demo through esp_lcd) gives noise with Arduino_GFX.
- The init table of Arduino_GFX 1.6.x gives sync errors on this board.
- With `ARDUINO_USB_CDC_ON_BOOT=1` the board did not start when powered from a plain power
  supply. The cause was not investigated, so the console is on UART0 (header P1) and on telnet.

## Build

Create `platformio_override.ini` in the project root:

```
[platformio]
extra_configs =
    user_setups/esp32s3/guition-jc3248w535.ini

[override]
build_flags =
extra_default_envs = guition-jc3248w535_16MB
```

```
git clone --recursive <your fork>
pio run -e guition-jc3248w535_16MB -t upload --upload-port COMx
```

If the board does not connect: hold BOOT, press and release RST, then release BOOT.
Save the factory firmware first:
`esptool.py --chip esp32s3 --port COMx read_flash 0 0x1000000 backup.bin`.

## Touch adjustments

In the .ini: `TOUCH_AXS_MIRROR_X` / `TOUCH_AXS_MIRROR_Y` if an axis is reversed,
`HASP_TOUCH_AXS_DEBUG` to log the first point of every touch.

## Credits

The display init table comes from the Guition vendor demo (`esp_bsp.c`, CC0-1.0).
The touch protocol follows the vendor demo and the MIT-licensed
[JC3248W535-Driver](https://github.com/me-processware/JC3248W535-Driver) by Processware.
