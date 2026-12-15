# Práctica 1 — Fuentes e iconos (Capítulo 5, unificada)

Una sola pantalla de ejemplo: **barra de estado** (WiFi / Bluetooth / batería con `LV_SYMBOL_*`), **título** con fuente aplicada **directamente** en el `lv_label`, y **dos botones** con **`lv_style_t`** en el texto. El `lv_timer` solo **anima** la barra para ver la API; no es lógica de producto.

Código: `src/main.cpp` → función `practice1_ui_init()` (misma idea que el listado “código completo” del capítulo, más TFT_eSPI y buffer).

## Requisitos

- ESP32, ILI9341 + **TFT_eSPI**, LVGL **9.5.x** (`platformio.ini`).
- Ajusta pines y `cal_data` en `main.cpp` si tu hardware no coincide.

## `lv_conf.h` (FONT USAGE)

Habilita al menos:

```c
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
```

## Compilar

Abre `fonts_icons_images` en PlatformIO, compila y sube al ESP32.
