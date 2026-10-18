#ifndef LE_RENDERER_H
#define LE_RENDERER_H

#include <stdint.h>
#include <stdlib.h>

#include <raylib.h>

#include "address.h"
#include "lpool.h"

#define LE_VIRTUAL_RESOLUTION_WIDTH 1920
#define LE_VIRTUAL_RESOLUTION_HEIGHT 1080

#define LE_RENDERABLE_MAX_ANIMATION_COUNT 16

typedef Matrix le_transformation;
typedef enum {
  LE_RENDERABLE_UNDEFINED = 0,
  LE_RENDERABLE_LINE2D,
  LE_RENDERABLE_RECTANGLE_V,
  LE_RENDERABLE_RECTANGLE_OUTLINED,
  LE_RENDERABLE_RECTANGLE_TEXTURED,
  LE_RENDERABLE_TEXT,
  LE_RENDERABLE_TEXT_EX,
  LE_RENDERABLE_BUTTON,
} le_renderable_type;

typedef struct {
  Vector2 start;
  Vector2 end;
  float thickness;
  Color color;
} le_renderable_line2d;

typedef struct {
  Vector2 position;
  Vector2 size;
  Color color_bg;
  Color color_fg;
} le_renderable_rectangle_v;

typedef struct {
  Rectangle rectangle;
  float thickness;
  Color color_inside;
  Color color_border;
} le_renderable_rectangle_outlined;

typedef struct {
  Vector2 position;
  Vector2 size;
  float rotation;
  le_texture_label texture;
} le_renderable_rectangle_textured;

typedef struct {
  Vector2 position;
  size_t font_size;
  Color color;
  char *text;
} le_renderable_text;

typedef struct {
  le_font_label font;
  Vector2 position;
  size_t font_size;
  float spacing;
  Color tint;
  char *text;
} le_renderable_text_ex;

typedef enum {
  LE_RENDERABLE_BUTTON_STATE_DEFAULT,
  LE_RENDERABLE_BUTTON_STATE_HOVERED,
  LE_RENDERABLE_BUTTON_STATE_PRESSED
} le_renderable_button_state;

typedef enum {
  LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR,
  LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE,
} le_renderable_button_render_type;

typedef struct {
  Vector2 text_relative_position;
  float font_size;
  float font_spacing;
  float border_thickness;
  Color color_border;
  Color color_current;
  Color color_default;
  Color color_hover;
  Color color_press;
  Color color_foreground;
  char *text;
  Font *font;
} le_renderable_button_render_type_color;

typedef struct {
  Color tint;
  le_texture_label texture;
} le_renderable_button_render_type_texture;

typedef struct {
  Vector2 position;
  Vector2 size;
  le_renderable_button_render_type render_type;
  void *render_data;
  le_renderable_button_state state;
} le_renderable_button;

typedef struct {
  union {
    le_renderable_line2d line2d;
    le_renderable_rectangle_v rectangle_v;
    le_renderable_rectangle_outlined rectangle_outlined;
    le_renderable_rectangle_textured rectangle_textured;
    le_renderable_text text;
    le_renderable_text_ex text_ex;
    le_renderable_button button;
  };
  le_renderable_type type;
  uint8_t flag_deleted; // only for batches
  uint8_t flag_hidden;
} le_renderable;

typedef enum {
  LE_RENDER_CONTEXT_TYPE_UNDEFINED = 0,
  LE_RENDER_CONTEXT_2D,
  LE_RENDER_CONTEXT_ALL_LINE2D,
  LE_RENDER_CONTEXT_ALL_RECTANGLE_V,
} le_render_context_type;

typedef struct {
  float x, y;
  uint8_t r, g, b, a;
} le_vertex2d;

typedef struct {
  Shader shader;
  int flag_shader_exist;
  int mvp_loc;
  unsigned int vao_id;
  unsigned int vbo_id;
  le_vertex2d *vertices;
  size_t capacity;
} le_line_renderer2d;

typedef struct {
  Shader shader;
  int flag_shader_exist;
  int mvp_loc;
  unsigned int vao_id;
  unsigned int vbo_id;
  le_vertex2d *vertices;
  size_t capacity;
} le_rect_renderer2d;

typedef struct {
  lpool pool_renderable;
  le_render_context_type type;
  union {
    le_line_renderer2d line_renderer;
    le_rect_renderer2d rect_renderer;
  };
  uint8_t flag_hidden;
  uint8_t flag_use_camera2d;
} le_render_context;

void le_render_context_init_batches(le_render_context_addr context_addr);

typedef struct {
  lpool pool_render_context;
  Camera2D camera2d;
} le_render_system;

typedef struct {
  lpool pool_render_system;
  le_resource_system_addr resource_system_addr;
  Vector2 window_size;
  Camera2D window_camera;
  size_t virtual_resolution_width;
  size_t virtual_resolution_height;
} le_render_system_list;

extern le_render_system_list le_render_manager;
void le_render_manager_reset(void);
void le_render_manager_set_resource_system(
    le_resource_system_addr resource_system_addr);
void le_render_manager_set_virtual_resolution(size_t width, size_t height);
void le_render_manager_apply_window_size(Vector2 window_size);
void le_render_manager_set_window_size(Vector2 window_size);
void le_render_manager_set_active_context(le_render_context_addr context_addr);

