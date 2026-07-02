#include <pebble.h>
#include "message_keys.auto.h"

static Window *s_window;
static BitmapLayer *s_logo_layer;
static GBitmap *s_logo_bitmap;
static TextLayer *s_interval_label;
static TextLayer *s_interval_pct_layer;
static TextLayer *s_weekly_label;
static TextLayer *s_weekly_pct_layer;
static TextLayer *s_reset_layer;
static TextLayer *s_status_layer;
static Layer *s_interval_bar;
static Layer *s_weekly_bar;

static char s_reset_text[32];
static char s_interval_time_text[16];
static char s_weekly_time_text[16];
static int s_interval_pct = 0;
static int s_weekly_pct = 0;
static int s_theme = 0; // 0=A Classic Red, 1=D Dark+Accent

// ── Progress bar drawing ──────────────────────────────────────────

static void prv_bar_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int bar_h = 10;
  int bar_y = (bounds.size.h - bar_h) / 2;
  GRect bar_bounds = GRect(2, bar_y, bounds.size.w - 4, bar_h);
  int radius = bar_h / 2;

  int pct = (layer == s_interval_bar) ? s_interval_pct : s_weekly_pct;

  // Background
  if (s_theme == 0) {
    graphics_context_set_fill_color(ctx, GColorBlack);
  } else {
    graphics_context_set_fill_color(ctx, GColorDarkGray);
  }
  graphics_fill_rect(ctx, bar_bounds, radius, GCornersAll);

  // Fill
  if (pct > 0) {
    int fill_w = (bar_bounds.size.w * pct) / 100;
    if (fill_w < bar_h) fill_w = bar_h;
    GRect fill = GRect(bar_bounds.origin.x, bar_y, fill_w, bar_h);
#ifdef PBL_COLOR
    if (s_theme == 0) {
      graphics_context_set_fill_color(ctx, (layer == s_interval_bar) ? GColorRed : GColorOrange);
    } else {
      graphics_context_set_fill_color(ctx, GColorRed);
    }
#else
    graphics_context_set_fill_color(ctx, GColorWhite);
#endif
    graphics_fill_rect(ctx, fill, radius, GCornersAll);
  }
}

// ── Communication ──────────────────────────────────────────────────

static void request_balance(void) {
  DictionaryIterator *iter;
  app_message_outbox_begin(&iter);
  dict_write_uint8(iter, MESSAGE_KEY_KEY_REQUEST, 1);
  app_message_outbox_send();
}

static void prv_select_click_handler(ClickRecognizerRef recognizer, void *context) {
  text_layer_set_text(s_reset_layer, "Refreshing...");
  text_layer_set_text(s_status_layer, "");
  request_balance();
}

static void prv_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;

  t = dict_find(iter, MESSAGE_KEY_KEY_INTERVAL_PCT);
  if (t) {
    s_interval_pct = t->value->int32;
    snprintf(s_interval_time_text, sizeof(s_interval_time_text), "%d%%", s_interval_pct);
    text_layer_set_text(s_interval_pct_layer, s_interval_time_text);
    layer_mark_dirty(s_interval_bar);
  }

  t = dict_find(iter, MESSAGE_KEY_KEY_WEEKLY_PCT);
  if (t) {
    s_weekly_pct = t->value->int32;
    snprintf(s_weekly_time_text, sizeof(s_weekly_time_text), "%d%%", s_weekly_pct);
    text_layer_set_text(s_weekly_pct_layer, s_weekly_time_text);
    layer_mark_dirty(s_weekly_bar);
  }

  t = dict_find(iter, MESSAGE_KEY_KEY_RESET_TIME);
  if (t) {
    snprintf(s_reset_text, sizeof(s_reset_text), "Reset: %s", t->value->cstring);
    text_layer_set_text(s_reset_layer, s_reset_text);
  }

  t = dict_find(iter, MESSAGE_KEY_KEY_THEME);
  if (t) {
    s_theme = t->value->int32;
#ifdef PBL_COLOR
    if (s_theme == 0) {
      window_set_background_color(s_window, GColorBulgarianRose);
    } else {
      window_set_background_color(s_window, GColorBlack);
    }
#endif
    layer_mark_dirty(s_interval_bar);
    layer_mark_dirty(s_weekly_bar);
  }

  t = dict_find(iter, MESSAGE_KEY_KEY_STATUS);
  if (t) {
    text_layer_set_text(s_reset_layer, t->value->cstring);
    if (strcmp(t->value->cstring, "Loading...") == 0) {
      text_layer_set_text(s_status_layer, "");
    }
  } else if (dict_find(iter, MESSAGE_KEY_KEY_INTERVAL_PCT) || dict_find(iter, MESSAGE_KEY_KEY_WEEKLY_PCT)) {
    text_layer_set_text(s_status_layer, "SELECT to refresh");
  }
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  text_layer_set_text(s_status_layer, "Msg dropped");
}

