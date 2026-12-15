/*
 * Widgets demo — Parte 3 del ebook "Crea Interfaces Gráficas con LVGL y ESP32".
 * Misma base que hello_world: una pantalla con label, botón, switch y LED.
 * Requiere LVGL 9, ESP32, TFT ILI9341 por SPI (TFT_eSPI).
 */
#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>

#define DISP_HOR_RES 240
#define DISP_VER_RES 320

lv_display_t *display = NULL;

/* Draw buffer (array de píxeles); LVGL renderiza aquí antes del flush */
#define BYTES_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_RGB565))
static uint8_t draw_buf[DISP_HOR_RES * DISP_VER_RES / 10 * BYTES_PER_PIXEL];

TFT_eSPI tft = TFT_eSPI(DISP_HOR_RES, DISP_VER_RES);

/* Widgets de la pantalla demo (globales para usar luego en eventos) */
lv_obj_t *screen_demo;
lv_obj_t *label_title;
lv_obj_t *btn;
lv_obj_t *sw;
lv_obj_t *led;

void demo_screen_init(void);

/* Tick callback: LVGL usa esto para animaciones y timers */
static uint32_t tick_cb(void) {
  return millis();
}

/* Flush callback: envía el buffer al display físico */
void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);
  uint16_t *buf16 = (uint16_t *)px_map;
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors(buf16, w * h, true);
  tft.endWrite();
  lv_display_flush_ready(disp);
}

/* Input device read callback: lee el touch y actualiza coordenadas */
void touchpad_read_cb(lv_indev_t *indev, lv_indev_data_t *data) {
  uint16_t touch_x = 0, touch_y = 0;
  bool touched = tft.getTouch(&touch_x, &touch_y, 600);
  if (!touched) {
    data->state = LV_INDEV_STATE_REL;
  } else {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = touch_x;
    data->point.y = touch_y;
  }
}

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(0);
  uint16_t cal_data[5] = {363, 3382, 297, 3319, 2};
  tft.setTouch(cal_data);

  lv_init();
  lv_tick_set_cb(tick_cb);
  display = lv_display_create(DISP_HOR_RES, DISP_VER_RES);
  lv_display_set_buffers(display, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, flush_cb);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchpad_read_cb);

  demo_screen_init();

  Serial.println("Widgets demo ready");
}

void loop() {
  lv_timer_handler();
  delay(5);
}

void demo_screen_init(void) {
  screen_demo = lv_obj_create(NULL);
  lv_obj_clear_flag(screen_demo, LV_OBJ_FLAG_SCROLLABLE);

  /* Título: label centrado arriba */
  label_title = lv_label_create(screen_demo);
  lv_label_set_text(label_title, "Widgets basicos");
  lv_obj_set_width(label_title, LV_SIZE_CONTENT);
  lv_obj_set_height(label_title, LV_SIZE_CONTENT);
  lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);

  /* Botón: ancho fijo, debajo del título */
  btn = lv_button_create(screen_demo);
  lv_obj_set_size(btn, 120, 40);
  lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 60);
  lv_obj_t *btn_label = lv_label_create(btn);
  lv_label_set_text(btn_label, "Pulsar");
  lv_obj_center(btn_label);

  /* Switch: a la izquierda */
  sw = lv_switch_create(screen_demo);
  lv_obj_align(sw, LV_ALIGN_LEFT_MID, 40, 20);
  lv_obj_set_style_bg_color(sw, lv_color_black(), LV_PART_MAIN);

  /* LED: a la derecha, verde, encendido */
  led = lv_led_create(screen_demo);
  lv_obj_set_size(led, 24, 24);
  lv_obj_align(led, LV_ALIGN_RIGHT_MID, -40, 20);
  lv_led_set_color(led, lv_color_hex(0x00ff00));
  lv_led_on(led);

  lv_disp_load_scr(screen_demo);
}
