#include "core.h"

#include <raylib.h>
#include <rlgl.h>

#include "animation.h"
#include "event.h"
#include "gfx.h"
#include "keyboard.h"
#include "mouse.h"
#include "renderer.h"
#include "scene.h"
#include "sound.h"
#include "text.h"
#include "timer.h"
#include "ui.h"

Color le_background_color = LIGHTGRAY;
Color le_draw_fps_color = GREEN;
static int le_show_fps = 0;
static int le_quit_requested = 0;
static le_frame_stats le_last_frame_stats;

void le_color_set_background(Color color) { le_background_color = color; }
void le_color_set_draw_fps(Color color) { le_draw_fps_color = color; }
void le_set_show_fps(int show) { le_show_fps = show; }

le_custom_shutdown_function le_shutdown_function = (le_custom_shutdown_function){
    .function = NULL,
    .value = NULL,
};

void le_initialize(int width, int height, const char *title,
                   le_scene_addr scene_addr,
                   le_custom_shutdown_function *function) {
  if (function) {
    le_shutdown_function = *function;
  }
  InitWindow(width, height, title);
  rlDisableBackfaceCulling(); // le_gfx draws triangles in any winding
  le_gfx_init();
  le_text_init();
  le_ui_init();
  le_sound_init();
  le_render_manager_apply_window_size(
      (Vector2){GetScreenWidth(), GetScreenHeight()});
  le_scene_make_active(scene_addr);
  le_scene_manager.flag_scene_changed = 0;
}

static void le_draw_fps(void) {
  if (!le_show_fps)
    return;
  le_text_draw(0, 18, TextFormat("%d FPS", GetFPS()), (Vector2){12, 10},
               le_draw_fps_color);
}

int le_run_frame(void) {
  if (le_quit_requested || WindowShouldClose()) {
    return 0;
  }
  const double t0 = GetTime();
  float dt = GetFrameTime();
  le_scene *scene = le_scene_get_active();
  le_mouse_events_dispatch();
  le_keyboard_events_dispatch();
  le_ui_begin_frame(dt);
  le_animation_system_update_animations(scene->animation_system_addr, dt);
  le_event_system_events_handle(scene->event_system_addr);

  int draw_scene = 1;
  if (le_scene_manager.flag_scene_changed) {
    le_scene_manager.flag_scene_changed = 0;
    draw_scene = 0;
  } else {
    le_timer_system_update(scene->timer_system_addr, dt);
    scene->update(scene->update_variable, dt);
    if (le_scene_manager.flag_scene_changed) {
      draw_scene = 0;
    }
  }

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

  const double t1 = GetTime();
  BeginDrawing();
  le_gfx_begin_frame();
  ClearBackground(le_background_color);
  if (draw_scene) {
    le_render_system_render(scene->render_system_addr);
  }
  le_draw_fps();
  le_gfx_end_frame();
  const double t2 = GetTime();
  EndDrawing();
  const double t3 = GetTime();

  le_last_frame_stats = (le_frame_stats){
      .update_ms = (float)((t1 - t0) * 1000.0),
      .draw_ms = (float)((t2 - t1) * 1000.0),
      .present_ms = (float)((t3 - t2) * 1000.0),
      .frame_ms = (float)((t3 - t0) * 1000.0),
  };
  return !le_quit_requested;
}

void le_run(void) {
  while (le_run_frame()) {
  }
  le_shutdown();
}

void le_quit(void) { le_quit_requested = 1; }

le_frame_stats le_get_frame_stats(void) { return le_last_frame_stats; }

void le_shutdown(void) {
  TraceLog(LOG_DEBUG, "le_shutdown() called");
  if (le_shutdown_function.function) {
    int shutdown_function_error =
        le_shutdown_function.function(le_shutdown_function.value);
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
