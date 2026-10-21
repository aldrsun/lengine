#ifndef LE_UI_H
#define LE_UI_H

/*
  le_ui_manager_reset must be run before le_render_manager_reset
  le_ui_element_remove does not actually remove an element
      it pushes elements to be removed into a queue.
      later, le_ui_system_apply_element_remove actually removes
      them.
  le_ui_context_set_world_space makes a context use its render system's
    camera2d. call it right after le_ui_context_create, before adding
    elements. physics_to_render and render_to_physics transformations
    must not contain translations (they have to be linear mappings).

  ui_animation is not complete, it is like a placeholder for now. so do not
    expect precise behaviour.
  same for button_double_state. its position and size is not written considering
  use cases, at least for now. may change depending on the needs.

  ui_element callbacks must change its own data using the *ptr they are given,
  not reaching the element using le_ui_element_get etc., because data they are
  given will overwrite button data on callbacks return.

  mouse_callbacks give mouse positions based on context type, i.e., contexts not
    using screen space coords will get transformed coords.
 */

#include "address.h"
#include "custom_data.h"
#include "lpool.h"
#include "renderer.h"

typedef struct {
  le_data hover_data;
  le_data press_data;
  le_data rpress_data;
  le_data drag_data;
  void (*callback_hover)(le_data *hover_data);
  void (*callback_press)(le_data *press_data);
  void (*callback_rpress)(le_data *press_data);
  void (*callback_drag)(le_data *drag_data, le_data *mouse_drag_data);
  le_event_channel_addr event_hover;
  le_event_channel_addr event_press;
  le_event_channel_addr event_rpress;
  le_event_channel_addr event_drag;
  int flag_hovered;
  int flag_pressed;
  int flag_rpressed;
} le_ui_button;

typedef struct {
  le_ui_element_addr buttons[2];
  uint8_t active_button;
  uint8_t flag_enabled;
} le_ui_button_double_state;

typedef struct {
  Vector2 position;
  Vector2 size;

  le_renderable_button_render_type render_type;
  union {
    le_renderable_button_render_type_color color_data;
    le_renderable_button_render_type_texture texture_data;
  };
  le_data *hover_data;
  le_data *press_data;
  le_data *rpress_data;
  le_data *drag_data;
  void (*callback_hover)(le_data *hover_data);
  void (*callback_press)(le_data *press_data);
  void (*callback_rpress)(le_data *press_data);
  void (*callback_drag)(le_data *drag_data, le_data *mouse_drag_data);
  le_event_channel_addr event_hover;
  le_event_channel_addr event_press;
  le_event_channel_addr event_rpress;
  le_event_channel_addr event_drag;

  int flag_is_draggable;
} le_ui_button_create_data;

typedef enum {
  LE_UI_UNDEFINED = 0,
  LE_UI_BUTTON,
  LE_UI_BUTTON_DOUBLE_STATE,
} le_ui_element_type;

typedef struct {
  le_ui_element_type type;
  lpool pool_animation_addr;
  union {
    le_ui_button button;
    le_ui_button_double_state button_double_state;
  };
  le_renderable_addr renderable_addr;
  Vector2 position;
  Vector2 size;
  uint8_t flag_renderable_exists;
  uint8_t flag_is_draggable;
  uint8_t flag_queued_for_delete;
  uint8_t flag_handle_events;
} le_ui_element;

typedef struct {
  lpool pool_ui_element;
  // NULL means identity. set using le_ui_context_set_world_space
  Vector2 (*render_to_physics_transformation)(Vector2 in);
  Vector2 (*physics_to_render_transformation)(Vector2 in);
  le_render_context_addr render_context_addr;
  uint8_t flag_handle_events;
} le_ui_context;

typedef struct {
  lpool pool_ui_context;
  lpool pool_element_remove_queue;
  le_animation_system_addr animation_system_addr;
  le_render_system_addr render_system_addr;
} le_ui_system;

typedef struct {
  lpool pool_ui_system;
} le_ui_system_list;

extern le_ui_system_list le_ui_manager;

void le_ui_manager_reset(void);

le_ui_system_addr
le_ui_system_create(le_render_system_addr render_system_addr,
                    le_animation_system_addr animation_system_addr);
void le_ui_system_remove(le_ui_system_addr ui_system_addr);
void le_ui_system_reset(le_ui_system_addr ui_system_addr);

void le_ui_system_apply_element_remove(le_ui_system_addr ui_system_addr);

le_ui_context_addr le_ui_context_create(le_ui_system_addr ui_system_addr);
void le_ui_context_set_world_space(
    le_ui_context_addr ui_context_addr,
    Vector2 (*physics_to_render_transformation)(Vector2 in),
    Vector2 (*render_to_physics_transformation)(Vector2 in));
void le_ui_context_make_active(le_ui_context_addr ui_context_addr);
void le_ui_context_make_deactive(le_ui_context_addr ui_context_addr);
void le_ui_context_remove(le_ui_context_addr ui_context_addr);
void le_ui_context_reset(le_ui_context_addr ui_context_addr);
void le_ui_context_zero_init(le_ui_context *context);

le_ui_element_addr le_ui_element_create(le_ui_context_addr ui_context_addr,
                                        int flag_create_renderable);
void le_ui_element_disable(le_ui_element_addr ui_element_addr);
void le_ui_element_enable(le_ui_element_addr ui_element_addr);
void le_ui_element_set_position(le_ui_element_addr ui_element_addr,
                                Vector2 position);
void le_ui_element_move(le_ui_element_addr ui_element_addr,
                        Vector2 displacement);
void le_ui_element_set_size(le_ui_element_addr ui_element_addr, Vector2 size);

