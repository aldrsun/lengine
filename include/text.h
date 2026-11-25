#ifndef LE_TEXT_H
#define LE_TEXT_H

// Text rendering with FreeType + HarfBuzz

#include <stdint.h>

#include <raylib.h>

#include "address.h"

typedef struct {
  const char *features; // OpenType features separated by comma
  float letter_spacing;
  uint8_t flag_no_shaping;
  uint8_t flag_debug; // draw box around glyphs
} le_text_options;

int le_text_init(void);
void le_text_shutdown(void);

int le_text_font_register(le_font_label label, const char *path,
                          int face_index);
int le_text_font_is_registered(le_font_label label);

float le_text_draw(le_font_label font, int size, const char *utf8,
                   Vector2 top_left, Color color);
float le_text_draw_ex(le_font_label font, int size, const char *utf8,
                      Vector2 top_left, float box_height, Color color,
                      const le_text_options *options);

float le_text_measure(le_font_label font, int size, const char *utf8,
                      const le_text_options *options /*NULLABLE*/);

float le_text_line_height(le_font_label font, int size);
float le_text_ascender(le_font_label font, int size);
float le_text_descender(le_font_label font, int size);

#endif // LE_TEXT_H
