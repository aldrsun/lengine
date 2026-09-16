#include "keyboard.h"
#include "lengine.h"

#include <raylib.h>

le_keyboard_events_state le_keyboard_events_manager;

void le_keyboard_events_set_system(le_event_system_addr system_addr) {
  le_keyboard_events_manager.active_system = system_addr;
  le_keyboard_events_manager.pressed_key_record =
      (le_keyboard_pressed_key_record){
          .count = 0,
      };
}

void le_keyboard_bindig_clear_all() {
  le_keyboard_events_manager.binding_count = 0;
}

void le_keyboard_binding_add(KeyboardKey key, le_keyboard_key_state key_state,
                             size_t event_type) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(LE_KEYBOARD_MAX_BINDINGS <=
                      le_keyboard_events_manager.binding_count,
                  "keyboard_key_binding", "keyboard_bind_to_event");
#endif

  if (le_keyboard_binding_find(key, key_state, event_type) != -1) {
    le_error_critical("keybinding already exists! keyboard_binding_add");
    return;
  }

  le_keyboard_events_manager
      .bindings[le_keyboard_events_manager.binding_count] =
      (le_keyboard_key_binding){
          .key = key, .key_state = key_state, .event_type = event_type};
  le_keyboard_events_manager.binding_count++;
}

int le_keyboard_binding_find(KeyboardKey key, le_keyboard_key_state key_state,
                             size_t event_type) {
  for (size_t i = 0; i < le_keyboard_events_manager.binding_count; i++) {
    if (le_keyboard_events_manager.bindings[i].key == key &&
        le_keyboard_events_manager.bindings[i].key_state == key_state &&
        le_keyboard_events_manager.bindings[i].event_type == event_type) {
      return i;
    }
  }
  return -1;
}

void le_keyboard_binding_remove(KeyboardKey key,
                                le_keyboard_key_state key_state,
                                size_t event_type) {
  int binding_index = le_keyboard_binding_find(key, key_state, event_type);
  if (binding_index == -1) {
    le_error_critical(
        "keybinding could not found to remove. keyboard_binding_remove");
    return;
  }
  le_keyboard_events_manager.bindings[binding_index] =
      le_keyboard_events_manager
          .bindings[le_keyboard_events_manager.binding_count - 1];
  le_keyboard_events_manager.binding_count--;
}

void le_keyboard_events_dispacth() {
  for (size_t i = 0; i < le_keyboard_events_manager.binding_count; i++) {
    int dispatch = 0;
    switch (le_keyboard_events_manager.bindings[i].key_state) {
    case LE_KEY_STATE_PRESSED:
      if (IsKeyPressed(le_keyboard_events_manager.bindings[i].key))
        dispatch = 1;
      break;
    case LE_KEY_STATE_RELEASED:
      if (IsKeyReleased(le_keyboard_events_manager.bindings[i].key))
        dispatch = 1;
      break;
    case LE_KEY_STATE_DOWN:
      if (IsKeyDown(le_keyboard_events_manager.bindings[i].key))
        dispatch = 1;
      break;
    case LE_KEY_STATE_NULL:
    default:
      break;
    }
    if (dispatch) {
      le_event_dispatch(
          (le_event_channel_addr){
              le_keyboard_events_manager.active_system,
              le_keyboard_events_manager.bindings[i].event_type},
          NULL);
    }
  }

  float dt = GetFrameTime();
  for (size_t i = 0; i < le_keyboard_events_manager.pressed_key_record.count;) {
    if (IsKeyDown(le_keyboard_events_manager.pressed_key_record.keycode[i])) {
      le_keyboard_events_manager.pressed_key_record.time_left_to_event[i] -= dt;
      if (le_keyboard_events_manager.pressed_key_record.time_left_to_event[i] <=
          0) {
        le_data key;
        key.key = (le_data_key){
            .keycode = le_keyboard_events_manager.pressed_key_record.keycode[i],
            .character =
                le_keyboard_events_manager.pressed_key_record.character[i],
        };
        le_event_dispatch(
            (le_event_channel_addr){le_keyboard_events_manager.active_system,
                                    LE_EVENT_KEYBOARD},
            &key);
        le_keyboard_events_manager.pressed_key_record.time_left_to_event[i] =
            0.025f;
        i++;
        continue;
      }
      i ++;
    } else {
      for (size_t j = i;
           j < le_keyboard_events_manager.pressed_key_record.count - 1; j++) {
        le_keyboard_events_manager.pressed_key_record.keycode[j] =
            le_keyboard_events_manager.pressed_key_record.keycode[j + 1];
        le_keyboard_events_manager.pressed_key_record.character[j] =
            le_keyboard_events_manager.pressed_key_record.character[j + 1];
        le_keyboard_events_manager.pressed_key_record.time_left_to_event[j] =
            le_keyboard_events_manager.pressed_key_record
                .time_left_to_event[j + 1];
      }
      le_keyboard_events_manager.pressed_key_record.count--;
      continue;
    }
  }

  // TODO : Save pressed keys from previous frame and then check are they still
  // down!
  int keycode = GetKeyPressed();
  int character = GetCharPressed();
  while (keycode) {
    size_t count = le_keyboard_events_manager.pressed_key_record.count;
    le_keyboard_events_manager.pressed_key_record.keycode[count] = keycode;
    ;
    le_keyboard_events_manager.pressed_key_record.character[count] = character;
    le_keyboard_events_manager.pressed_key_record.time_left_to_event[count] =
        0.25f;
    le_keyboard_events_manager.pressed_key_record.count++;
    le_data key;
    key.key = (le_data_key){
        .keycode = keycode,
        .character = character,
    };
    le_event_dispatch(
        (le_event_channel_addr){le_keyboard_events_manager.active_system,
                                LE_EVENT_KEYBOARD},
        &key);
    keycode = GetKeyPressed();
    character = GetCharPressed();
  }
}
