#include "text.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <raylib.h>
#include <rlgl.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb-ft.h>
#include <hb.h>

#include "lmemory.h"

typedef struct le_text_font le_text_font;

#define ATLAS_SIZE_FOR(px) ((px) <= 24 ? 512 : 1024)
#define ATLAS_PAD 1
#define MAX_FEATURES 16

typedef struct cached_glyph {
  bool loaded;
  bool in_atlas; // has visible pixels
  Rectangle src; // bitmap location in atlas
  int bearing_x; // bitmap's left edge, relative to the pen
  int bearing_y; // bitmap's top edge, ABOVE the baseline
  float advance; // FreeType's advance width
} cached_glyph;

struct le_text_font {
  FT_Face face;
  hb_font_t *hb;
  int pixel_size;

  cached_glyph *glyphs;
  int glyph_count;

  // uses shelf packing
  Texture2D atlas;
  int atlas_size;
  int shelf_x, shelf_y, shelf_height;
};

typedef struct shaped_glyph {
  unsigned int id; // glyph id inside the font
  float pen_x;     // pen position before this
  float x, y;      // where to draw, pen + offset (y points UP)
  float advance;   // how much advances afterwards
} shaped_glyph;

typedef struct shaped_run {
  shaped_glyph *glyphs;
  int count;
  float width;
} shaped_run;

static float font_ascender(const le_text_font *font) {
  return font->face->size->metrics.ascender / 64.0f;
}
static float font_descender(const le_text_font *font) {
  return font->face->size->metrics.descender / 64.0f;
}

static le_text_font *font_load(FT_Library ft, const char *path, int face_index,
                               int pixel_size) {
  FT_Face face;
  if (FT_New_Face(ft, path, face_index, &face) != 0) {
    TraceLog(LOG_WARNING, "TEXT: could not open '%s' (face %d)", path,
             face_index);
    return NULL;
  }

  FT_Set_Pixel_Sizes(face, 0, (FT_UInt)pixel_size);

  le_text_font *font = le_calloc(1, sizeof *font);
  font->face = face;
  font->pixel_size = pixel_size;

  font->hb = hb_ft_font_create_referenced(face);

  hb_ft_font_set_load_flags(font->hb, FT_LOAD_NO_HINTING);

  font->glyph_count = (int)face->num_glyphs;
  font->glyphs = (cached_glyph*)le_calloc((size_t)font->glyph_count, sizeof(cached_glyph));

  font->atlas_size = ATLAS_SIZE_FOR(pixel_size);
  Image blank = GenImageColor(font->atlas_size, font->atlas_size, BLANK);
  font->atlas = LoadTextureFromImage(blank);
  UnloadImage(blank);
  font->shelf_x = font->shelf_y = ATLAS_PAD;

  TraceLog(LOG_INFO, "TEXT: loaded %s %s, %d glyphs, %dpx", face->family_name,
           face->style_name, font->glyph_count, pixel_size);
  return font;
}

static void forget_font(le_text_font *font);

static void font_unload(le_text_font *font) {
  if (!font)
    return;
  forget_font(font);
  UnloadTexture(font->atlas);
  hb_font_destroy(font->hb);
  FT_Done_Face(font->face);
  free(font->glyphs);
  free(font);
}

