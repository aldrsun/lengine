#include "mouse.h"
#include "lengine.h"
#include "renderer.h"
#include <raylib.h>

le_mouse_events_state le_mouse_events_manager;

void le_mouse_events_set_system(le_event_system_addr system_addr) {
  le_mouse_events_manager.active_system = system_addr;
}

void le_mouse_events_dispatch(void) {
  int mouse_delta_x = GetMouseDelta().x;
  int mouse_delta_y = GetMouseDelta().y;

  Vector2 mouse_world_pos =
      GetMousePosition(); // GetScreenToWorld2D(GetMousePosition(),
                          // le_render_manager.window_camera);
  int mouse_x = (int)mouse_world_pos.x;
  int mouse_y = (int)mouse_world_pos.y;

  int is_moved = mouse_delta_x != 0 || mouse_delta_y != 0;

  if (is_moved) {
    le_data_mouse_move event_data = {.x = mouse_x,
                                     .y = mouse_y,
                                     .delta_x = mouse_delta_x,
                                     .delta_y = mouse_delta_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_MOVE},
        (le_data *)&event_data);
  }

  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_PRESS_L},
        (le_data *)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_DOWN_L},
        (le_data *)&event_data);
  }

  if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_RELEASE_L},
        (le_data *)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && is_moved) {
    le_data_mouse_move event_data = {.x = mouse_x,
                                     .y = mouse_y,
                                     .delta_x = mouse_delta_x,
                                     .delta_y = mouse_delta_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_DRAG_L},
        (le_data *)&event_data);
  }

  if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_PRESS_R},
        (le_data *)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_DOWN_R},
        (le_data *)&event_data);
  }

  if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) {
    le_data_mouse_position event_data = {.x = mouse_x, .y = mouse_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_RELEASE_R},
        (le_data *)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && is_moved) {
    le_data_mouse_move event_data = {.x = mouse_x,
                                     .y = mouse_y,
                                     .delta_x = mouse_delta_x,
                                     .delta_y = mouse_delta_y};

    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_DRAG_R},
        (le_data *)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) && is_moved) {
    le_data_mouse_move event_data = {.x = mouse_x,
                                     .y = mouse_y,
                                     .delta_x = mouse_delta_x,
                                     .delta_y = mouse_delta_y};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_WHEEL_DRAG},
        (le_data *)&event_data);
  }

  int mouse_wheel_move = (int)GetMouseWheelMove();
  if (mouse_wheel_move) {
    le_data_mouse_wheel_move event_data = {
        .x = mouse_x, .y = mouse_y, .movement = mouse_wheel_move};
    le_event_dispatch(
        (le_event_channel_addr){le_mouse_events_manager.active_system,
                                LE_EVENT_MOUSE_WHEEL_MOVE},
        (le_data *)&event_data);
  }
}
