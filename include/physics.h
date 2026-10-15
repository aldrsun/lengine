#ifndef PHYSICS_H
#define PHYSICS_H

#include <stdlib.h>

#include <raylib.h>

#include "address.h"

typedef struct {
  Vector3 position;
  Vector3 size;
} le_physics_object_data;

typedef struct {
  le_physics_object_data bounding_box;
  int flag_deleted;
} le_physics_object;

typedef struct {
  size_t count;
  size_t capacity;
  int flag_deleted;
  le_physics_object *objects;
} le_physics_context;

typedef struct {
  size_t count;
  size_t capacity;
  int flag_deleted;
  le_physics_context *contexts;
} le_physics_system;

typedef struct {
  size_t count;
  size_t capacity;
  le_physics_context_addr active_context;
  le_physics_system *systems;
} le_physics_system_list;

extern le_physics_system_list le_physics_manager;

void le_physics_manager_reset(void);

le_physics_system_addr le_physics_system_create(void);
void le_physics_system_remove(le_physics_system_addr system_addr);
void le_physics_system_reset(le_physics_system *system);
void le_physics_system_zero_init(le_physics_system *system);

le_physics_context_addr
le_physics_context_create(le_physics_system_addr system_addr);
void le_physics_context_make_active(le_physics_context_addr context_addr);
void le_physics_context_make_deactive(le_physics_context_addr context_addr);
void le_physics_context_remove(le_physics_context_addr context_addr);
void le_physics_context_reset(le_physics_context *context);
void le_physics_context_zero_init(le_physics_context *context);

le_physics_object_addr
le_physics_object_create(le_physics_context_addr context_addr);
le_physics_object_addr le_physics_object_create_active_context(void);
le_physics_object *le_physics_object_get(le_physics_object_addr object_addr);
void le_physics_object_remove(le_physics_object_addr object_addr);
// void le_physics_object_reset(le_physics_object *object); // NOTHING TO FREE
// IN THE OBJECT
void le_physics_object_zero_init(le_physics_object *object);

void le_physics_object_set_position(le_physics_object_addr object_addr,
                                    Vector3 position);
void le_physics_object_move(le_physics_object_addr object_addr,
                            Vector3 displacement);
void le_physics_object_set_size(le_physics_object_addr object_addr,
                                Vector3 size);

#endif // PHYSICS_H
