#ifndef LENGINE_H
#define LENGINE_H

#include "address.h"

void le_initialize(int width, int height, const char* title, le_render_system_addr render_system_addr, le_event_system_addr event_system_addr, le_animation_system_addr animation_system_addr, le_ui_system_addr ui_system_addr);

void le_run();

void le_shutdown();

#endif // LENGINE_H