// { ANIMATION
typedef enum {
  LE_UI_ANIMATION_UNDEFINED = 0,
  LE_UI_ANIMATION_MOVE,
} le_ui_animation_type;

typedef struct {
  Vector2 speed;
  le_ui_element_addr ui_element_addr;
} le_ui_animation_move;

void le_ui_context_animations_pause(le_ui_context_addr ui_context_addr);
void le_ui_context_animations_continue(le_ui_context_addr ui_context_addr);

void le_ui_animation_create_move(Vector2 target, float duration, float delay,
                                 le_ui_element_addr ui_element_addr);
void le_ui_animation_move_on_finish(le_animation_addr animation_addr,
                                    void *animation_vptr);
void le_ui_animation_move_on_update(le_animation_addr animation_addr,
                                    void *animation_move_vptr, float dt);

// } ANIMATION

void le_ui_element_remove(le_ui_element_addr ui_element_addr);
void le_ui_element_reset(le_ui_element_addr ui_element_addr);
void le_ui_element_zero_init(le_ui_element *ui_element);

le_ui_element_addr
le_ui_button_create(le_ui_context_addr ui_context_addr,
                    le_ui_button_create_data *button_create_data);

le_ui_element_addr
le_ui_button_double_state_create(le_ui_context_addr ui_context_addr,
                                 le_ui_button_create_data *button1_create_data,
                                 le_ui_button_create_data *button2_create_data);
void le_ui_button_double_state_change_state(le_ui_element_addr ui_element_addr,
                                            uint8_t state);

// EVENTS
typedef struct {
  int is_hovered_exists;
  int is_pressed_exists;
  int is_rpressed_exists;
  le_ui_element_addr hovered;
  le_ui_element_addr pressed;
  le_ui_element_addr rpressed;
} le_ui_event_data;

extern le_ui_event_data le_ui_event_state;

typedef struct {
  int flag_listeners_registered;
  le_event_listener_addr le_ui_mouse_move_listener;
  le_event_listener_addr le_ui_mouse_press_listener;
  le_event_listener_addr le_ui_mouse_rpress_listener;
  le_event_listener_addr le_ui_mouse_release_listener;
  le_event_listener_addr le_ui_mouse_rrelease_listener;
  le_event_listener_addr le_ui_mouse_drag_listener;
  le_ui_system_addr ui_system_addr;
} le_ui_listeners_data;

extern le_ui_listeners_data le_ui_listeners;

void le_ui_listeners_register(le_ui_system_addr ui_system_addr,
                              le_event_system_addr event_system);
void le_ui_listeners_remove(void);

void le_ui_mouse_move(void *, le_data *event);
void le_ui_mouse_press(void *, le_data *event);
void le_ui_mouse_rpress(void *, le_data *event);
void le_ui_mouse_release(void *, le_data *event);
void le_ui_mouse_rrelease(void *, le_data *event);
void le_ui_mouse_drag(void *, le_data *event);

void le_ui_mouse_handle_hover(le_ui_system_addr ui_system_addr,
                              Vector2 mouse_move);
int le_ui_mouse_is_hovering(Vector2 mouse_position,
                            le_ui_element_addr ui_element_addr);
void le_ui_mouse_hover_element_get(le_ui_system_addr ui_system_addr,
                                   Vector2 mouse_position);

// { STATIC INLINES
static inline le_ui_system *le_ui_system_get(le_ui_system_addr ui_system_addr) {
  return (le_ui_system *)lpool_get(&le_ui_manager.pool_ui_system,
                                   ui_system_addr);
}

static inline le_ui_system *le_ui_system_get_at(size_t index) {
  return (le_ui_system *)lpool_get_at(&le_ui_manager.pool_ui_system, index);
}

static inline le_ui_context *
le_ui_context_get(le_ui_context_addr ui_context_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_context_addr.system_addr);
  if (!ui_system) {
    return NULL;
  }
  return (le_ui_context *)lpool_get(&ui_system->pool_ui_context,
                                    ui_context_addr.context);
}

static inline le_ui_context *le_ui_context_get_at(le_ui_system *ui_system,
                                                  size_t index) {
  return (le_ui_context *)lpool_get_at(&ui_system->pool_ui_context, index);
}

static inline le_ui_element *
le_ui_element_get(le_ui_element_addr ui_element_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    return NULL;
  }
  return (le_ui_element *)lpool_get(&ui_context->pool_ui_element,
                                    ui_element_addr.element);
}

static inline le_ui_element *le_ui_element_get_at(le_ui_context *ui_context,
                                                  size_t index) {
  return (le_ui_element *)lpool_get_at(&ui_context->pool_ui_element, index);
}

static inline le_renderable *
le_ui_element_get_renderable_ptr(le_ui_element_addr element_addr) {
  le_ui_element *ui_element = le_ui_element_get(element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL(
        "le_ui_element_get_renderable_ptr: ui_element does not exist");
    return NULL;
  }
  return le_renderable_get(ui_element->renderable_addr);
}

static inline int le_ui_is_equal_context_addr(le_ui_context_addr *addr1,
                                              le_ui_context_addr *addr2) {
  return lpool_handle_equal(addr1->system_addr, addr2->system_addr) &&
         lpool_handle_equal(addr1->context, addr2->context);
}

static inline int le_ui_is_equal_element_addr(le_ui_element_addr *addr1,
                                              le_ui_element_addr *addr2) {
  return le_ui_is_equal_context_addr(&addr1->context_addr,
                                     &addr2->context_addr) &&
         lpool_handle_equal(addr1->element, addr2->element);
}
// } STATIC INLINES

#endif // LE_UI_H
