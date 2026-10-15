#ifndef LE_MOUSE_H
#define LE_MOUSE_H

#include "address.h"

typedef struct {
  int flag_mouse_down;
  le_event_system_addr active_system;
} le_mouse_events_state;

extern le_mouse_events_state le_mouse_events_manager;

void le_mouse_events_set_system(le_event_system_addr system_addr);
void le_mouse_events_dispatch(void);

#endif // LE_MOUSE_H
