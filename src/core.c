#include "core.h"
#include "lengine.h"
#include "renderer.h"
#include "scene.h"
#include "timer.h"
#include <raylib.h>

custom_shutdown_function shutdown_function = (custom_shutdown_function) {
  .function = NULL,
  .value = NULL,
};

void le_initialize(int width, int height, const char* title, le_scene_addr scene_addr, custom_shutdown_function *function) {
  if (function) {
    shutdown_function = *function;
  }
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

    le_timer_system_update(dt);

    scene->update(scene->update_variable, dt);

    if (IsWindowResized()) {
      le_render_manager_apply_window_size((Vector2){GetScreenWidth(), GetScreenHeight()});
    }

    BeginDrawing();
    ClearBackground(LIGHTGRAY);
    le_render_system_render(scene->render_system_addr);

    BeginMode2D(le_render_manager.window_camera);
    DrawFPS(50, 50);
    EndMode2D();

    EndDrawing();
  }

  le_shutdown();
}

void le_shutdown() {
  TraceLog(LOG_DEBUG, "le_shutdown() called");
  if (shutdown_function.function) {
    int shutdown_function_error = shutdown_function.function(shutdown_function.value);
    if(shutdown_function_error) {
      TraceLog(LOG_DEBUG, "custom shutdown function returned an error: %d", shutdown_function_error);
    }
  }
  CloseWindow();
  TraceLog(LOG_DEBUG, "shutdown process finished");
}
