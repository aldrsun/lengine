#include "keyboard.h"

le_keyboard_events_state le_keyboard_events_manager;

void le_keyboard_events_set_system(le_event_system_addr system_addr) {
  le_keyboard_events_manager.active_system = system_addr;
}

void le_keyboard_events_dispacth() {

}
