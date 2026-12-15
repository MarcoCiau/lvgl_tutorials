/**
 * Capítulo 5 — Práctica 1 (fusionada): tipografías, barra de iconos y botones.
 * Referencia: ebook/capitulo5_imagenes_iconos_tipografias.md
 *
 * Enfoque: construcción de interfaz con LVGL (widgets, fuentes, símbolos).
 * El timer y status_set_* solo demuestran la API en pantalla; no son lógica
 * de negocio (WiFi real, BLE, fuel gauge, etc.).
 *
 * Antes de compilar: en include/lv_conf.h activa LV_FONT_MONTSERRAT_16 y
 * LV_FONT_MONTSERRAT_20 (sección FONT USAGE).
 */

/* ---------- Includes ---------- */
#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>

/* ---------- Display ---------- */
#define DISP_HOR_RES 240
#define DISP_VER_RES 320

#define BYTES_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_RGB565))
static uint8_t draw_buf[DISP_HOR_RES * DISP_VER_RES / 10 * BYTES_PER_PIXEL];

static lv_display_t *display = nullptr;
static TFT_eSPI tft = TFT_eSPI(DISP_HOR_RES, DISP_VER_RES);

/* ---------- Pantalla de la práctica ---------- */
static lv_obj_t *screen_practice = nullptr;
static lv_obj_t *s_status_bar = nullptr;

/* Paso 1 — título (fuente directa en el label) */
static lv_obj_t *label_title = nullptr;

/* Paso 3 — botones (lv_style_t en el label hijo) */
static lv_style_t style_btn_label;
static lv_obj_t *btn_ok = nullptr;
static lv_obj_t *btn_cfg = nullptr;

/* Paso 2 — barra de estado (tres lv_label + LV_SYMBOL_*) */
static lv_obj_t *lbl_wifi = nullptr;
static lv_obj_t *lbl_bt = nullptr;
static lv_obj_t *lbl_bat = nullptr;

/* ---------- Tick, flush, touch (misma base que hello_world) ---------- */
static uint32_t tick_cb(void) { return millis(); }

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = (uint32_t)(area->x2 - area->x1 + 1);
  uint32_t h = (uint32_t)(area->y2 - area->y1 + 1);
  uint16_t *buf16 = (uint16_t *)px_map;
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors(buf16, w * h, true);
  tft.endWrite();
  lv_display_flush_ready(disp);
}

static void touchpad_read_cb(lv_indev_t *indev, lv_indev_data_t *data) {
  (void)indev;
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

/* ---------- Paso 3: estilo reutilizable para rótulos de botón ---------- */
static void styles_init(void) {
  lv_style_init(&style_btn_label);
  lv_style_set_text_font(&style_btn_label, &lv_font_montserrat_16);
  lv_style_set_text_color(&style_btn_label, lv_color_hex(0xE8E8E8));
}

static lv_obj_t *make_labeled_button(lv_obj_t *parent, lv_style_t * style, const char *txt) {
  lv_obj_t *btn = lv_button_create(parent);
  lv_obj_set_size(btn, 118, 40);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, txt);
  lv_obj_add_style(lbl, style, 0);
  lv_obj_center(lbl);
  return btn;
}

