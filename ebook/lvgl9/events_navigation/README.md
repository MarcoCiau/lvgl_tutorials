# IoT Monitor — Capítulo 4 del ebook

Tres pantallas (**Inicio**, **Monitor** y **Configuración**) con eventos y navegación en LVGL 9. Misma base de hardware que `hello_world` y `widgets_demo`: ESP32, TFT ILI9341 y TFT_eSPI.

Este proyecto acompaña el capítulo *Eventos y navegación entre pantallas* del ebook **Crea Interfaces Gráficas con LVGL y ESP32**.

Lista de espera y acceso anticipado: [https://mciautech-lvgl-ebook.subscribepage.io/](https://mciautech-lvgl-ebook.subscribepage.io/)

## Qué hace

- **Inicio:** menú con botones Monitor y Configuración.
- **Monitor:** temperatura y humedad simuladas, más un botón Volver.
- **Configuración:** interruptor que guarda `feature_enabled` en `AppState`, más un botón Volver.

Las tres pantallas se crean una sola vez en `create_app()` y se cambian con `lv_screen_load()`. El mismo callback `navigate_event_cb()` sirve para todos los botones; el destino viaja en `user_data`. El interruptor usa `LV_EVENT_VALUE_CHANGED` y conserva su estado mientras el dispositivo sigue encendido, porque las pantallas no se destruyen al navegar.

Código: `src/main.cpp`.

En la TFT 2.8" (240×320) la etiqueta y el interruptor van uno debajo del otro, para que quepan en el ancho. El scroll de cada pantalla está desactivado: en este tamaño, arrastrar movería la vista.

## Requisitos

- LVGL 9 (9.5.0), ESP32 (por ejemplo Doit DevKit V1), TFT 2.8" ILI9341 por SPI (TFT_eSPI).
- `lv_conf.h` en `include/` (igual que en `hello_world`).

## Cómo compilar

Abre la carpeta `events_navigation` en PlatformIO y sube al ESP32. Si tu placa o pantalla usan otros pines, ajusta `platformio.ini` y la calibración táctil (`cal_data`) en `src/main.cpp`.

## Cómo probar

1. Al arrancar aparece **IoT Monitor**.
2. Pulsa **Monitor** y comprueba temperatura (`24.6 C`) y humedad (`58.0 %`).
3. Pulsa **Volver** para regresar a Inicio.
4. Abre **Configuración** y cambia el interruptor.
5. Vuelve a Inicio, entra otra vez a Configuración y verifica que el interruptor conserva el estado.

Los valores del monitor son ficticios: no se actualizan solos. En un proyecto real saldrían de un sensor y se guardarían en `AppState`, sin cambiar la navegación.
