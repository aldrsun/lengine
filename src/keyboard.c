#include "keyboard.h"

#include <raylib.h>

#include "container.h"
#include "event.h"

le_keyboard_events_state le_keyboard_events_manager;

void le_keyboard_events_set_system(le_event_system_addr system_addr) {
  le_keyboard_events_manager.active_system = system_addr;
  le_keyboard_events_manager.pressed_key_record =
      (le_keyboard_pressed_key_record){
          .count = 0,
      };
}

void le_keyboard_binding_clear_all(void) {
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
    LE_ERROR_CRITICAL("keybinding already exists! keyboard_binding_add");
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
    LE_ERROR_CRITICAL(
        "keybinding could not found to remove. keyboard_binding_remove");
    return;
  }
  le_keyboard_events_manager.bindings[binding_index] =
      le_keyboard_events_manager
          .bindings[le_keyboard_events_manager.binding_count - 1];
  le_keyboard_events_manager.binding_count--;
}

void le_keyboard_events_dispatch(void) {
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
        key.keydown = (le_data_keydown){
            .keycode = le_keyboard_events_manager.pressed_key_record.keycode[i],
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
      i++;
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

  int keycode = GetKeyPressed();
  while (keycode > 0) {
    if (le_keyboard_events_manager.pressed_key_record.count <
        LE_KEYBOARD_MAX_PRESSED_KEY_RECORD) {
      size_t count = le_keyboard_events_manager.pressed_key_record.count;
      le_keyboard_events_manager.pressed_key_record.keycode[count] = keycode;
      le_keyboard_events_manager.pressed_key_record.time_left_to_event[count] =
          0.25f;
      le_keyboard_events_manager.pressed_key_record.count++;
    } else {
      TraceLog(LOG_WARNING, "Max key presses reached");
    }

    le_data key;
    key.keydown = (le_data_keydown){
        .keycode = keycode,
    };
    le_event_dispatch(
        (le_event_channel_addr){le_keyboard_events_manager.active_system,
                                LE_EVENT_KEYBOARD},
        &key);

    keycode = GetKeyPressed();
  }

  le_keyboard_events_manager.typed_count = 0;
  int codepoint = GetCharPressed();
  while (codepoint > 0) {
    if (le_keyboard_events_manager.typed_count < LE_KEYBOARD_MAX_TYPED) {
      le_keyboard_events_manager
          .typed[le_keyboard_events_manager.typed_count++] = codepoint;
    }
    TraceLog(LOG_DEBUG, "codepoint = %d", codepoint);
    /*
    int utf8_bytes_len = 0;
    const char *utf8_char = CodepointToUTF8(codepoint, &utf8_bytes_len);
     */

    le_data text_event;
    text_event.text = (le_data_text){
        .codepoint = codepoint,
    };

    le_event_dispatch(
        (le_event_channel_addr){le_keyboard_events_manager.active_system,
                                LE_EVENT_TEXT_INPUT},
        &text_event);

    codepoint = GetCharPressed();
  }
}

size_t le_keyboard_get_typed(int *out, size_t max) {
  size_t count = le_keyboard_events_manager.typed_count;
  if (count > max)
    count = max;
  for (size_t i = 0; i < count; i++)
    out[i] = le_keyboard_events_manager.typed[i];
  return count;
}