static cached_glyph *get_glyph(le_text_font *font, unsigned int id) {
  if ((int)id >= font->glyph_count)
    id = 0;
  cached_glyph *g = &font->glyphs[id];
  if (g->loaded)
    return g;
  g->loaded = true;

  if (FT_Load_Glyph(font->face, id, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT) != 0)
    return g;

  FT_GlyphSlot slot = font->face->glyph;
  FT_Bitmap *bmp = &slot->bitmap;
  g->advance = slot->advance.x / 64.0f;
  g->bearing_x = slot->bitmap_left;
  g->bearing_y = slot->bitmap_top;

  int w = (int)bmp->width, h = (int)bmp->rows;
  if (w == 0 || h == 0)
    return g;

  if (font->shelf_x + w + ATLAS_PAD > font->atlas_size) {
    font->shelf_x = ATLAS_PAD;
    font->shelf_y += font->shelf_height + ATLAS_PAD;
    font->shelf_height = 0;
  }
  if (font->shelf_y + h + ATLAS_PAD > font->atlas_size) {
    TraceLog(LOG_WARNING, "TEXT: atlas full, glyph %u skipped", id);
    return g;
  }

  Color *pixels = (Color*)le_malloc((size_t)w * h * sizeof(Color));
  for (int y = 0; y < h; y++) {
    const unsigned char *row = bmp->buffer + y * bmp->pitch;
    for (int x = 0; x < w; x++) {
      unsigned char a;
      if (bmp->pixel_mode == FT_PIXEL_MODE_MONO)
        a = (row[x >> 3] & (0x80 >> (x & 7))) ? 255 : 0;
      else
        a = row[x];
      pixels[y * w + x] = (Color){255, 255, 255, a};
    }
  }

  g->src = (Rectangle){(float)font->shelf_x, (float)font->shelf_y, (float)w,
                       (float)h};
  UpdateTextureRec(font->atlas, g->src,
                   pixels);
  free(pixels);
  g->in_atlas = true;

  font->shelf_x += w + ATLAS_PAD;
  if (h > font->shelf_height)
    font->shelf_height = h;
  return g;
}

static int parse_features(const char *list, hb_feature_t *out, int max) {
  if (!list)
    return 0;
  char buf[256];
  snprintf(buf, sizeof buf, "%s", list);
  int n = 0;
  for (char *tok = strtok(buf, ", "); tok && n < max; tok = strtok(NULL, ", "))
    if (hb_feature_from_string(tok, -1, &out[n]))
      n++;
  return n;
}

static shaped_run shape_harfbuzz(le_text_font *font, const char *utf8,
                                 const char *features) {
  hb_buffer_t *buf = hb_buffer_create();
  hb_buffer_add_utf8(buf, utf8, -1, 0, -1);

  hb_buffer_guess_segment_properties(buf);

  hb_feature_t feats[MAX_FEATURES];
  int nfeats = parse_features(features, feats, MAX_FEATURES);
  hb_shape(font->hb, buf, feats, (unsigned int)nfeats);

  unsigned int len;
  hb_glyph_info_t *info = hb_buffer_get_glyph_infos(buf, &len);
  hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(buf, &len);

  shaped_run run = {
    .glyphs = (shaped_glyph*)le_malloc((len ? len : 1) * sizeof(shaped_glyph)),
    .count = (int)len,
    .width = 0,
  };

  float pen_x = 0, pen_y = 0;
  for (unsigned int i = 0; i < len; i++) {
    shaped_glyph *g = &run.glyphs[i];
    g->id = info[i].codepoint;
    g->pen_x = pen_x;
    g->x = pen_x + pos[i].x_offset / 64.0f;
    g->y = pen_y + pos[i].y_offset / 64.0f;
    g->advance = pos[i].x_advance / 64.0f;
    pen_x += pos[i].x_advance / 64.0f;
    pen_y += pos[i].y_advance / 64.0f;
  }
  run.width = pen_x;
  hb_buffer_destroy(buf);
  return run;
}

static shaped_run shape_naive(le_text_font *font, const char *utf8) {
  shaped_run run = {
    .glyphs = le_malloc((strlen(utf8) + 1) * sizeof(shaped_glyph)),
    .count = 0,
    .width = 0,
  };
  float pen_x = 0;
  for (int i = 0; utf8[i] != '\0';) {
    int size;
    int codepoint =
        GetCodepointNext(utf8 + i, &size);
    i += size;

    unsigned int id = FT_Get_Char_Index(font->face, (FT_ULong)codepoint);
    cached_glyph *cg = get_glyph(font, id);

    shaped_glyph *g = &run.glyphs[run.count++];
    *g = (shaped_glyph){id, pen_x, pen_x, 0, cg->advance};
    pen_x += cg->advance;
  }
  run.width = pen_x;
  return run;
}

