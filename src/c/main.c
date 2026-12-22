#include <pebble.h>

#define SETTINGS_KEY 3
#define WEATHER_KEY 4
#define BIG_SCREEN (PBL_DISPLAY_HEIGHT >= 200)
#define ICON_SCALE (BIG_SCREEN ? 2 : 1)
#define ICON_SIZE (12 * ICON_SCALE)
#define BAR_H 4
#define WEATHER_REFRESH (30 * 60)
#define WEATHER_RETRY (10 * 60)
#define WEATHER_MAX_AGE (3 * 60 * 60)

enum { W_NONE, W_HR, W_STEPS, W_DIST, W_KCAL, W_SLEEP, W_BATT, W_PHONE, W_DATE, W_WEATHER };

// The other platforms have no heart rate sensor. Keep in sync with Slot1 in config.js.
#if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_EMERY)
#define DEFAULT_SLOT1 W_HR
#else
#define DEFAULT_SLOT1 W_DATE
#endif

typedef struct {
  uint8_t slot[2];
  bool imperial;
  bool light;
  GColor icon[2];
  GColor accent;
  bool goal_bar;
  int32_t step_goal;
  uint8_t quick_slot;
} Settings;

typedef struct {
  int16_t temp_c10;  // tenths of a degree Celsius
  uint8_t code;
  time_t at;
} Weather;

typedef const char *const Icon[12];

static const Icon ICON_HEART = {
  "............", "..##....##..", ".####..####.", "############",
  "############", "############", ".##########.", "..########..",
  "...######...", "....####....", ".....##.....", "............",
};
static const Icon ICON_STEPS = {
  "..##....##..", ".####..####.", "#####..#####", "#####..#####",
  "#####..#####", "#####..#####", ".####..####.", ".###....###.",
  "............", ".####..####.", ".####..####.", "..##....##..",
};
static const Icon ICON_DIST = {
  "....####....", "...######...", "..###..###..", "..##....##..",
  "..##....##..", "..###..###..", "...######...", "...######...",
  "....####....", ".....##.....", "............", "############",
};
static const Icon ICON_KCAL = {
  ".....#......", ".....##.....", "....###.....", "....####....",
  "...#####.#..", "..########..", "..########..", ".####..####.",
  ".###....###.", ".###....###.", "..###..###..", "...######...",
};
static const Icon ICON_SLEEP = {
  "....####....", "..####......", ".####.......", ".###........",
  "####........", "####........", "####........", "####.......#",
  ".####.....##", ".#####..###.", "..#######...", "....####....",
};
static const Icon ICON_BATT = {
  "............", "............", "##########..", "#........#..",
  "#........###", "#........###", "#........###", "#........#..",
  "##########..", "............", "............", "............",
};
static const Icon ICON_PHONE = {
  "...######...", "...#....#...", "...#....#...", "...#....#...",
  "...#....#...", "...#....#...", "...#....#...", "...#....#...",
  "...######...", "...##..##...", "...######...", "............",
};
static const Icon ICON_DATE = {
  "..#.....#...", "############", "#..........#", "############",
  "#..........#", "#.##.##.##.#", "#..........#", "#.##.##.##.#",
  "#..........#", "#.##.##....#", "#..........#", "############",
};
static const Icon ICON_SUN = {
  ".....##.....", ".#...##...#.", "..#......#..", "....####....",
  "...######...", "##.######.##", "##.######.##", "...######...",
  "....####....", "..#......#..", ".#...##...#.", ".....##.....",
};
static const Icon ICON_CLOUD = {
  "............", "............", "....####....", "...######...",
  ".##########.", "############", "############", ".##########.",
  "............", "............", "............", "............",
};
static const Icon ICON_RAIN = {
  "....####....", "...######...", ".##########.", "############",
  "############", ".##########.", "............", "..#..#..#...",
  ".#..#..#....", "............", "..#..#..#...", ".#..#..#....",
};
static const Icon ICON_SNOW = {
  "....####....", "...######...", ".##########.", "############",
  "############", ".##########.", "............", ".#...#...#..",
  "............", "...#...#...#", "............", ".#...#...#..",
};
static const Icon ICON_STORM = {
  "....####....", "...######...", ".##########.", "############",
  "############", ".##########.", "......##....", ".....##.....",
  "....######..", "......##....", ".....##.....", "....#.......",
};
static const Icon ICON_FOG = {
  "............", "############", "............", "..########..",
  "............", "############", "............", "..########..",
  "............", "############", "............", "............",
};

