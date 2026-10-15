#ifndef LE_UI_H
#define LE_UI_H

#include "address.h"
#include "animation.h"
#include "custom_data.h"
#include "renderer.h"

#define LE_UI_ELEMENT_MAX_ANIMATION_COUNT 10
#define LE_UI_ELEMENT_REMOVE_QUEUE_CAPACITY 128

typedef struct {
  int flag_hovered;
  int flag_pressed;
  int flag_rpressed;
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
} le_ui_button;

typedef struct {
  le_ui_element_addr buttons[2];
  uint8_t active_button;
} le_ui_button_double_state;

typedef struct {
  int is_draggable;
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
} le_ui_button_create_data;

typedef enum {
  LE_UI_UNDEFINED = 0,
  LE_UI_BUTTON,
  LE_UI_BUTTON_DOUBLE_STATE,
} le_ui_element_type;

typedef struct {
  le_ui_element_type type;
  int is_draggable;
  int flag_deleted;
  int flag_handle_events;
  le_entity_addr entity_addr;
  size_t animation_count;
  union {
    le_ui_button button;
    le_ui_button_double_state button_double_state;
  };
  le_animation_addr animations[LE_UI_ELEMENT_MAX_ANIMATION_COUNT];
} le_ui_element;

typedef struct {
  size_t capacity;
  size_t count;
  int flag_deleted;
  int flag_handle_events;
  int flag_animations_when_deactive;
  Camera2D *camera_2d;
  Vector2 (*render_to_physics_transformation)(Vector2 in);
  Vector2 (*physics_to_render_transformation)(Vector2 in);
  le_entity_context_addr entity_context_addr;
  le_ui_element *elements;
} le_ui_context;

typedef struct {
  size_t capacity;
  size_t count;
  int flag_deleted;
  le_ui_context *contexts;
  size_t element_remove_queue_count;
  le_ui_element_addr element_remove_queue[LE_UI_ELEMENT_REMOVE_QUEUE_CAPACITY];
  le_entity_system_addr entity_system_addr;
  le_animation_system_addr animation_system_addr;
} le_ui_system;

typedef struct {
  size_t capacity;
  size_t count;
  le_ui_system *systems;
} le_ui_system_list;

extern le_ui_system_list le_ui_manager;

void le_ui_manager_reset(void);
void le_ui_manager_set_active_system(le_ui_system_addr system_addr);
void le_ui_manager_set_active_entity_system(
    le_entity_system_addr entity_system_addr);
void le_ui_manager_set_active_animation_system(
    le_animation_system_addr animation_system_addr);

le_ui_system_addr
le_ui_system_create(le_entity_system_addr entity_system_addr,
                    le_animation_system_addr animation_system_addr);
void le_ui_system_remove(le_ui_system_addr system_addr);
void le_ui_system_reset(le_ui_system *system);
void le_ui_system_zero_init(le_ui_system *system);

void le_ui_system_apply_element_remove(le_ui_system_addr system_addr);

le_ui_context_addr le_ui_context_create(le_ui_system_addr system_addr);
le_ui_context *le_ui_context_get(le_ui_context_addr context_addr);
void le_ui_context_make_active(le_ui_context_addr context_addr);
void le_ui_context_make_deactive(le_ui_context_addr context_addr);
void le_ui_context_remove(le_ui_context_addr context_addr);
void le_ui_context_reset(le_ui_context *context);
void le_ui_context_zero_init(le_ui_context *context);

le_ui_element_addr le_ui_element_create(le_ui_context_addr ui_context_addr);
void le_ui_element_disable(le_ui_element_addr element_addr);
void le_ui_element_enable(le_ui_element_addr element_addr);
le_ui_element *le_ui_element_get(le_ui_element_addr element_addr);
le_entity_addr le_ui_element_get_entity_addr(le_ui_element_addr element_addr);
le_renderable *
le_ui_element_get_renderable_ptr(le_ui_element_addr element_addr);
void le_ui_element_set_position(le_ui_element_addr element_addr,
                                Vector2 position);
void le_ui_element_move(le_ui_element_addr element_addr, Vector2 displacement);
le_animation_addr
le_ui_element_animate(le_ui_element_addr element_addr,
                      le_animation_ui_move_create_data *animation_data);
void le_ui_element_animation_on_finish(unsigned char *element_addr,
                                       le_animation_addr animation_addr);
void le_ui_element_remove(le_ui_element_addr element_addr);
void le_ui_element_reset(le_ui_element *ui_element);
void le_ui_element_zero_init(le_ui_element *ui_element);

int le_ui_is_equal_element_addr(le_ui_element_addr *addr1,
                                le_ui_element_addr *addr2);

le_ui_element_addr
le_ui_button_create(le_ui_context_addr context_addr,
                    le_ui_button_create_data *button_create_data);
void le_ui_button_set_position(le_ui_element_addr button_addr,
                               Vector2 position);
void le_ui_button_move(le_ui_element_addr button_addr, Vector2 displacement);
void le_ui_button_set_size(le_ui_element_addr button_addr, Vector2 size);

le_ui_element_addr
le_ui_button_double_state_create(le_ui_context_addr context_addr,
                                 le_ui_button_create_data *button1_create_data,
                                 le_ui_button_create_data *button2_create_data);
void le_ui_button_double_state_change_state(le_ui_element_addr ui_element_addr,
                                            int state);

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
} le_ui_listeners_data;

extern le_ui_listeners_data le_ui_listeners;

void le_ui_listeners_register(le_ui_system_addr ui_system_addr, le_event_system_addr event_system);
void le_ui_listeners_remove(void);

void le_ui_mouse_move(void *, le_data *event);
void le_ui_mouse_press(void *, le_data *event);
void le_ui_mouse_rpress(void *, le_data *event);
void le_ui_mouse_release(void *, le_data *event);
void le_ui_mouse_rrelease(void *, le_data *event);
void le_ui_mouse_drag(void *, le_data *event);

void le_ui_mouse_handle_hover(le_ui_system_addr ui_system_addr, Vector2 mouse_move);
int le_ui_mouse_is_hovering(Vector2 mouse_position,
                            le_ui_element_addr element_addr);
void le_ui_mouse_hover_element_get(le_ui_system_addr ui_system_addr, Vector2 mouse_position);

#endif // LE_UI_H
