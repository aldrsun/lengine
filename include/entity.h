#ifndef ENTITY_H
#define ENTITY_H

#include "renderer.h"
#include "physics.h"

typedef enum {
  LE_ENTITY_UNDEFINED = 0,
  LE_ENTITY_UI_ELEMENT,
  LE_ENTITY_MESH_NODE,
} le_entity_type;

typedef struct {
  le_entity_addr addr;
  le_entity_type type;
  int flag_deleted;
  le_renderable_addr renderable;
  le_physics_object_addr physics_object;
} le_entity;

typedef struct {
  size_t capacity;
  size_t count;
  int flag_deleted;
  le_render_context_addr render_context;
  le_physics_context_addr physics_context;
  le_entity *entities;
} le_entity_context;

typedef struct {
  size_t capacity;
  size_t count;
  int flag_deleted;
  le_entity_context *contexts;
} le_entity_system;

typedef struct {
  size_t capacity;
  size_t count;
  le_entity_context_addr active_context;
  le_render_system_addr active_render_system;
  le_physics_system_addr active_physics_system;
  le_entity_system *systems;
} le_entity_system_list;

extern le_entity_system_list le_entity_manager;

void le_entity_manager_reset();
void le_entity_manager_set_active_context(le_entity_context_addr context_addr);
void le_entity_manager_set_active_render_system(le_render_system_addr render_system_addr);
void le_entity_manager_set_active_physics_system(le_physics_system_addr physics_system_addr);

le_entity_system_addr le_entity_system_create();
void le_entity_system_remove(le_entity_system_addr system_index);
void le_entity_system_reset(le_entity_system *system);
void le_entity_system_zero_init(le_entity_system *system);

le_entity_context_addr le_entity_context_create(le_entity_system_addr system_addr, le_render_context_type render_context_type);
le_entity_context *le_entity_context_get(le_entity_context_addr context_addr);
void le_entity_context_make_active(le_entity_context_addr context_addr);
void le_entity_context_make_deactive(le_entity_context_addr context_addr);
void le_entity_context_remove(le_entity_context_addr addr);
void le_entity_context_reset(le_entity_context *context);
void le_entity_context_zero_init(le_entity_context *context);

le_entity *le_entity_create(le_entity_context_addr entity_context_addr);
le_entity_addr le_entity_create_ui_element(le_entity_context_addr entity_context_addr);
le_entity *le_entity_get(le_entity_addr addr);
le_renderable *le_entity_get_renderable(le_entity_addr addr);
le_renderable_addr le_entity_get_renderable_addr(le_entity_addr addr);
le_physics_object *le_entity_get_physics_object(le_entity_addr addr);
void le_entity_remove(le_entity_addr addr);
// void le_entity_reset(le_entity *entity); // no data to free
void le_entity_zero_init(le_entity *entity);

#endif // ENTITY_H
