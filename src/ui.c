#include "ui.h"

#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <raylib.h>
#include <rlgl.h>

#include "gfx.h"
#include "lmemory.h"
#include "text.h"

static Clay_Arena arena;
static bool ready;

// le_ui_format strings, reset every frame TODO : think about this later
static char frame_text[65536];
static size_t frame_text_used;

// scratch buffer for null terminating for le_text
static char scratch[4096];

static const char *terminate(Clay_StringSlice s) {
  int n =
      s.length < (int)sizeof scratch - 1 ? s.length : (int)sizeof scratch - 1;
  memcpy(scratch, s.chars, (size_t)n);
  scratch[n] = '\0';
  return scratch;
}

static void handle_clay_error(Clay_ErrorData e) {
  TraceLog(LOG_WARNING, "CLAY: %.*s", e.errorText.length, e.errorText.chars);
}

static Clay_Dimensions measure_text(Clay_StringSlice text,
                                    Clay_TextElementConfig *config,
                                    void *user_data) {
  (void)user_data;
  const le_text_options options = {.letter_spacing = config->letterSpacing};
  float width = le_text_measure(config->fontId, config->fontSize,
                                terminate(text), &options);
  float height = config->lineHeight > 0
                     ? config->lineHeight
                     : le_text_line_height(config->fontId, config->fontSize);
  return (Clay_Dimensions){ceilf(width), height};
}

int le_ui_init(void) {
  if (ready)
    return 1;
  uint32_t size = Clay_MinMemorySize();
  arena = Clay_CreateArenaWithCapacityAndMemory(size, le_malloc(size));
  Clay_Initialize(
      arena,
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()},
      (Clay_ErrorHandler){handle_clay_error, NULL});
  Clay_SetMeasureTextFunction(measure_text, NULL);
  ready = true;
  return 1;
}

void le_ui_begin_frame(float dt) {
  frame_text_used = 0;
  if (!ready)
    return;
  Clay_SetLayoutDimensions(
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()});
  Vector2 mouse = GetMousePosition();
  Clay_SetPointerState((Clay_Vector2){mouse.x, mouse.y},
                       IsMouseButtonDown(MOUSE_BUTTON_LEFT));
  Vector2 wheel = GetMouseWheelMoveV();
  Clay_UpdateScrollContainers(true, (Clay_Vector2){wheel.x * 30, wheel.y * 30},
                              dt);
}

Clay_String le_ui_string(const char *s) {
  return (Clay_String){.length = (int32_t)strlen(s), .chars = s};
}

Clay_String le_ui_format(const char *fmt, ...) {
  char *dst = frame_text + frame_text_used;
  size_t room = sizeof frame_text - frame_text_used;
  if (room <= 1)
    return (Clay_String){.length = 0, .chars = ""};
  va_list args;
  va_start(args, fmt);
  int n = vsnprintf(dst, room, fmt, args);
  va_end(args);
  if (n < 0)
    n = 0;
  if ((size_t)n >= room)
    n = (int)room - 1;
  frame_text_used += (size_t)n + 1;
  return (Clay_String){.length = n, .chars = dst};
}

static void draw_border(Clay_BoundingBox b, Clay_BorderRenderData *c) {
  Color col = le_ui_to_color(c->color);
  Clay_CornerRadius r = c->cornerRadius;
  Clay_BorderWidth w = c->width;
  float rad = r.topLeft;

  if (r.topLeft > 0 || r.topRight > 0 || r.bottomLeft > 0 ||
      r.bottomRight > 0) {
    float thin = fminf(fminf(w.left, w.right), fminf(w.top, w.bottom));
    if (thin > 0)
      le_gfx_round_rect_lines((Rectangle){b.x, b.y, b.width, b.height}, rad,
                              thin, col);
    float inner = b.width - 2 * rad, inner_h = b.height - 2 * rad;
    if (w.top > thin)
      DrawRectangleRec((Rectangle){b.x + rad, b.y + thin, inner, w.top - thin},
                       col);
    if (w.bottom > thin)
      DrawRectangleRec((Rectangle){b.x + rad, b.y + b.height - w.bottom, inner,
                                   w.bottom - thin},
                       col);
    if (w.left > thin)
      DrawRectangleRec(
          (Rectangle){b.x + thin, b.y + rad, w.left - thin, inner_h}, col);
    if (w.right > thin)
      DrawRectangleRec((Rectangle){b.x + b.width - w.right, b.y + rad,
                                   w.right - thin, inner_h},
                       col);
    return;
  }

  if (w.left > 0)
    DrawRectangleRec((Rectangle){b.x, b.y, w.left, b.height}, col);
  if (w.right > 0)
    DrawRectangleRec(
        (Rectangle){b.x + b.width - w.right, b.y, w.right, b.height}, col);
  if (w.top > 0)
    DrawRectangleRec(
        (Rectangle){b.x + w.left, b.y, b.width - w.left - w.right, w.top}, col);
  if (w.bottom > 0)
    DrawRectangleRec((Rectangle){b.x + w.left, b.y + b.height - w.bottom,
                                 b.width - w.left - w.right, w.bottom},
                     col);
}

