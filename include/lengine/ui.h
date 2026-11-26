#ifndef LE_UI_H
#define LE_UI_H

#include <stdint.h>

#include <raylib.h>

#include "clay.h"

typedef void (*le_ui_custom_draw_fn)(Clay_RenderCommand *command);

typedef struct {
  le_ui_custom_draw_fn draw;
  int (*is_live)(Clay_RenderCommand *command);
  uint64_t (*hash)(Clay_RenderCommand *command);
  float (*overflow)(Clay_RenderCommand *command);
} le_ui_layer_hooks;

typedef struct {
  int rects;     // redrawn this frame
  float redrawn; // their share of the screen, 0 to 1
  int commands;  // commands drawn into the layer this frame
} le_ui_layer_stats;

int le_ui_init(void);
void le_ui_shutdown(void);
void le_ui_begin_frame(float dt);

Clay_String le_ui_string(const char *s); // remember clay does not copy the string
Clay_String le_ui_format(const char *fmt, ...)
    __attribute__((format(printf, 1, 2)));

// redraws everything
void le_ui_render(Clay_RenderCommandArray commands,
                  le_ui_custom_draw_fn draw_custom);
// redraws changed
void le_ui_render_layered(Clay_RenderCommandArray commands,
                          const le_ui_layer_hooks *hooks);
void le_ui_layer_set_enabled(int enabled); // 0 = plain le_ui_render
int le_ui_layer_is_enabled(void);
void le_ui_layer_set_show_redraws(int show); // outline the redrawn areas
int le_ui_layer_shows_redraws(void);
le_ui_layer_stats le_ui_layer_get_stats(void);
void le_ui_layer_invalidate(void); // redraw everything next frame

static inline Color le_ui_to_color(Clay_Color c) {
  return (Color){(unsigned char)c.r, (unsigned char)c.g, (unsigned char)c.b,
                 (unsigned char)c.a};
}

static inline Clay_Color le_ui_from_color(Color c) {
  return (Clay_Color){c.r, c.g, c.b, c.a};
}

#endif // LE_UI_H