static shaped_run shape(le_text_font *font, const char *utf8,
                        const le_text_options *opt) {
  le_text_options none = {0};
  if (!opt)
    opt = &none;
  shaped_run run = opt->flag_no_shaping
                       ? shape_naive(font, utf8)
                       : shape_harfbuzz(font, utf8, opt->features);

  if (opt->letter_spacing != 0 && run.count > 0) {
    for (int i = 0; i < run.count; i++) {
      run.glyphs[i].pen_x += i * opt->letter_spacing;
      run.glyphs[i].x += i * opt->letter_spacing;
      run.glyphs[i].advance += opt->letter_spacing;
    }
    run.width += (run.count - 1) * opt->letter_spacing;
  }
  return run;
}

#define CACHE_SIZE 1024
#define CACHE_WAYS 8

// TODO: longer texts shaped each frame. Think about this caching mechanism again...
#define CACHE_MAX_TEXT 256

typedef struct cache_entry {
  uint64_t hash; // 0 = empty slot
  le_text_font *font;
  float letter_spacing;
  bool no_shaping;
  uint64_t features_hash;
  int length;
  char text[CACHE_MAX_TEXT];
  shaped_run run;
  uint32_t last_use;
} cache_entry;

static cache_entry *cache;
static uint32_t cache_clock;

// FNV-1a
static uint64_t hash(uint64_t h, const void *data, size_t n) {
  const unsigned char *p = data;
  for (size_t i = 0; i < n; i++) {
    h ^= p[i];
    h *= 1099511628211ull;
  }
  return h;
}

static const shaped_run *shape_cached(le_text_font *font, const char *utf8,
                                      const le_text_options *opt,
                                      shaped_run *uncached) {
  le_text_options none = {0};
  if (!opt)
    opt = &none;
  size_t len = strlen(utf8);
  if (len >= CACHE_MAX_TEXT) {
    *uncached = shape(font, utf8, opt);
    return uncached;
  }
  if (!cache)
    cache = (cache_entry*)le_calloc(CACHE_SIZE, sizeof *cache);

  uint64_t fh = opt->features ? hash(14695981039346656037ull, opt->features,
                                     strlen(opt->features))
                              : 0;
  uint64_t h = 14695981039346656037ull;
  h = hash(h, &font, sizeof font);
  h = hash(h, &opt->letter_spacing, sizeof opt->letter_spacing);
  h = hash(h, &opt->flag_no_shaping, sizeof opt->flag_no_shaping);
  h = hash(h, &fh, sizeof fh);
  h = hash(h, utf8, len);
  if (h == 0)
    h = 1;

  cache_entry *victim = NULL;
  for (int i = 0; i < CACHE_WAYS; i++) {
    cache_entry *e = &cache[(h + (uint64_t)i) & (CACHE_SIZE - 1)];
    if (e->hash == h && e->font == font && e->length == (int)len &&
        e->letter_spacing == opt->letter_spacing &&
        e->no_shaping == opt->flag_no_shaping && e->features_hash == fh &&
        memcmp(e->text, utf8, len) == 0) {
      e->last_use = ++cache_clock;
      return &e->run;
    }
    if (!victim ||
        (victim->hash != 0 && (e->hash == 0 || e->last_use < victim->last_use)))
      victim = e;
  }

  // miss. shape it and keep the result in the oldest slot
  free(victim->run.glyphs);
  victim->hash = h;
  victim->font = font;
  victim->letter_spacing = opt->letter_spacing;
  victim->no_shaping = opt->flag_no_shaping;
  victim->features_hash = fh;
  victim->length = (int)len;
  memcpy(victim->text, utf8, len);
  victim->run = shape(font, utf8, opt);
  victim->last_use = ++cache_clock;
  return &victim->run;
}

static void forget_font(le_text_font *font) {
  if (!cache)
    return;
  for (int i = 0; i < CACHE_SIZE; i++)
    if (cache[i].hash && cache[i].font == font) {
      free(cache[i].run.glyphs);
      memset(&cache[i], 0, sizeof cache[i]);
    }
}

