#ifndef LE_SCENE_H
#define LE_SCENE_H

#include "address.h"
#include <stdio.h>

typedef struct {
  void (*update)(void *variable, float dt);
  void *update_variable;
  le_event_system_addr event_system_addr;
  le_render_system_addr render_system_addr;
  le_animation_system_addr animation_system_addr;
  le_ui_system_addr ui_system_addr;
  le_entity_system_addr entity_system_addr;
  le_physics_system_addr physics_system_addr;
} le_scene;

typedef struct {
  le_scene_addr active_scene_addr;
  size_t count;
  size_t capacity;
  le_scene *scenes;
  int flag_scene_changed;
} le_scene_list;

extern le_scene_list le_scene_manager;

le_scene_addr le_scene_create(void (*update)(void *variable, float dt),
                              void *update_variable,
                              le_event_system_addr event_system_addr,
                              le_render_system_addr render_system_addr,
                              le_animation_system_addr animation_system_addr,
                              le_ui_system_addr ui_system_addr,
                              le_entity_system_addr entity_system_addr,
                              le_physics_system_addr physics_system_addr);
void le_scene_make_active(le_scene_addr le_scene_id);
le_scene *le_scene_get(le_scene_addr scene_addr);
le_scene *le_scene_get_active(void);
void le_scene_clear(void);

#endif // LE_SCENE_H
