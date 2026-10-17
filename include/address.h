#ifndef LE_ADDRESS_H
#define LE_ADDRESS_H

#include <stdlib.h>
#include <stdint.h>

#include <raylib.h>

typedef size_t le_scene_addr;

// { LPOOL
typedef struct {
  size_t index;
  uint32_t generation;
} lpool_handle;
// } LPOOL

// { TIMER
typedef lpool_handle le_timer_system_addr;

typedef struct {
  le_timer_system_addr timer_system_addr;
  lpool_handle timer;
} le_timer_addr;
// } TIMER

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

#endif // LE_ADDRESS_H