le_render_system_addr le_render_system_create(void);
static inline le_render_system *le_render_system_get(le_render_system_addr);
static inline le_render_system *
le_render_system_get_at(size_t render_system_addr);
void le_render_system_remove(le_render_system_addr render_system_addr);
void le_render_system_clear(le_render_system_addr render_system_addr);
void le_render_system_reset(le_render_system_addr render_system_addr);
void le_render_system_zero_init(le_render_system *render_system);
le_render_context_addr
le_render_context_create(le_render_system_addr system_addr,
                         le_render_context_type type);
static inline le_render_context *
le_render_context_get(le_render_context_addr context_addr);
void le_render_context_make_active(le_render_context_addr context_addr);
void le_render_context_make_deactive(le_render_context_addr context_addr);
void le_render_context_remove(le_render_context_addr render_context_addr);
void le_render_context_reset(le_render_context_addr render_context_addr);
void le_render_context_zero_init(le_render_context *context);

void le_renderable_reserve(le_render_context_addr context_addr, size_t count);
le_renderable_addr le_renderable_create(le_render_context_addr context_addr);
le_renderable_addr *
le_renderable_create_bulk(le_render_context_addr context_addr, size_t count);
le_renderable_addr le_renderable_create_active_context(void);
void le_renderable_remove(le_renderable_addr addr);

Vector2 le_renderable_ui_get_position(le_renderable_addr renderable_addr);
void le_renderable_ui_set_position(le_renderable_addr renderable_addr,
                                   Vector2 position);
void le_renderable_ui_move(le_renderable_addr renderable_addr,
                           Vector2 displacement);
void le_renderable_ui_set_size(le_renderable_addr renderable_addr,
                               Vector2 size);

void le_renderable_rectangle_v_set_position(
    le_renderable_rectangle_v *rectangle_v, Vector2 position);
void le_renderable_rectangle_v_move(le_renderable_rectangle_v *rectangle_v,
                                    Vector2 displacement);
void le_renderable_rectangle_v_set_size(le_renderable_rectangle_v *rectangle_v,
                                        Vector2 size);

void le_renderable_text_reset(le_renderable_text *text);
void le_renderable_text_set_position(le_renderable_text *text,
                                     Vector2 position);
void le_renderable_text_move(le_renderable_text *text, Vector2 displacement);
void le_renderable_text_set_size(le_renderable_text *text, Vector2 size);

void le_renderable_text_ex_reset(le_renderable_text_ex *text_ex);

void le_renderable_button_initialize(le_renderable_button *button);
void le_renderable_button_reset(le_renderable_button *button);
void le_renderable_button_set_position(le_renderable_button *button,
                                       Vector2 position);
void le_renderable_button_move(le_renderable_button *button,
                               Vector2 displacement);
void le_renderable_button_set_size(le_renderable_button *button, Vector2 size);
void le_renderable_button_change_state(le_renderable_addr renderable_addr,
                                       le_renderable_button_state button_state);

void le_render_system_render(le_render_system_addr system_addr);
void le_render_context_render_ptr(le_render_context *context);

void le_render_line2d(le_renderable_line2d *line2d);
void le_render_rectangle_v(le_renderable_rectangle_v *rectangle_v);
void le_render_rectangle_outlined(
    le_renderable_rectangle_outlined *rectangle_outlined);
void le_render_rectangle_textured(
    le_renderable_rectangle_textured *rectangle_textured);
void le_render_text(le_renderable_text *text);
void le_render_text_ex(le_renderable_text_ex *text_ex);
void le_render_button_color(le_renderable_button *button);
void le_render_button_texture(le_renderable_button *button);

// { STATIC INLINES
static inline le_render_system *
le_render_system_get(le_render_system_addr render_system_addr) {
  return (le_render_system *)lpool_get(&le_render_manager.pool_render_system,
                                       render_system_addr);
}

static inline le_render_system *
le_render_system_get_at(size_t render_system_index) {
  return (le_render_system *)lpool_get_at(&le_render_manager.pool_render_system,
                                          render_system_index);
}

static inline le_render_context *
le_render_context_get(le_render_context_addr context_addr) {
  le_render_system *render_system =
      le_render_system_get(context_addr.system_addr);
  if (!render_system) {
    return NULL;
  }
  return (le_render_context *)lpool_get(&render_system->pool_render_context,
                                        context_addr.context);
}

static inline le_render_context *
le_render_context_get_at(le_render_system *render_system,
                         size_t context_index) {
  return (le_render_context *)lpool_get_at(&render_system->pool_render_context,
                                           context_index);
}

static inline le_renderable *
le_renderable_get(le_renderable_addr renderable_addr) {
  le_render_context *render_context =
      le_render_context_get(renderable_addr.context_addr);
  if (!render_context) {
    return NULL;
  }
  return (le_renderable *)lpool_get(&render_context->pool_renderable,
                                    renderable_addr.renderable);
}

static inline le_renderable *
le_renderable_get_at(le_render_context *render_context, size_t index) {
  return (le_renderable *)lpool_get_at(&render_context->pool_renderable, index);
}
// } STATIC INLINES

#endif // LE_RENDERER_H
