#include "core.h"

#include <raylib.h>

#include "animation.h"
#include "event.h"
#include "gfx.h"
#include "keyboard.h"
#include "mouse.h"
#include "renderer.h"
#include "scene.h"
#include "text.h"
#include "sound.h"
#include "timer.h"
#include "ui.h"

static Color le_background_color = LIGHTGRAY;
static int le_show_fps = 0;
static Color le_draw_fps_color = GREEN;
void le_color_set_background(Color color) { le_background_color = color; }
void le_color_set_draw_fps(Color color) { le_draw_fps_color = color; }

custom_shutdown_function shutdown_function = (custom_shutdown_function){
    .function = NULL,
    .value = NULL,
};

void le_initialize(int width, int height, const char *title,
                   le_scene_addr scene_addr,
                   custom_shutdown_function *function) {
  if (function) {
    shutdown_function = *function;
  }
  le_scene_make_active(scene_addr);
  le_scene_manager.flag_scene_changed = 0;
  InitWindow(width, height, title);
  le_gfx_init();
  le_text_init();
  le_ui_init();
  le_sound_init();
  le_render_manager_apply_window_size(
      (Vector2){GetScreenWidth(), GetScreenHeight()});
}

static inline void le_draw_fps(void) {
  if (!le_show_fps)
    return;
  le_text_draw(0, 18, TextFormat("%d FPS", GetFPS()), (Vector2){12, 10},
               le_draw_fps_color);
}

void le_run(void) {
  while (1) {
    float dt = GetFrameTime();
    le_scene *scene = le_scene_get_active();
    le_mouse_events_dispatch();
    le_keyboard_events_dispatch();
    le_ui_begin_frame(dt);
    le_animation_system_update_animations(scene->animation_system_addr, dt);
    le_event_system_events_handle(scene->event_system_addr);
    if (WindowShouldClose()) {
      break;
    }
    if (le_scene_manager.flag_scene_changed) {
      le_scene_manager.flag_scene_changed = 0;
      continue;
    }
    le_timer_system_update(scene->timer_system_addr, dt);

    scene->update(scene->update_variable, dt);

    if (IsWindowResized()) {
      le_data event_data;
      event_data.window_resize =
          (le_data_window_resize){GetScreenWidth(), GetScreenHeight()};
      le_event_dispatch(
          (le_event_channel_addr){.system_index = scene->event_system_addr,
                                  LE_EVENT_WINDOW_RESIZE},
          &event_data);
      le_render_manager_apply_window_size(
          (Vector2){GetScreenWidth(), GetScreenHeight()});
    }

    BeginDrawing();
    le_gfx_begin_frame();
    ClearBackground(le_background_color);
    le_render_system_render(scene->render_system_addr);

    BeginMode2D(le_render_manager.window_camera);
    le_draw_fps();
    le_gfx_end_frame();
    EndMode2D();

    EndDrawing();
  }

  le_shutdown();
}

void le_shutdown(void) {
  TraceLog(LOG_DEBUG, "le_shutdown() called");
  if (shutdown_function.function) {
    int shutdown_function_error =
        shutdown_function.function(shutdown_function.value);
    if (shutdown_function_error) {
      TraceLog(LOG_DEBUG, "custom shutdown function returned an error: %d",
               shutdown_function_error);
    }
  }
  le_sound_shutdown();
  le_ui_shutdown();
  le_text_shutdown();
  le_gfx_shutdown();
  CloseWindow();
  TraceLog(LOG_DEBUG, "shutdown process finished");
}
