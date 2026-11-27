#ifndef LE_ADDRESS_H
#define LE_ADDRESS_H

#include <stdint.h>
#include <stdlib.h>

#include <raylib.h>

// { LPOOL
typedef struct {
  size_t index;
  uint32_t generation;
} lpool_handle;
// } LPOOL

// { SCENE
typedef lpool_handle le_scene_addr;
// } SCENE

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
typedef lpool_handle le_ui_system_addr;

typedef struct {
  le_ui_system_addr system_addr;
  lpool_handle context;
} le_ui_context_addr;

typedef struct {
  le_ui_context_addr context_addr;
  lpool_handle element;
} le_ui_element_addr;
// } UI

// { Animation
typedef lpool_handle le_animation_system_addr;

typedef struct {
  le_animation_system_addr animation_system_addr;
  lpool_handle animation;
} le_animation_addr;
// } Animation

// { Renderer
typedef lpool_handle le_render_system_addr;

typedef struct {
  le_render_system_addr system_addr;
  lpool_handle context;
} le_render_context_addr;

typedef struct {
  le_render_context_addr context_addr;
  lpool_handle renderable;
} le_renderable_addr;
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
