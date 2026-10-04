#include "scene.h"
#include "address.h"
#include "container.h"
#include "entity.h"
#include "keyboard.h"
#include "lerror.h"
#include "lmemory.h"
#include "mouse.h"
#include "ui.h"

#include <stdlib.h>

le_scene_list le_scene_manager = (le_scene_list){
    .count = 0, .capacity = 0, .scenes = NULL, .active_scene_addr = 0};

le_scene_addr le_scene_create(void (*update)(void *variable, float dt),
                              void *update_variable,
                              le_event_system_addr event_system_addr,
                              le_render_system_addr render_system_addr,
                              le_animation_system_addr animation_system_addr,
                              le_ui_system_addr ui_system_addr,
                              le_entity_system_addr entity_system_addr,
                              le_physics_system_addr physics_system_addr) {
  if (!le_scene_manager.scenes) {
    le_scene_manager.scenes = (le_scene *)le_malloc(sizeof(le_scene) * 1);
    le_scene_manager.count = 0;
    le_scene_manager.capacity = 1;
  } else if (le_scene_manager.count == le_scene_manager.capacity) {
    le_scene_manager.scenes = (le_scene *)le_realloc(
        le_scene_manager.scenes,
        sizeof(le_scene) * le_scene_manager.capacity * 2);
    le_scene_manager.capacity *= 2;
  }

  le_scene_addr new_scene_addr = le_scene_manager.count;
  le_scene_manager.scenes[new_scene_addr] =
      (le_scene){.update = update,
                 .update_variable = update_variable,
                 .event_system_addr = event_system_addr,
                 .render_system_addr = render_system_addr,
                 .animation_system_addr = animation_system_addr,
                 .ui_system_addr = ui_system_addr,
                 .entity_system_addr = entity_system_addr,
                 .physics_system_addr = physics_system_addr,
      };

  le_scene_manager.count++;
  return new_scene_addr;
}

void le_scene_make_active(le_scene_addr scene_addr) {
  le_scene_manager.flag_scene_changed = 1;

  le_scene_manager.active_scene_addr = scene_addr;

  le_ui_event_state = (le_ui_event_data){0};

  le_scene *scene = le_scene_get(scene_addr);
  le_mouse_events_set_system(scene->event_system_addr);
  if (le_ui_listeners.flag_listeners_registered) {
    le_ui_listeners_remove();
  }
  le_ui_listeners_register(scene->event_system_addr);
  le_keyboard_events_set_system(scene->event_system_addr);

  le_ui_manager_set_active_system(scene->ui_system_addr);
  le_ui_manager_set_active_animation_system(scene->animation_system_addr);
  le_ui_manager_set_active_entity_system(scene->entity_system_addr);
  le_entity_manager_set_active_render_system(scene->render_system_addr);
  le_entity_manager_set_active_physics_system(scene->physics_system_addr);
}

le_scene *le_scene_get(le_scene_addr scene_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_scene_manager.count <= scene_addr, "scene", "scene_get");
#endif // LE_DEBUG
  return &le_scene_manager.scenes[scene_addr];
}

le_scene *le_scene_get_active() {
  return &le_scene_manager.scenes[le_scene_manager.active_scene_addr];
}

void le_scene_clear() { free(le_scene_manager.scenes); }