// ── Window ─────────────────────────────────────────────────────────

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif

  // Logo
  s_logo_bitmap = gbitmap_create_with_resource(RESOURCE_ID_LOGO);
  s_logo_layer = bitmap_layer_create(GRect((bounds.size.w - 80) / 2, 2, 80, 22));
  bitmap_layer_set_bitmap(s_logo_layer, s_logo_bitmap);
  bitmap_layer_set_compositing_mode(s_logo_layer, GCompOpSet);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_logo_layer));

  // ── 5h Interval ──
  s_interval_label = text_layer_create(GRect(4, 30, 56, 16));
  text_layer_set_text(s_interval_label, "5h Used");
  text_layer_set_font(s_interval_label, fonts_get_system_font(FONT_KEY_GOTHIC_14));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_interval_label, GColorLightGray);
  text_layer_set_background_color(s_interval_label, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_interval_label));

  s_interval_pct_layer = text_layer_create(GRect(bounds.size.w - 38, 30, 34, 16));
  text_layer_set_text(s_interval_pct_layer, "");
  text_layer_set_text_alignment(s_interval_pct_layer, GTextAlignmentRight);
  text_layer_set_font(s_interval_pct_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_interval_pct_layer, GColorWhite);
  text_layer_set_background_color(s_interval_pct_layer, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_interval_pct_layer));

  s_interval_bar = layer_create(GRect(4, 48, bounds.size.w - 8, 12));
  layer_set_update_proc(s_interval_bar, prv_bar_update);
  layer_add_child(window_layer, s_interval_bar);

  // ── Weekly ──
  s_weekly_label = text_layer_create(GRect(4, 72, 56, 16));
  text_layer_set_text(s_weekly_label, "Wk Used");
  text_layer_set_font(s_weekly_label, fonts_get_system_font(FONT_KEY_GOTHIC_14));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_weekly_label, GColorLightGray);
  text_layer_set_background_color(s_weekly_label, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_weekly_label));

  s_weekly_pct_layer = text_layer_create(GRect(bounds.size.w - 38, 72, 34, 16));
  text_layer_set_text(s_weekly_pct_layer, "");
  text_layer_set_text_alignment(s_weekly_pct_layer, GTextAlignmentRight);
  text_layer_set_font(s_weekly_pct_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_weekly_pct_layer, GColorWhite);
  text_layer_set_background_color(s_weekly_pct_layer, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_weekly_pct_layer));

  s_weekly_bar = layer_create(GRect(4, 90, bounds.size.w - 8, 12));
  layer_set_update_proc(s_weekly_bar, prv_bar_update);
  layer_add_child(window_layer, s_weekly_bar);

  // Reset time
  s_reset_layer = text_layer_create(GRect(0, 114, bounds.size.w, 24));
  text_layer_set_text(s_reset_layer, "Loading...");
  text_layer_set_text_alignment(s_reset_layer, GTextAlignmentCenter);
  text_layer_set_font(s_reset_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_reset_layer, GColorWhite);
  text_layer_set_background_color(s_reset_layer, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_reset_layer));

  // Status
  s_status_layer = text_layer_create(GRect(0, bounds.size.h - 22, bounds.size.w, 16));
  text_layer_set_text(s_status_layer, "SELECT to refresh");
  text_layer_set_text_alignment(s_status_layer, GTextAlignmentCenter);
  text_layer_set_font(s_status_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
#ifdef PBL_COLOR
  text_layer_set_text_color(s_status_layer, GColorLightGray);
  text_layer_set_background_color(s_status_layer, GColorClear);
#endif
  layer_add_child(window_layer, text_layer_get_layer(s_status_layer));
}

static void prv_window_unload(Window *window) {
  gbitmap_destroy(s_logo_bitmap);
  bitmap_layer_destroy(s_logo_layer);
  text_layer_destroy(s_interval_label);
  text_layer_destroy(s_weekly_label);
  text_layer_destroy(s_reset_layer);
  text_layer_destroy(s_status_layer);
  layer_destroy(s_interval_bar);
  layer_destroy(s_weekly_bar);
}

static void prv_init(void) {
  app_message_register_inbox_received(prv_inbox_received);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  app_message_open(256, 64);

  s_window = window_create();
  window_set_click_config_provider(s_window, prv_click_config_provider);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
}

static void prv_deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