static float draw_debug(le_text_font *font, const shaped_run *run,
                        Vector2 baseline, Color tint) {
  DrawLineV((Vector2){baseline.x, baseline.y},
            (Vector2){baseline.x + run->width, baseline.y}, Fade(RED, 0.7f));
  for (int i = 0; i < run->count; i++) {
    const shaped_glyph *g = &run->glyphs[i];
    cached_glyph *cg = get_glyph(font, g->id);
    float top = baseline.y - font_ascender(font);
    Color c = (i % 2) ? Fade(SKYBLUE, 0.15f) : Fade(GOLD, 0.15f);
    DrawRectangleRec((Rectangle){baseline.x + g->pen_x, top, g->advance,
                                 font_ascender(font) - font_descender(font)},
                     c);
    if (!cg->in_atlas)
      continue;
    Vector2 p = {roundf(baseline.x + g->x + cg->bearing_x),
                 roundf(baseline.y - g->y - cg->bearing_y)};
    DrawTextureRec(font->atlas, cg->src, p, tint);
  }
  return run->width;
}

static float font_draw(le_text_font *font, const char *utf8, Vector2 baseline,
                       Color tint, const le_text_options *opt) {
  if (!font || !utf8)
    return 0;
  shaped_run own = {0};
  const shaped_run *run = shape_cached(font, utf8, opt, &own);
  float width = run->width;

  if (opt && opt->flag_debug) {
    draw_debug(font, run, baseline, tint);
  } else {
    for (int i = 0; i < run->count; i++)
      get_glyph(font, run->glyphs[i].id); // may upload new glyphs

    float inv = 1.0f / (float)font->atlas_size;
    rlSetTexture(font->atlas.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int i = 0; i < run->count; i++) {
      const shaped_glyph *g = &run->glyphs[i];
      cached_glyph *cg = get_glyph(font, g->id);
      if (!cg->in_atlas)
        continue;
      float x = roundf(baseline.x + g->x + cg->bearing_x);
      float y = roundf(baseline.y - g->y - cg->bearing_y);
      float w = cg->src.width, h = cg->src.height;
      float u0 = cg->src.x * inv, v0 = cg->src.y * inv,
            u1 = (cg->src.x + w) * inv, v1 = (cg->src.y + h) * inv;
      rlTexCoord2f(u0, v0);
      rlVertex2f(x, y);
      rlTexCoord2f(u0, v1);
      rlVertex2f(x, y + h);
      rlTexCoord2f(u1, v1);
      rlVertex2f(x + w, y + h);
      rlTexCoord2f(u1, v0);
      rlVertex2f(x + w, y);
    }
    rlEnd();
    rlSetTexture(0);
  }
  free(own.glyphs);
  return width;
}

static float font_measure(le_text_font *font, const char *utf8,
                          const le_text_options *opt) {
  if (!font || !utf8)
    return 0;
  shaped_run own = {0};
  float w = shape_cached(font, utf8, opt, &own)->width;
  free(own.glyphs);
  return w;
}

#define MIN_PIXEL_SIZE 4
#define MAX_PIXEL_SIZE 512

typedef struct {
  char *path;
  int face_index;
  uint8_t flag_registered;
  uint8_t flag_warned; // not registered logged once
} font_file;

typedef struct {
  le_font_label label;
  int size;
  le_text_font *font; // NULL means loading failed so not try every frame
} sized_font;

static FT_Library ft;
static bool ft_ready;
static font_file *files;
static size_t file_capacity;
static sized_font *sized;
static size_t sized_count, sized_capacity;

static void unload_sized_fonts_of(le_font_label label) {
  size_t w = 0;
  for (size_t i = 0; i < sized_count; i++) {
    if (sized[i].label == label) {
      font_unload(sized[i].font);
      continue;
    }
    sized[w++] = sized[i];
  }
  sized_count = w;
}

static le_text_font *get_font(le_font_label label, int size) {
  if (!ft_ready)
    return NULL;
  if (label >= file_capacity || !files[label].flag_registered) {
    if (label < file_capacity && !files[label].flag_warned) {
      files[label].flag_warned = 1;
      TraceLog(LOG_WARNING, "TEXT: font %zu is not registered", label);
    }
    if (label == 0 || file_capacity == 0 || !files[0].flag_registered)
      return NULL;
    label = 0;
  }
  if (size < MIN_PIXEL_SIZE)
    size = MIN_PIXEL_SIZE;
  if (size > MAX_PIXEL_SIZE)
    size = MAX_PIXEL_SIZE;

  for (size_t i = 0; i < sized_count; i++)
    if (sized[i].label == label && sized[i].size == size)
      return sized[i].font;

  if (sized_count == sized_capacity) {
    sized_capacity = sized_capacity ? sized_capacity * 2 : 16;
    sized = le_realloc(sized, sizeof *sized * sized_capacity);
  }
  le_text_font *font =
      font_load(ft, files[label].path, files[label].face_index, size);
  sized[sized_count++] = (sized_font){label, size, font};
  return font;
}