static void draw_command(Clay_RenderCommand *cmd,
                         le_ui_custom_draw_fn draw_custom) {
  Clay_BoundingBox b = cmd->boundingBox;
  switch (cmd->commandType) {
  case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
    Clay_RectangleRenderData *r = &cmd->renderData.rectangle;
    Rectangle rect = {b.x, b.y, b.width, b.height};
    Color col = le_ui_to_color(r->backgroundColor);
    if (r->cornerRadius.topLeft > 0)
      le_gfx_round_rect(rect, r->cornerRadius.topLeft, col, col);
    else
      DrawRectangleRec(rect, col);
  } break;

  case CLAY_RENDER_COMMAND_TYPE_BORDER:
    draw_border(b, &cmd->renderData.border);
    break;

  case CLAY_RENDER_COMMAND_TYPE_TEXT: {
    Clay_TextRenderData *t = &cmd->renderData.text;
    const le_text_options options = {.letter_spacing = t->letterSpacing};
    le_text_draw_ex(t->fontId, t->fontSize, terminate(t->stringContents),
                    (Vector2){b.x, b.y}, b.height, le_ui_to_color(t->textColor),
                    &options);
  } break;

  case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
    Texture2D *tex = (Texture2D *)cmd->renderData.image.imageData;
    if (tex)
      DrawTexturePro(
          *tex, (Rectangle){0, 0, (float)tex->width, (float)tex->height},
          (Rectangle){b.x, b.y, b.width, b.height}, (Vector2){0, 0}, 0, WHITE);
  } break;

  case CLAY_RENDER_COMMAND_TYPE_CUSTOM:
    if (draw_custom)
      draw_custom(cmd);
    break;

  default:
    break;
  }
}

static void scissor(Rectangle r) {
  BeginScissorMode((int)roundf(r.x), (int)roundf(r.y), (int)roundf(r.width),
                   (int)roundf(r.height));
}

void le_ui_render(Clay_RenderCommandArray commands,
                  le_ui_custom_draw_fn draw_custom) {
  for (int i = 0; i < commands.length; i++) {
    Clay_RenderCommand *cmd = Clay_RenderCommandArray_Get(&commands, i);
    Clay_BoundingBox b = cmd->boundingBox;
    if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_START)
      scissor((Rectangle){b.x, b.y, b.width, b.height});
    else if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_END)
      EndScissorMode();
    else
      draw_command(cmd, draw_custom);
  }
}

#define LAYER_MAX_ITEMS 8192
#define LAYER_MAX_DIRTY 16
#define LAYER_TILE 64

typedef struct layer_item {
  uint64_t hash;
  Rectangle area;
} layer_item;

static RenderTexture2D layer;
static bool layer_valid;
static bool layer_on = true, layer_show_redraws;
static layer_item items_a[LAYER_MAX_ITEMS], items_b[LAYER_MAX_ITEMS];
static layer_item *prev_items = items_a, *cur_items = items_b;
static int prev_count, cur_count;
static Rectangle cmd_area[LAYER_MAX_ITEMS];
static Rectangle dirty[LAYER_MAX_DIRTY];
static int dirty_count;
static le_ui_layer_stats stats;

