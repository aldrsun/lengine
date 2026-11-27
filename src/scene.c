#include "scene.h"

#include "address.h"
#include "lpool.h"
#include "keyboard.h"
#include "mouse.h"
#include "ui.h"

le_scene_list le_scene_manager = (le_scene_list){0};

static void le_scene_init(void) {
  lpool_init(&le_scene_manager.pool_scene, sizeof(le_scene));
}

le_scene_addr le_scene_create(void (*update)(void *variable, float dt),
                              void *update_variable,
                              le_event_system_addr event_system_addr,
                              le_render_system_addr render_system_addr,
                              le_animation_system_addr animation_system_addr,
                              le_timer_system_addr timer_system_addr) {
  if (!le_scene_manager.pool_scene.flag_initialized) {
    le_scene_init();
  }

  lpool_handle new_scene_handle = lpool_add(&le_scene_manager.pool_scene);
  le_scene *new_scene = (le_scene*)lpool_get(&le_scene_manager.pool_scene, new_scene_handle);
  *new_scene = (le_scene){
      .update = update,
      .update_variable = update_variable,
      .event_system_addr = event_system_addr,
      .render_system_addr = render_system_addr,
      .animation_system_addr = animation_system_addr,
      .timer_system_addr = timer_system_addr,
  };

  return new_scene_handle;
}

void le_scene_make_active(le_scene_addr scene_addr) {
  le_scene_manager.flag_scene_changed = 1;

  le_scene_manager.active_scene_addr = scene_addr;

  le_scene *scene = le_scene_get(scene_addr);
  le_mouse_events_set_system(scene->event_system_addr);
  le_keyboard_events_set_system(scene->event_system_addr);
  le_ui_layer_invalidate();
}

le_scene *le_scene_get(le_scene_addr scene_addr) {
  return lpool_get(&le_scene_manager.pool_scene, scene_addr);
}

le_scene *le_scene_get_active(void) {
  return lpool_get(&le_scene_manager.pool_scene, le_scene_manager.active_scene_addr);
}

void le_scene_manager_clear(void) {
  lpool_clear(&le_scene_manager.pool_scene);
  le_scene_manager.active_scene_addr = (le_scene_addr){0, 0};
  le_scene_manager.flag_scene_changed = 0;
}
