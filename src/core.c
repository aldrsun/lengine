#include "core.h"
#include "lengine.h"
#include "scene.h"
#include <raylib.h>

void le_initialize(int width, int height, const char* title, le_scene_addr scene_addr) {
  le_scene_make_active(scene_addr);
  InitWindow(width, height, title);
}

void le_run() {
  le_scene *scene = le_scene_get_active();

  while(1) {
    float dt = GetFrameTime();

    le_ui_system_apply_element_remove(scene->ui_system_addr);
    le_event_update();
    le_mouse_events_dispatch();
    le_keyboard_events_dispacth();
    le_event_system_events_handle(scene->event_system_addr);
    le_animation_system_update_animations(scene->animation_system_addr, dt);
    if (WindowShouldClose()) {
      break;
    }

    scene->update(dt);

    BeginDrawing();
    ClearBackground(LIGHTGRAY);
    le_render_system_render(scene->render_system_addr);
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