// FNV-1a
static uint64_t mix(uint64_t h, const void *data, size_t n)
{
  const unsigned char *p = data;
  for (size_t i = 0; i < n; i++) {
    h ^= p[i];
    h *= 1099511628211ull;
  }
  return h;
}
static uint64_t mix_f(uint64_t h, float v) { return mix(h, &v, sizeof v); }
static uint64_t mix_color(uint64_t h, Clay_Color c) {
  return mix_f(mix_f(mix_f(mix_f(h, c.r), c.g), c.b), c.a);
}
static uint64_t mix_radius(uint64_t h, Clay_CornerRadius r) {
  return mix_f(mix_f(mix_f(mix_f(h, r.topLeft), r.topRight), r.bottomLeft),
               r.bottomRight);
}

static uint64_t hash_command(Clay_RenderCommand *c,
                             const le_ui_layer_hooks *hooks) {
  uint64_t h = 14695981039346656037ull;
  int type = c->commandType;
  h = mix(h, &type, sizeof type);
  switch (c->commandType) {
  case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
    h = mix_color(h, c->renderData.rectangle.backgroundColor);
    h = mix_radius(h, c->renderData.rectangle.cornerRadius);
    break;
  case CLAY_RENDER_COMMAND_TYPE_BORDER: {
    Clay_BorderRenderData *b = &c->renderData.border;
    uint16_t w[5] = {b->width.left, b->width.right, b->width.top,
                     b->width.bottom, b->width.betweenChildren};
    h = mix_radius(mix_color(h, b->color), b->cornerRadius);
    h = mix(h, w, sizeof w);
  } break;
  case CLAY_RENDER_COMMAND_TYPE_TEXT: {
    Clay_TextRenderData *t = &c->renderData.text;
    uint16_t f[4] = {t->fontId, t->fontSize, t->letterSpacing, t->lineHeight};
    h = mix(mix_color(h, t->textColor), f, sizeof f);
    h = mix(h, t->stringContents.chars, (size_t)t->stringContents.length);
  } break;
  case CLAY_RENDER_COMMAND_TYPE_IMAGE:
    h = mix(h, &c->renderData.image.imageData, sizeof(void *));
    h = mix_color(h, c->renderData.image.backgroundColor);
    break;
  case CLAY_RENDER_COMMAND_TYPE_CUSTOM: {
    uint64_t k = hooks->hash
                     ? hooks->hash(c)
                     : (uint64_t)(uintptr_t)c->renderData.custom.customData;
    h = mix(h, &k, sizeof k);
  } break;
  default:
    break;
  }
  return h;
}

static Rectangle intersect(Rectangle a, Rectangle b) {
  float x0 = fmaxf(a.x, b.x), y0 = fmaxf(a.y, b.y);
  float x1 = fminf(a.x + a.width, b.x + b.width),
        y1 = fminf(a.y + a.height, b.y + b.height);
  return (Rectangle){x0, y0, fmaxf(0, x1 - x0), fmaxf(0, y1 - y0)};
}

static bool overlaps(Rectangle a, Rectangle b) {
  return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
         b.y < a.y + a.height;
}

static Rectangle rect_union(Rectangle a, Rectangle b) {
  float x0 = fminf(a.x, b.x), y0 = fminf(a.y, b.y);
  float x1 = fmaxf(a.x + a.width, b.x + b.width),
        y1 = fmaxf(a.y + a.height, b.y + b.height);
  return (Rectangle){x0, y0, x1 - x0, y1 - y0};
}

static void add_dirty(Rectangle r) {
  if (r.width <= 0 || r.height <= 0)
    return;
  float x0 = floorf(r.x), y0 = floorf(r.y);
  r = (Rectangle){x0, y0, ceilf(r.x + r.width) - x0,
                  ceilf(r.y + r.height) - y0};
  for (bool merged = true; merged;) {
    merged = false;
    for (int i = 0; i < dirty_count; i++) {
      Rectangle near = {dirty[i].x - 8, dirty[i].y - 8, dirty[i].width + 16,
                        dirty[i].height + 16};
      if (!overlaps(near, r))
        continue;
      r = rect_union(r, dirty[i]);
      dirty[i] = dirty[--dirty_count];
      merged = true;
      break;
    }
  }
  if (dirty_count == LAYER_MAX_DIRTY) {
    for (int i = 0; i < dirty_count; i++)
      r = rect_union(r, dirty[i]);
    dirty_count = 0;
  }
  dirty[dirty_count++] = r;
}

static int compare_items(const void *a, const void *b) {
  uint64_t x = ((const layer_item *)a)->hash, y = ((const layer_item *)b)->hash;
  return x < y ? -1 : x > y;
}

