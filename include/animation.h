#ifndef LE_ANIMATION_H
#define LE_ANIMATION_H

#include "address.h"
#include <stdlib.h>

#include <raylib.h>

#define LE_ANIMATION_ON_FINISH_DATA_SIZE 64
#define LE_ANIMATION_MAX_DATA_SIZE 128

typedef enum {
  LE_ANIMATION_UNDEFINED,
  LE_ANIMATION_UI,
  LE_ANIMATION_MESH_MOVE,
  LE_ANIMATION_MESH_ROTATE,
  LE_ANIMATION_MESH_SCALE,
  LE_ANIMATION_PHYSICS,
} le_animation_type;

typedef struct {
  Vector2 move;
  float delay;
  float duration;
  le_ui_element_addr element_addr;
} le_animation_ui_move_create_data;

typedef struct {
  Vector2 speed;
  le_ui_element_addr element_addr;
} le_animation_ui_move;

typedef struct {
  Vector3 move;
  float delay;
  float duration;
  le_renderable_addr renderable_addr;
  le_physics_object_addr physics_object_addr;
} le_animation_mesh_move_create_data;

typedef struct {
  Vector3 speed;
  Vector3 final_position;
  le_renderable_addr renderable_addr;
  le_physics_object_addr physisc_object_addr;
} le_animation_mesh_move;

typedef struct {
  float delay;
  float duration;
  Vector2 angle;
  le_renderable_addr renderable_addr;
  le_physics_object_addr physics_object_addr;
} le_animation_mesh_rotate_create_data;

typedef struct {
  Vector2 speed;
  le_renderable_addr renderable_addr;
  le_physics_object_addr physisc_object_addr;
} le_animation_mesh_rotate;

typedef struct {
  Vector3 pivot;
  float speed;
  le_renderable_addr renderable_addr;
  le_physics_object_addr physisc_object_addr;
} le_animation_mesh_scale;

typedef struct {
  le_animation_addr addr;
  le_animation_type type;
  float delay;
  float duration_left;
  int flag_deleted;
  int flag_pause;
  int flag_finished;
  union {
    le_animation_ui_move ui_move;
    le_animation_mesh_move mesh_move;
    le_animation_mesh_rotate mesh_rotate;
    le_animation_mesh_scale mesh_scale;
  };
} le_animation;

typedef struct {
  size_t count;
  size_t capacity;
  int flag_deleted;
  le_animation *animations;
} le_animation_system;

typedef struct {
  size_t count;
  size_t capacity;
  le_animation_system *systems;
} le_animation_system_list;

extern le_animation_system_list le_animation_manager;
void le_animation_manager_reset();

le_animation_system_addr le_animation_system_create();
void le_animation_system_remove(le_animation_system_addr system_addr);
void le_animation_system_reset(le_animation_system *system);
void le_animation_system_zero_init(le_animation_system *system);

void le_animation_system_update_animations(le_animation_system_addr system_addr, float dt);
void le_animation_update_ui_move(le_animation *animation, float dt);
void le_animation_update_mesh_move(le_animation *animation, float dt);
void le_animation_update_mesh_rotate(le_animation *animation, float dt);
void le_animation_update_mesh_scale(le_animation *animation, float dt);

le_animation *le_animation_get(le_animation_addr animation_addr);

void le_animation_reserve(le_animation_system_addr system_addr, size_t count);
le_animation_addr le_animation_create(le_animation_system_addr system_addr);
le_animation_addr le_animation_create_ui_move(le_animation_system_addr system_addr,
                                              le_animation_ui_move_create_data *animation_data,
                                              le_ui_element_addr element_addr);
le_animation_addr le_animation_create_mesh_move(le_animation_system_addr system_addr,
                                                le_animation_mesh_move_create_data *animation_data);
le_animation_addr le_animation_create_mesh_rotate(le_animation_system_addr system_addr,
                                                  le_animation_mesh_rotate_create_data *animation_data);
void le_animation_ui_on_finish(le_ui_element_addr element_addr, le_animation_addr animation_addr);

void le_animation_remove(le_animation_addr animation_addr);
void le_animation_pause(le_animation_addr animation_addr);
void le_animation_continue(le_animation_addr animation_addr);

int le_animation_is_equal_animation_addr(le_animation_addr *addr1, le_animation_addr *addr2);

#endif // LE_ANIMATION_H
