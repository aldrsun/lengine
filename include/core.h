#ifndef LE_CORE_H
#define LE_CORE_H

#include "scene.h"
#include "address.h"

void le_initialize(int width, int height, const char* title, le_scene_addr scene_addr);
void le_run();

void le_shutdown();

#endif // LENGINE_H