static bool is_live(Clay_RenderCommand *cmd, const le_ui_layer_hooks *hooks) {
  return cmd->commandType == CLAY_RENDER_COMMAND_TYPE_CUSTOM &&
         hooks->is_live && hooks->is_live(cmd);
}

static void redraw_area(Clay_RenderCommandArray commands, Rectangle area,
                        const le_ui_layer_hooks *hooks) {
  Rectangle clip[16];
  int depth = 0;
  clip[0] = area;
  scissor(area);
  // glClear only touches the scissor rect
  ClearBackground(BLANK);
  for (int i = 0; i < commands.length; i++) {
    Clay_RenderCommand *cmd = Clay_RenderCommandArray_Get(&commands, i);
    Clay_BoundingBox b = cmd->boundingBox;
    if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_START) {
      if (depth < 15) {
        clip[depth + 1] =
            intersect(clip[depth], (Rectangle){b.x, b.y, b.width, b.height});
        depth++;
      }
      scissor(clip[depth]);
    } else if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_END) {
      if (depth > 0)
        depth--;
      scissor(clip[depth]);
    } else if (cmd_area[i].width > 0 && overlaps(cmd_area[i], clip[depth])) {
      draw_command(cmd, hooks->draw);
      stats.commands++;
    }
  }
  EndScissorMode();
}

