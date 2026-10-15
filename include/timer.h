#ifndef LE_TIMER_H
#define LE_TIMER_H

#include <stdlib.h>

#include "custom_data.h"

typedef size_t le_timer_addr;

typedef struct {
  le_data callback_data;
  void (*function)(le_data *data);
  int flag_deleted;
  float period;
  float time_passed;
  size_t count;
  size_t limit; // stop at count == limit. 0 for infinite.
} le_timer;

typedef struct {
  size_t count;
  size_t capacity;
  le_timer *timers;
} le_timer_system;

extern le_timer_system le_timer_manager;

void le_timer_system_initialize(void);

le_timer_addr le_timer_create(void (*function)(le_data *data),
                              le_data *callback_data);

le_timer *le_timer_get(le_timer_addr timer_addr);

void le_timer_system_update(float dt);

#endif // LE_TIMER_H
