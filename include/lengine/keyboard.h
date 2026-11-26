#ifndef LE_KEYBOARD_H
#define LE_KEYBOARD_H

#include <raylib.h>

#include "address.h"

#define LE_KEYBOARD_MAX_PRESSED_KEY_RECORD 16
#define LE_KEYBOARD_MAX_BINDINGS 256
#define LE_KEYBOARD_MAX_TYPED 32

typedef enum {
  LE_KEY_STATE_NULL,
  LE_KEY_STATE_PRESSED,
  LE_KEY_STATE_RELEASED,
  LE_KEY_STATE_DOWN
} le_keyboard_key_state;

typedef struct {
  KeyboardKey key;
  le_keyboard_key_state key_state;
  size_t event_type; // keyboard events will have NULL data (so with data type
                     // void*).
} le_keyboard_key_binding;

typedef struct {
  size_t count;
  int keycode[16];
  int character[16];
  float time_left_to_event[16];
} le_keyboard_pressed_key_record;

typedef struct {
  le_event_system_addr active_system;
  size_t binding_count;
  le_keyboard_pressed_key_record pressed_key_record;
  le_keyboard_key_binding bindings[LE_KEYBOARD_MAX_BINDINGS];
  size_t typed_count;
  int typed[LE_KEYBOARD_MAX_TYPED];
} le_keyboard_events_state;

extern le_keyboard_events_state le_keyboard_events_manager;

void le_keyboard_events_set_system(le_event_system_addr system_addr);
void le_keyboard_binding_clear_all(void);

void le_keyboard_binding_add(KeyboardKey key, le_keyboard_key_state key_state,
                             size_t event_type);
int le_keyboard_binding_find(KeyboardKey key, le_keyboard_key_state key_state,
                             size_t event_type);
void le_keyboard_binding_remove(KeyboardKey key,
                                le_keyboard_key_state key_state,
                                size_t event_type);

void le_keyboard_events_dispatch(void);

// use this, GetCharPressed() is already emptied
size_t le_keyboard_get_typed(int *out, size_t max);

#endif // LE_KEYBOARD_H
