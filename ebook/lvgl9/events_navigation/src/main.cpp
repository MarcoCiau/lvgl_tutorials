/*
 * IoT Monitor — Capítulo 4 del ebook "Crea Interfaces Gráficas con LVGL y ESP32".
 * Tres pantallas (Inicio, Monitor, Configuración), eventos y navegación con LVGL 9.
 * Misma base que hello_world: ESP32, TFT ILI9341 por SPI (TFT_eSPI).
 *
 * Ebook: https://mciautech-lvgl-ebook.subscribepage.io/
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

/* Datos de la aplicación, separados de los objetos gráficos. */
struct AppState {
  bool feature_enabled;
  float temperature;
  float humidity;
};

static AppState app_state = {
    true,
    24.6f,
    58.0f};

static lv_obj_t *screen_home = NULL;
static lv_obj_t *screen_monitor = NULL;
static lv_obj_t *screen_settings = NULL;

static void create_app(void);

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

static lv_obj_t *create_button(lv_obj_t *parent, const char *text,
                               lv_event_cb_t callback, void *user_data) {
  lv_obj_t *button = lv_button_create(parent);
  lv_obj_set_size(button, 180, 48);

  lv_obj_t *label = lv_label_create(button);
  lv_label_set_text(label, text);
  lv_obj_center(label);

  if (callback != NULL) {
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, user_data);
  }

  return button;
}

/* Un solo callback para todos los botones. El destino viaja en user_data. */
static void navigate_event_cb(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }

  lv_obj_t *destination = (lv_obj_t *)lv_event_get_user_data(e);
  if (destination != NULL) {
    lv_screen_load(destination);
  }
}

static void feature_switch_event_cb(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) {
    return;
  }

  lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
  app_state.feature_enabled = lv_obj_has_state(sw, LV_STATE_CHECKED);
}

static void create_home_screen(void) {
  lv_obj_t *title = lv_label_create(screen_home);
  lv_label_set_text(title, "IoT Monitor");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);

  lv_obj_t *monitor_button = create_button(screen_home, "Monitor",
                                           navigate_event_cb, screen_monitor);
  lv_obj_align(monitor_button, LV_ALIGN_CENTER, 0, -20);

  lv_obj_t *settings_button = create_button(
      screen_home, "Configuracion", navigate_event_cb, screen_settings);
  lv_obj_align(settings_button, LV_ALIGN_CENTER, 0, 40);
}

static void create_monitor_screen(void) {
  lv_obj_t *title = lv_label_create(screen_monitor);
  lv_label_set_text(title, "Monitor de sensores");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);

  lv_obj_t *temperature = lv_label_create(screen_monitor);
  lv_label_set_text_fmt(temperature, "Temperatura: %.1f C",
                        app_state.temperature);
  lv_obj_align(temperature, LV_ALIGN_CENTER, 0, -25);

  lv_obj_t *humidity = lv_label_create(screen_monitor);
  lv_label_set_text_fmt(humidity, "Humedad: %.1f %%", app_state.humidity);
  lv_obj_align(humidity, LV_ALIGN_CENTER, 0, 10);

  lv_obj_t *back_button =
      create_button(screen_monitor, "Volver", navigate_event_cb, screen_home);
  lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, -20);
}

static void create_settings_screen(void) {
  lv_obj_t *title = lv_label_create(screen_settings);
  lv_label_set_text(title, "Configuracion");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);

  lv_obj_t *feature_label = lv_label_create(screen_settings);
  lv_label_set_text(feature_label, "Funcion habilitada");
  lv_obj_align(feature_label, LV_ALIGN_CENTER, 0, -36);

  lv_obj_t *feature_switch = lv_switch_create(screen_settings);
  if (app_state.feature_enabled) {
    lv_obj_add_state(feature_switch, LV_STATE_CHECKED);
  }
  lv_obj_align(feature_switch, LV_ALIGN_CENTER, 0, 16);

  /* Registrar el callback después del estado inicial. */
  lv_obj_add_event_cb(feature_switch, feature_switch_event_cb,
                      LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *back_button =
      create_button(screen_settings, "Volver", navigate_event_cb, screen_home);
  lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, -20);
}

/*
 * Crea las tres pantallas una sola vez y muestra Inicio.
 * Llamar una vez, después de inicializar LVGL y el display.
 */
static void create_app(void) {
  screen_home = lv_obj_create(NULL);
  screen_monitor = lv_obj_create(NULL);
  screen_settings = lv_obj_create(NULL);

  /* En 240x320 el scroll por defecto mueve la vista al arrastrar. */
  lv_obj_clear_flag(screen_home, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(screen_monitor, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(screen_settings, LV_OBJ_FLAG_SCROLLABLE);

  create_home_screen();
  create_monitor_screen();
  create_settings_screen();

  lv_screen_load(screen_home);
}

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(0);
  uint16_t cal_data[5] = {409, 3382, 506, 3358, 6};
  tft.setTouch(cal_data);

  lv_init();
  lv_tick_set_cb(tick_cb);
  display = lv_display_create(DISP_HOR_RES, DISP_VER_RES);
  lv_display_set_buffers(display, draw_buf, NULL, sizeof(draw_buf),
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, flush_cb);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchpad_read_cb);

  create_app();

  Serial.println("IoT Monitor ready");
}

void loop() {
  lv_timer_handler();
  delay(5);
}