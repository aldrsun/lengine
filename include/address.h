#ifndef LE_ADDRESS_H
#define LE_ADDRESS_H

#include <stdlib.h>

#include <raylib.h>

typedef size_t le_scene_addr;

// { RESOURCE
typedef size_t le_resource_system_addr;

typedef size_t le_texture_label;
typedef size_t le_font_label;
typedef size_t le_model_label;

typedef size_t le_resource_system_addr;
// } RESOURCE

// { UI
typedef size_t le_ui_system_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
} le_ui_context_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
  size_t element_index;
} le_ui_element_addr;
// } UI

// { Animation
typedef size_t le_animation_system_addr;

typedef struct {
  size_t system_index;
  size_t animation_index;
} le_animation_addr;
// } Animation

// { Renderer
typedef size_t le_render_system_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
} le_render_context_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
  size_t renderable_index;
} le_renderable_addr;

typedef struct {
  le_render_context_addr context_addr;
  size_t transform_index;
} le_renderable_transform_addr;
// } Renderer

// { Event

typedef size_t le_event_system_addr;

typedef struct {
  size_t system_index;
  size_t channel_index;
} le_event_channel_addr;

typedef struct {
  size_t system_index;
  size_t channel_index;
  size_t listener_index;
} le_event_listener_addr;
// } Event

// { Physics
typedef size_t le_physics_system_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
} le_physics_context_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
  size_t object_index;
} le_physics_object_addr;
// } Physics

// { Entity
typedef size_t le_entity_system_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
} le_entity_context_addr;

typedef struct {
  size_t system_index;
  size_t context_index;
  size_t entity_index;
} le_entity_addr;
// } Entity

#endif // LE_ADDRESS_H
