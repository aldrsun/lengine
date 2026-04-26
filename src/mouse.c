#include "mouse.h"
#include "custom_data.h"
#include "raylib.h"
#include "event.h"

le_mouse_events_state le_mouse_events_manager;

void le_mouse_events_set_system(le_event_system_addr system_addr) {
  le_mouse_events_manager.active_system = system_addr;
}

void le_mouse_events_dispatch() {
  int mouse_delta_x = GetMouseDelta().x;
  int mouse_delta_y = GetMouseDelta().y;
  int mouse_x = GetMouseX();
  int mouse_y = GetMouseY();

  int is_moved = mouse_delta_x != 0 || mouse_delta_y != 0;

  if (is_moved) {
    le_custom_data_mouse_move event_data = {
      mouse_x, mouse_y,
      mouse_delta_x, mouse_delta_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_MOVE}, (le_custom_data*)&event_data);
  }

  if (IsMouseButtonPressed(0)) {
    le_custom_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_PRESS}, (le_custom_data*)&event_data);
  }

  if (IsMouseButtonDown(0)) {
    le_custom_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_DOWN}, (le_custom_data*)&event_data);
  }

  if (IsMouseButtonReleased(0)) {
    le_custom_data_mouse_position event_data = {
      mouse_x, mouse_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_RELEASE}, (le_custom_data*)&event_data);
  }

  if (IsMouseButtonDown(0) && is_moved) {
    le_custom_data_mouse_move event_data = {
      mouse_x, mouse_y,
      mouse_delta_x, mouse_delta_y
    };
    le_event_dispatch((le_event_channel_addr){le_mouse_events_manager.active_system, LE_EVENT_MOUSE_DRAG}, (le_custom_data*)&event_data);
  }
}