// Platforms without the 60px LECO draw digits of the same size from seven bars:
// bit 0 top, 1 top right, 2 bottom right, 3 bottom, 4 bottom left, 5 top left, 6 middle.
#if !defined(FONT_KEY_LECO_60_NUMBERS_AM_PM)
#define DRAWN_DIGITS
#define DIGIT_W 28
#define DIGIT_H 42
#define DIGIT_STROKE 8
static const uint8_t DIGIT_BARS[10] = {0x3f, 0x00, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
#endif

static Window *s_window;
static Layer *s_canvas;
static Settings s_settings;
static Weather s_weather;
static time_t s_weather_requested;
static GFont s_time_big, s_time_small, s_value_font;

static void load_settings(void) {
  s_settings = (Settings){
    .slot = {DEFAULT_SLOT1, W_STEPS},
    .icon = {PBL_IF_COLOR_ELSE(GColorRed, GColorWhite), PBL_IF_COLOR_ELSE(GColorPictonBlue, GColorWhite)},
    .accent = PBL_IF_COLOR_ELSE(GColorPictonBlue, GColorWhite),
    .step_goal = 10000,
    .quick_slot = W_DATE,
  };
  persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  persist_read_data(WEATHER_KEY, &s_weather, sizeof(s_weather));
}

static bool weather_wanted(void) {
  return s_settings.slot[0] == W_WEATHER || s_settings.slot[1] == W_WEATHER ||
         s_settings.quick_slot == W_WEATHER;
}

// force skips the retry throttle; used when JS has just come up, the phone reconnects or settings changed.
static void request_weather(bool force) {
  time_t now = time(NULL);
  if (!weather_wanted() || now - s_weather.at < WEATHER_REFRESH) return;
  if (!force && now - s_weather_requested < WEATHER_RETRY) return;
  if (!connection_service_peek_pebble_app_connection()) return;
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_uint8(iter, MESSAGE_KEY_RequestWeather, 1);
  if (app_message_outbox_send() == APP_MSG_OK) s_weather_requested = now;
}

static const char *const *weather_icon(uint8_t code) {
  if (code <= 1) return ICON_SUN;
  if (code <= 3) return ICON_CLOUD;
  if (code == 45 || code == 48) return ICON_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return ICON_SNOW;
  if (code >= 95) return ICON_STORM;
  return ICON_RAIN;
}

static int round_div(int n, int d) {
  return (n + (n < 0 ? -d : d) / 2) / d;
}

// Fills buf with the widget's value and returns its icon.
static const char *const *widget_value(int widget, char *buf, size_t len) {
  buf[0] = '\0';
  switch (widget) {
    case W_HR: {
      HealthValue bpm = health_service_peek_current_value(HealthMetricHeartRateBPM);
      if (bpm > 0) snprintf(buf, len, "%d", (int)bpm); else snprintf(buf, len, "--");
      return ICON_HEART;
    }
    case W_STEPS:
      snprintf(buf, len, "%d", (int)health_service_sum_today(HealthMetricStepCount));
      return ICON_STEPS;
    case W_DIST: {
      int m = health_service_sum_today(HealthMetricWalkedDistanceMeters);
      int tenths = s_settings.imperial ? m * 10 / 1609 : m / 100;
      snprintf(buf, len, "%d.%d", tenths / 10, tenths % 10);
      return ICON_DIST;
    }
    case W_KCAL:
      snprintf(buf, len, "%d", (int)health_service_sum_today(HealthMetricActiveKCalories));
      return ICON_KCAL;
    case W_SLEEP: {
      int min = health_service_sum_today(HealthMetricSleepSeconds) / 60;
      snprintf(buf, len, "%d:%02d", min / 60, min % 60);
      return ICON_SLEEP;
    }
    case W_BATT:
      snprintf(buf, len, "%d", battery_state_service_peek().charge_percent);
      return ICON_BATT;
    case W_PHONE:
      return ICON_PHONE;
    case W_DATE: {
      time_t now = time(NULL);
      strftime(buf, len, "%d-%m", localtime(&now));
      return ICON_DATE;
    }
    case W_WEATHER:
      if (time(NULL) - s_weather.at > WEATHER_MAX_AGE) {
        snprintf(buf, len, "--");
        return ICON_CLOUD;
      }
      snprintf(buf, len, "%d", s_settings.imperial ? round_div(s_weather.temp_c10 * 9 + 1600, 50)
                                                   : round_div(s_weather.temp_c10, 10));
      return weather_icon(s_weather.code);
  }
  return NULL;
}

static void draw_icon(GContext *ctx, const char *const *icon, GPoint at) {
  for (int y = 0; y < 12; y++) {
    for (int x = 0; x < 12; x++) {
      if (icon[y][x] != '#') continue;
      int run = 1;
      while (x + run < 12 && icon[y][x + run] == '#') run++;
      graphics_fill_rect(ctx, GRect(at.x + x * ICON_SCALE, at.y + y * ICON_SCALE,
                                    run * ICON_SCALE, ICON_SCALE), 0, GCornerNone);
      x += run;
    }
  }
}

// System fonts render glyphs below the top of their text box; measure the box so
// layout can work in visible-digit heights instead.
static GSize text_size(const char *text, GFont font) {
  return graphics_text_layout_get_content_size(text, font, GRect(0, 0, 400, 200),
                                               GTextOverflowModeFill, GTextAlignmentLeft);
}

static void draw_widget(GContext *ctx, int widget, GPoint at, int row_h, GColor icon_color, GColor fg) {
  char buf[16];
  const char *const *icon = widget_value(widget, buf, sizeof(buf));
  if (!icon) return;

  GPoint icon_at = GPoint(at.x, at.y + (row_h - ICON_SIZE) / 2);
  graphics_context_set_fill_color(ctx, icon_color);
  draw_icon(ctx, icon, icon_at);

  if (widget == W_BATT) {
    int w = 8 * ICON_SCALE * battery_state_service_peek().charge_percent / 100;
    graphics_fill_rect(ctx, GRect(icon_at.x + ICON_SCALE, icon_at.y + 3 * ICON_SCALE, w, 5 * ICON_SCALE),
                       0, GCornerNone);
  } else if (widget == W_PHONE && !connection_service_peek_pebble_app_connection()) {
    graphics_context_set_stroke_color(ctx, fg);
    graphics_context_set_stroke_width(ctx, ICON_SCALE + 1);
    graphics_draw_line(ctx, icon_at, GPoint(icon_at.x + ICON_SIZE, icon_at.y + ICON_SIZE));
  }

  GSize box = text_size("0", s_value_font);
  int visible = box.h * 3 / 4;
  graphics_context_set_text_color(ctx, fg);
  graphics_draw_text(ctx, buf, s_value_font,
                     GRect(at.x + ICON_SIZE + 4 * ICON_SCALE, at.y + (row_h - visible) / 2 - (box.h - visible),
                           200, box.h),
                     GTextOverflowModeFill, GTextAlignmentLeft, NULL);
}

static int widget_width(int widget) {
  char buf[16];
  if (!widget_value(widget, buf, sizeof(buf))) return 0;
  return ICON_SIZE + 4 * ICON_SCALE + (buf[0] ? text_size(buf, s_value_font).w : 0);
}

#if defined(DRAWN_DIGITS)
static void draw_digit(GContext *ctx, int digit, int x, int y) {
  const int w = DIGIT_W, h = DIGIT_H, s = DIGIT_STROKE;
  if (digit == 1) {
    graphics_fill_rect(ctx, GRect(x + 2, y, w / 2 + s / 2 - 2, s), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(x + (w - s) / 2, y, s, h), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(x + 2, y + h - s, w - 4, s), 0, GCornerNone);
    return;
  }
  const GRect bars[] = {
    GRect(x, y, w, s),
    GRect(x + w - s, y, s, h / 2),
    GRect(x + w - s, y + h / 2, s, h / 2),
    GRect(x, y + h - s, w, s),
    GRect(x, y + h / 2, s, h / 2),
    GRect(x, y, s, h / 2),
    GRect(x, y + (h - s) / 2, w, s),
  };
  for (int i = 0; i < 7; i++) {
    if (DIGIT_BARS[digit] & (1 << i)) graphics_fill_rect(ctx, bars[i], 0, GCornerNone);
  }
}
#endif

// font is NULL for the drawn digits.
static void draw_time_line(GContext *ctx, int value, GFont font, int y, int line_h, int width, GColor fg) {
#if defined(DRAWN_DIGITS)
  if (!font) {
    int x = (width - 2 * DIGIT_W - DIGIT_STROKE) / 2;
    graphics_context_set_fill_color(ctx, fg);
    draw_digit(ctx, value / 10, x, y);
    draw_digit(ctx, value % 10, x + DIGIT_W + DIGIT_STROKE, y);
    return;
  }
#endif
  char buf[3];
  snprintf(buf, sizeof(buf), "%02d", value);
  int box_h = text_size(buf, font).h;
  graphics_context_set_text_color(ctx, fg);
  graphics_draw_text(ctx, buf, font, GRect(0, y - (box_h - line_h), width, box_h),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);
}

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect full = layer_get_bounds(layer);
  GRect area = layer_get_unobstructed_bounds(layer);
  bool quick_view = area.size.h < full.size.h;
  GColor bg = s_settings.light ? GColorWhite : GColorBlack;
  GColor fg = s_settings.light ? GColorBlack : GColorWhite;

  graphics_context_set_fill_color(ctx, bg);
  graphics_fill_rect(ctx, full, 0, GCornerNone);

  int widgets[2], rows = 0;
  GColor icon_colors[2];
  if (quick_view) {
    if (s_settings.quick_slot != W_NONE) {
      icon_colors[rows] = PBL_IF_COLOR_ELSE(s_settings.icon[s_settings.quick_slot == s_settings.slot[1]], fg);
      widgets[rows++] = s_settings.quick_slot;
    }
  } else {
    for (int i = 0; i < 2; i++) {
      if (s_settings.slot[i] == W_NONE) continue;
      icon_colors[rows] = PBL_IF_COLOR_ELSE(s_settings.icon[i], fg);
      widgets[rows++] = s_settings.slot[i];
    }
  }
  bool goal_bar = s_settings.goal_bar && !quick_view;

  // Visible digit height is roughly 3/4 of the font's text box; overlap lines by the rest.
  int row_h = BIG_SCREEN ? ICON_SIZE + 8 : text_size("0", s_value_font).h * 3 / 4 + 2;
  int avail_h = area.size.h - (goal_bar ? 2 * BAR_H : 0) - 4;

  GFont time_font = s_time_big;
#if defined(DRAWN_DIGITS)
  int line_h = DIGIT_H;
#else
  int line_h = text_size("00", time_font).h * 3 / 4;
#endif
  if (2 * line_h + line_h / 10 + line_h / 2 + rows * row_h > avail_h) {
    time_font = s_time_small;
    line_h = text_size("00", time_font).h * 3 / 4;
  }
  int gap = line_h / 10;
  int widgets_gap = rows ? line_h / 2 : 0;
  int total_h = 2 * line_h + gap + widgets_gap + rows * row_h;
  int top = area.origin.y + (area.size.h - (goal_bar ? 2 * BAR_H : 0) - total_h) / 2;

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int hour = t->tm_hour;
  if (!clock_is_24h_style()) hour = hour % 12 ? hour % 12 : 12;

  draw_time_line(ctx, hour, time_font, top, line_h, full.size.w, fg);
  draw_time_line(ctx, t->tm_min, time_font, top + line_h + gap, line_h, full.size.w, fg);

  int y = top + 2 * line_h + gap + widgets_gap;
  for (int i = 0; i < rows; i++, y += row_h) {
    int x = (full.size.w - widget_width(widgets[i])) / 2;
    draw_widget(ctx, widgets[i], GPoint(x, y), row_h, icon_colors[i], fg);
  }

  if (goal_bar) {
    int steps = health_service_sum_today(HealthMetricStepCount);
    int goal = s_settings.step_goal > 0 ? s_settings.step_goal : 10000;
    int permille = steps >= goal ? 1000 : steps * 1000 / goal;
    graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(s_settings.accent, fg));
#if defined(PBL_ROUND)
    graphics_fill_radial(ctx, full, GOvalScaleModeFitCircle, BAR_H, 0,
                         TRIG_MAX_ANGLE * permille / 1000);
#else
    graphics_fill_rect(ctx, GRect(0, full.size.h - BAR_H, full.size.w * permille / 1000, BAR_H),
                       0, GCornerNone);
#endif
  }
}

