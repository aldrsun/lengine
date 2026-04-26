#include "lengine.h"
#include "animation.h"
#include "event.h"
#include "keyboard.h"
#include "mouse.h"
#include "renderer.h"
#include "scene.h"
#include "ui.h"

#include <raylib.h>

le_event_system_addr active_event_system_addr;
le_render_system_addr active_render_system_addr;
le_animation_system_addr active_animation_system_addr;
le_ui_system_addr active_ui_system_addr;

void le_initialize(int width, int height, const char* title, le_render_system_addr render_system_addr, le_event_system_addr event_system_addr, le_animation_system_addr animation_system_addr, le_ui_system_addr ui_system_addr) {
  active_render_system_addr = render_system_addr;
  active_event_system_addr = event_system_addr;
  active_animation_system_addr = animation_system_addr;
  active_ui_system_addr = ui_system_addr;
  le_mouse_events_set_system(event_system_addr);
  le_ui_listeners_register(event_system_addr);
  le_keyboard_events_set_system(event_system_addr);
  InitWindow(width, height, title);
}

void le_run() {
  le_scene *active_scene = le_scene_get_active();

  while(1) {
    float dt = GetFrameTime();

    le_ui_system_apply_element_remove(active_ui_system_addr);
    le_event_update();
    le_mouse_events_dispatch();
    le_keyboard_events_dispacth();
    le_event_system_events_handle(active_event_system_addr);
    le_animation_system_update_animations(active_animation_system_addr, dt);
    if (WindowShouldClose()) {
      break;
    }

    active_scene->update(dt);

    BeginDrawing();
    ClearBackground(LIGHTGRAY);
    le_render_system_render(active_render_system_addr);
    DrawFPS(50, 100);
    EndDrawing();
  }

  le_shutdown();
}

void le_shutdown() {
  TraceLog(LOG_DEBUG, "le_shutdown() called");
  CloseWindow();
  TraceLog(LOG_DEBUG, "shutdown process finished");
}