int le_text_init(void) {
  if (ft_ready)
    return 1;
  if (FT_Init_FreeType(&ft) != 0) {
    TraceLog(LOG_ERROR, "TEXT: FreeType could not be initialised");
    return 0;
  }
  ft_ready = true;
  return 1;
}

void le_text_shutdown(void) {
  for (size_t i = 0; i < sized_count; i++)
    font_unload(sized[i].font);
  free(sized);
  sized = NULL;
  sized_count = sized_capacity = 0;
  for (size_t i = 0; i < file_capacity; i++)
    free(files[i].path);
  free(files);
  files = NULL;
  file_capacity = 0;
  free(cache);
  cache = NULL;
  if (ft_ready)
    FT_Done_FreeType(ft);
  ft_ready = false;
}

int le_text_font_register(le_font_label label, const char *path,
                          int face_index) {
  if (!ft_ready) {
    TraceLog(LOG_ERROR, "TEXT: le_text_font_register before le_text_init");
    return 0;
  }

  FT_Face face;
  if (FT_New_Face(ft, path, face_index, &face) != 0) {
    TraceLog(LOG_ERROR, "TEXT: could not open font '%s' (face %d)", path,
             face_index);
    return 0;
  }
  FT_Done_Face(face);

  if (label >= file_capacity) {
    size_t capacity = file_capacity ? file_capacity : 8;
    while (capacity <= label)
      capacity *= 2;
    files = le_realloc(files, sizeof *files * capacity);
    memset(files + file_capacity, 0,
           sizeof *files * (capacity - file_capacity));
    file_capacity = capacity;
  }
  if (files[label].flag_registered) {
    unload_sized_fonts_of(label);
    free(files[label].path);
  }
  size_t length = strlen(path);
  char *copy = le_malloc(length + 1);
  memcpy(copy, path, length + 1);
  files[label] = (font_file){
      .path = copy,
      .face_index = face_index,
      .flag_registered = 1,
  };
  return 1;
}

int le_text_font_is_registered(le_font_label label) {
  return label < file_capacity && files[label].flag_registered;
}

float le_text_draw(le_font_label font, int size, const char *utf8,
                   Vector2 top_left, Color color) {
  return le_text_draw_ex(font, size, utf8, top_left, 0, color, NULL);
}

float le_text_draw_ex(le_font_label font, int size, const char *utf8,
                      Vector2 top_left, float box_height, Color color,
                      const le_text_options *options) {
  le_text_font *f = get_font(font, size);
  if (!f || !utf8)
    return 0;

  const float content = font_ascender(f) - font_descender(f);
  const float box = box_height > 0 ? box_height : ceilf(content);
  const float baseline =
      roundf(top_left.y + (box - content) * 0.5f + font_ascender(f));
  return font_draw(f, utf8, (Vector2){roundf(top_left.x), baseline}, color,
                   options);
}

float le_text_measure(le_font_label font, int size, const char *utf8,
                      const le_text_options *options) {
  le_text_font *f = get_font(font, size);
  return f ? font_measure(f, utf8, options) : 0;
}

float le_text_line_height(le_font_label font, int size) {
  le_text_font *f = get_font(font, size);
  return f ? ceilf(font_ascender(f) - font_descender(f)) : (float)size;
}

float le_text_ascender(le_font_label font, int size) {
  le_text_font *f = get_font(font, size);
  return f ? font_ascender(f) : (float)size;
}

float le_text_descender(le_font_label font, int size) {
  le_text_font *f = get_font(font, size);
  return f ? font_descender(f) : 0;
}
