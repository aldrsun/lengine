#ifndef LE_KEYBOARD_H
#define LE_KEYBOARD_H

#include "address.h"

/* TODO : Create and handle keyboard events from here.
   ... or think different.
   Use keybindings / actions.
   Check binded keys for pressed released etc.
   and then call callbacks based on that.
   This will be a separate thing than levent.
   Maybe combine both; define events, check binded keys,
   trigger events based on that.
   So user of the library may need to modify events enum etc.
   is this a good practice?
   maybe separate internal events and user defined events.
 */

typedef struct {
  le_event_system_addr active_system;
} le_keyboard_events_state;

extern le_keyboard_events_state le_keyboard_events_manager;

void le_keyboard_events_set_system(le_event_system_addr system_addr);
void le_keyboard_events_dispacth();

#endif // LE_KEYBOARD_H