void le_ui_render_layered(Clay_RenderCommandArray commands,
                          const le_ui_layer_hooks *hooks) {
  int w = GetScreenWidth(), h = GetScreenHeight();
  if (!layer_on || commands.length > LAYER_MAX_ITEMS || w <= 0 || h <= 0) {
    le_ui_render(commands, hooks->draw);
    layer_valid = false;
    stats = (le_ui_layer_stats){0};
    return;
  }
  if (layer.id == 0 || layer.texture.width != w || layer.texture.height != h) {
    if (layer.id)
      UnloadRenderTexture(layer);
    layer = LoadRenderTexture(w, h);
    layer_valid = false;
  }
  Rectangle screen = {0, 0, (float)w, (float)h};

  Rectangle clip[16];
  int depth = 0;
  clip[0] = screen;
  cur_count = 0;
  for (int i = 0; i < commands.length; i++) {
    Clay_RenderCommand *cmd = Clay_RenderCommandArray_Get(&commands, i);
    Clay_BoundingBox b = cmd->boundingBox;
    Rectangle box = {b.x, b.y, b.width, b.height};
    cmd_area[i] = (Rectangle){0};
    if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_START) {
      if (depth < 15) {
        clip[depth + 1] = intersect(clip[depth], box);
        depth++;
      }
      continue;
    }
    if (cmd->commandType == CLAY_RENDER_COMMAND_TYPE_SCISSOR_END) {
      if (depth > 0)
        depth--;
      continue;
    }
    if (is_live(cmd, hooks))
      continue;

    float m = cmd->commandType == CLAY_RENDER_COMMAND_TYPE_CUSTOM
                  ? (hooks->overflow ? hooks->overflow(cmd) : 32)
              : cmd->commandType == CLAY_RENDER_COMMAND_TYPE_TEXT ? 3
                                                                  : 1;
    Rectangle area =
        intersect((Rectangle){box.x - m, box.y - m, box.width + 2 * m,
                              box.height + 2 * m},
                  clip[depth]);
    if (area.width <= 0 || area.height <= 0)
      continue;
    cmd_area[i] = area;
    uint64_t hash = hash_command(cmd, hooks);
    hash = mix_f(mix_f(mix_f(mix_f(hash, area.x), area.y), area.width),
                 area.height); /* moved or clipped = changed */
    cur_items[cur_count++] = (layer_item){hash, area};
  }

  dirty_count = 0;
  qsort(cur_items, (size_t)cur_count, sizeof *cur_items, compare_items);
  if (!layer_valid) {
    add_dirty(screen);
  } else {
    int i = 0, j = 0;
    while (i < prev_count || j < cur_count) {
      if (j == cur_count ||
          (i < prev_count && prev_items[i].hash < cur_items[j].hash))
        add_dirty(prev_items[i++].area); /* gone */
      else if (i == prev_count || cur_items[j].hash < prev_items[i].hash)
        add_dirty(cur_items[j++].area); /* new  */
      else {
        i++;
        j++;
      }
    }
  }
  layer_item *t = prev_items;
  prev_items = cur_items;
  cur_items = t;
  prev_count = cur_count;

  stats = (le_ui_layer_stats){.rects = dirty_count};
  if (dirty_count > 0) {
    BeginTextureMode(layer);
    le_gfx_begin_layer();
    for (int i = 0; i < dirty_count; i++) {
      Rectangle d = intersect(dirty[i], screen);
      stats.redrawn += d.width * d.height;
      redraw_area(commands, d, hooks);
    }
    le_gfx_end_layer();
    EndTextureMode();
    stats.redrawn /= (float)w * (float)h;
    layer_valid = true;
  }

  for (int i = 0; i < commands.length; i++) {
    Clay_RenderCommand *cmd = Clay_RenderCommandArray_Get(&commands, i);
    if (is_live(cmd, hooks))
      draw_command(cmd, hooks->draw);
  }

  int tw = (w + LAYER_TILE - 1) / LAYER_TILE,
      th = (h + LAYER_TILE - 1) / LAYER_TILE;
  static unsigned char tiles[256 * 256];
  if (tw > 256 || th > 256) {
    tw = th = 1;
    tiles[0] = 1;
  } else {
    memset(tiles, 0, (size_t)tw * th);
    for (int i = 0; i < prev_count; i++) {
      Rectangle a = prev_items[i].area;
      int x0 = (int)(a.x / LAYER_TILE), y0 = (int)(a.y / LAYER_TILE);
      int x1 = (int)((a.x + a.width - 1) / LAYER_TILE),
          y1 = (int)((a.y + a.height - 1) / LAYER_TILE);
      for (int y = y0; y <= y1 && y < th; y++)
        for (int x = x0; x <= x1 && x < tw; x++)
          tiles[y * tw + x] = 1;
    }
  }
  float iw = 1.0f / w, ih = 1.0f / h,
        tile = tw == 1 && th == 1 ? fmaxf(w, h) : LAYER_TILE;
  BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
  rlSetTexture(layer.texture.id);
  rlBegin(RL_QUADS);
  rlColor4ub(255, 255, 255, 255);
  for (int y = 0; y < th; y++)
    for (int x = 0; x < tw; x++) {
      if (!tiles[y * tw + x])
        continue;
      int x0 = x;
      while (x + 1 < tw && tiles[y * tw + x + 1])
        x++;
      float px0 = x0 * tile, px1 = fminf((x + 1) * tile, (float)w);
      float py0 = y * tile, py1 = fminf((y + 1) * tile, (float)h);
      rlTexCoord2f(px0 * iw, 1 - py0 * ih);
      rlVertex2f(px0, py0);
      rlTexCoord2f(px0 * iw, 1 - py1 * ih);
      rlVertex2f(px0, py1);
      rlTexCoord2f(px1 * iw, 1 - py1 * ih);
      rlVertex2f(px1, py1);
      rlTexCoord2f(px1 * iw, 1 - py0 * ih);
      rlVertex2f(px1, py0);
    }
  rlEnd();
  rlSetTexture(0);
  EndBlendMode();

  if (layer_show_redraws)
    for (int i = 0; i < dirty_count; i++)
      DrawRectangleLinesEx(dirty[i], 2, (Color){255, 40, 200, 255});
}

void le_ui_layer_set_enabled(int enabled) {
  if ((enabled != 0) != layer_on) {
    layer_on = enabled != 0;
    layer_valid = false;
  }
}
int le_ui_layer_is_enabled(void) { return layer_on; }
void le_ui_layer_set_show_redraws(int show) { layer_show_redraws = show != 0; }
int le_ui_layer_shows_redraws(void) { return layer_show_redraws; }
le_ui_layer_stats le_ui_layer_get_stats(void) { return stats; }
void le_ui_layer_invalidate(void) { layer_valid = false; }

static void layer_shutdown(void) {
  if (layer.id)
    UnloadRenderTexture(layer);
  layer = (RenderTexture2D){0};
  layer_valid = false;
}

void le_ui_shutdown(void) {
  if (!ready)
    return;
  layer_shutdown();
  free(arena.memory);
  arena = (Clay_Arena){0};
  ready = false;
}
