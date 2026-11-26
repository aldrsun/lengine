#ifndef LE_CORE_H
#define LE_CORE_H

#include <raylib.h>

#include "address.h"

typedef struct {
  int (*function)(void *value);
  void *value;
} le_custom_shutdown_function;

typedef struct {
  float update_ms;
  float draw_ms;
  float present_ms;
  float frame_ms;
} le_frame_stats;

void le_color_set_background(Color color);
void le_color_set_draw_fps(Color color);
void le_set_show_fps(int show);

void le_initialize(int width, int height, const char *title,
                   le_scene_addr scene_addr,
                   le_custom_shutdown_function *function);

int le_run_frame(void);
void le_run(void);
void le_quit(void);

le_frame_stats le_get_frame_stats(void);

void le_shutdown(void);

#endif // LE_CORE_H
