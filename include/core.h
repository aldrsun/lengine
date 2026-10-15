#ifndef LE_CORE_H
#define LE_CORE_H

#include "address.h"
#include "scene.h"

typedef struct {
  int (*function)(void *value);
  void *value;
} custom_shutdown_function;

void le_color_set_background(Color color);
void le_color_set_draw_fps(Color color);

void le_initialize(int width, int height, const char *title,
                   le_scene_addr scene_addr,
                   custom_shutdown_function *function);
void le_run(void);

void le_shutdown(void);

#endif // LE_CORE_H
