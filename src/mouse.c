#include "mouse.h"
#include "lengine.h"
#include "renderer.h"
#include <raylib.h>

le_mouse_events_state le_mouse_events_manager;

void le_mouse_events_set_system(le_event_system_addr system_addr) {
  le_mouse_events_manager.active_system = system_addr;
}

void le_mouse_events_dispatch() {
  int mouse_delta_x = GetMouseDelta().x;
  int mouse_delta_y = GetMouseDelta().y;

  Vector2 mouse_world_pos = GetScreenToWorld2D(GetMousePosition(), le_render_manager.window_camera);
  int mouse_x = (int) mouse_world_pos.x;
  int mouse_y = (int) mouse_world_pos.y;

  int is_moved = mouse_delta_x != 0 || mouse_delta_y != 0;

  if (is_moved) {
    le_data_mouse_move event_data = {
      mouse_x, mouse_y,
      mouse_delta_x, mouse_delta_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_MOVE}, (le_data*)&event_data);
  }

  if (IsMouseButtonPressed(0)) {
    le_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_PRESS}, (le_data*)&event_data);
  }

  if (IsMouseButtonDown(0)) {
    le_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_DOWN}, (le_data*)&event_data);
  }

  if (IsMouseButtonReleased(0)) {
    le_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_RELEASE}, (le_data*)&event_data);
  }

  if (IsMouseButtonDown(0) && is_moved) {
    le_data_mouse_move event_data = {
      mouse_x, mouse_y,
      mouse_delta_x, mouse_delta_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_DRAG}, (le_data*)&event_data);
  }

  if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) && is_moved) {
    le_data_mouse_move event_data = {
      mouse_x, mouse_y,
      mouse_delta_x, mouse_delta_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_WHEEL_DRAG}, (le_data*)&event_data);
  }
}
