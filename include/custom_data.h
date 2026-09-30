#ifndef LE_CUSTOM_DATA_H
#define LE_CUSTOM_DATA_H

#include "address.h"

typedef struct {
  int x, y;
} le_data_mouse_position;

typedef struct {
  int x, y;
  int delta_x, delta_y;
} le_data_mouse_move;

typedef struct {
  Vector2 position;
  Vector2 delta;
} le_data_mouse_move_world;

typedef struct {
  int x, y;
  int movement;
} le_data_mouse_wheel_move;

typedef struct {
  int x, y;
} le_data_window_resize;

typedef struct {
  int keycode;
} le_data_keydown;

typedef struct {
  int codepoint;
} le_data_text;

typedef struct {
  void *ptr;
  size_t sizet;
} le_data_ptr_sizet;

typedef struct {
  void *ptr;
  int flag_free;
} le_data_custom_data;

typedef union {
  le_data_mouse_position mouse_position;
  le_data_mouse_move mouse_move;
  le_data_mouse_move_world mouse_move_world;
  le_data_mouse_wheel_move mouse_wheel_move;
  le_data_keydown keydown;
  le_data_text text;
  le_animation_addr animation_addr;
  le_animation_system_addr animation_system_addr;
  le_entity_system_addr entity_system_addr;
  le_entity_context_addr entity_context_addr;
  le_entity_addr entity_addr;
  le_render_system_addr render_system_addr;
  le_render_context_addr render_context_addr;
  le_renderable_addr renderable_addr;
  le_physics_system_addr physics_system_addr;
  le_physics_context_addr physics_context_addr;
  le_physics_object_addr physics_object_addr;
  le_ui_system_addr ui_system_addr;
  le_ui_context_addr ui_context_addr;
  le_ui_element_addr ui_element_addr;

  le_data_window_resize window_resize;

  size_t sizet;
  le_data_ptr_sizet ptr_sizet;
  le_data_custom_data custom_data;
} le_data;

#endif // LE_CUSTOM_DATA_H