static void redraw(void) {
  layer_mark_dirty(s_canvas);
}

static void tick_handler(struct tm *tick_time, TimeUnits changed) {
  redraw();
  request_weather(false);
}

static void health_handler(HealthEventType event, void *context) {
  redraw();
}

static void battery_handler(BatteryChargeState state) {
  redraw();
}

static void connection_handler(bool connected) {
  if (connected) request_weather(true);
  redraw();
}

static void unobstructed_change(AnimationProgress progress, void *context) {
  redraw();
}

static int32_t tuple_int(Tuple *t) {
  return t->type == TUPLE_CSTRING ? atoi(t->value->cstring) : t->value->int32;
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;
  if ((t = dict_find(iter, MESSAGE_KEY_WeatherTemp))) {
    s_weather.temp_c10 = tuple_int(t);
    if ((t = dict_find(iter, MESSAGE_KEY_WeatherCode))) s_weather.code = tuple_int(t);
    s_weather.at = time(NULL);
    persist_write_data(WEATHER_KEY, &s_weather, sizeof(s_weather));
  }

  bool settings_changed = false;
  if ((t = dict_find(iter, MESSAGE_KEY_Slot1))) { s_settings.slot[0] = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_Slot2))) { s_settings.slot[1] = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_QuickSlot))) { s_settings.quick_slot = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_Imperial))) { s_settings.imperial = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_Light))) { s_settings.light = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_GoalBar))) { s_settings.goal_bar = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_StepGoal))) { s_settings.step_goal = tuple_int(t); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_Icon1Color))) { s_settings.icon[0] = GColorFromHEX(tuple_int(t)); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_Icon2Color))) { s_settings.icon[1] = GColorFromHEX(tuple_int(t)); settings_changed = true; }
  if ((t = dict_find(iter, MESSAGE_KEY_AccentColor))) { s_settings.accent = GColorFromHEX(tuple_int(t)); settings_changed = true; }
  if (settings_changed) {
    persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  }

  if (settings_changed || dict_find(iter, MESSAGE_KEY_RequestWeather)) request_weather(true);
  redraw();
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
}

static void init(void) {
  load_settings();

#if !defined(DRAWN_DIGITS)
  s_time_big = fonts_get_system_font(FONT_KEY_LECO_60_NUMBERS_AM_PM);
#endif
  s_time_small = fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS);
  s_value_font = fonts_get_system_font(BIG_SCREEN ? FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM
                                                  : FONT_KEY_LECO_20_BOLD_NUMBERS);

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  health_service_events_subscribe(health_handler, NULL);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = connection_handler});
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){.change = unobstructed_change}, NULL);

  app_message_register_inbox_received(inbox_received);
  app_message_open(256, 64);
}

static void deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