/* ---------- Paso 2: barra de estado (solo UI; datos simulados fuera) ---------- */
static void style_icon(lv_obj_t *obj) {
  lv_obj_set_style_text_font(obj, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(obj, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(obj, 0, 0);
}

static void status_bar_init(lv_obj_t *parent) {
  s_status_bar = lv_obj_create(parent);
  lv_obj_set_size(s_status_bar, lv_pct(100), 30);
  lv_obj_align(s_status_bar, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_bg_color(s_status_bar, lv_color_hex(0x1e1e1e), 0);
  lv_obj_set_style_pad_hor(s_status_bar, 8, 0);
  lv_obj_set_style_pad_ver(s_status_bar, 4, 0);
  lv_obj_clear_flag(s_status_bar, LV_OBJ_FLAG_SCROLLABLE);

  lbl_wifi = lv_label_create(s_status_bar);
  lv_label_set_text(lbl_wifi, LV_SYMBOL_WIFI);
  style_icon(lbl_wifi);
  lv_obj_align(lbl_wifi, LV_ALIGN_RIGHT_MID, -4, 0);

  lbl_bt = lv_label_create(s_status_bar);
  lv_label_set_text(lbl_bt, LV_SYMBOL_BLUETOOTH);
  style_icon(lbl_bt);
  lv_obj_align_to(lbl_bt, lbl_wifi, LV_ALIGN_OUT_LEFT_MID, -10, 0);

  lbl_bat = lv_label_create(s_status_bar);
  lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_FULL);
  style_icon(lbl_bat);
  lv_obj_align_to(lbl_bat, lbl_bt, LV_ALIGN_OUT_LEFT_MID, -10, 0);
}

void status_set_battery_percent(int percent) {
  if (percent >= 87)
    lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_FULL);
  else if (percent >= 62)
    lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_3);
  else if (percent >= 37)
    lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_2);
  else if (percent >= 12)
    lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_1);
  else
    lv_label_set_text(lbl_bat, LV_SYMBOL_BATTERY_EMPTY);
}

void status_set_wifi(bool on) {
  lv_label_set_text(lbl_wifi, on ? LV_SYMBOL_WIFI : " ");
}

void status_set_ble(bool on) {
  lv_label_set_text(lbl_bt, on ? LV_SYMBOL_BLUETOOTH : " ");
}

/* Demo visual: quitar en integración real con sensores / stack de red */
static void demo_timer_cb(lv_timer_t *t) {
  (void)t;
  static const int8_t bat_levels[] = {100, 55, 8, 100};
  static uint8_t bat_i = 0;
  static bool wifi_on = true;

  status_set_battery_percent(bat_levels[bat_i]);
  bat_i = (uint8_t)((bat_i + 1) % (sizeof(bat_levels) / sizeof(bat_levels[0])));

  wifi_on = !wifi_on;
  status_set_wifi(wifi_on);
}

/* ---------- Ensamblado: Pasos 2 → 1 → 3 (orden en pantalla) ---------- */
void practice1_ui_init(void) {
  // Inicializar estilos
  styles_init();
  // Crear pantalla
  screen_practice = lv_obj_create(nullptr);
  lv_obj_clear_flag(screen_practice, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(screen_practice, lv_color_hex(0x2c2c2c), 0);

  /* Paso 2 primero: barra arriba del wireframe */
  status_bar_init(screen_practice);

  /* Paso 1: fuente directa en el label del título (sin lv_style_t) */
  label_title = lv_label_create(screen_practice);
  lv_label_set_text(label_title, "MCiauTech - LVGL 9.5");
  lv_obj_set_style_text_font(label_title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(label_title, lv_color_hex(0xF0F0F0), 0);
  lv_obj_align(label_title, LV_ALIGN_CENTER, 0, -65);

  /* Paso 3: botones con estilo compartido en el label hijo */
  btn_ok = make_labeled_button(screen_practice, &style_btn_label, "OK");
  lv_obj_align_to(btn_ok, label_title, LV_ALIGN_OUT_BOTTOM_MID, -64, 36);

  btn_cfg = make_labeled_button(screen_practice, &style_btn_label, LV_SYMBOL_SETTINGS " Ajustes");
  lv_obj_align_to(btn_cfg, label_title, LV_ALIGN_OUT_BOTTOM_MID, 64, 36);

  // Mostrar pantalla
  lv_disp_load_scr(screen_practice);
  
  // Iniciar actualización de demostración
  lv_timer_create(demo_timer_cb, 2000, nullptr);
}

/* ---------- Arduino ---------- */
void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(0);
  uint16_t cal_data[5] = {363, 3382, 297, 3319, 2};
  tft.setTouch(cal_data);

  lv_init();
  lv_tick_set_cb(tick_cb);

  display = lv_display_create(DISP_HOR_RES, DISP_VER_RES);
  lv_display_set_buffers(display, draw_buf, nullptr, sizeof(draw_buf),
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, flush_cb);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchpad_read_cb);

  practice1_ui_init();

  Serial.println("Capitulo 5 — Práctica 1 lista");
}

void loop() {
  lv_timer_handler();
  delay(5);
}
