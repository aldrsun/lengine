#include "timer.h"

#include "lerror.h"
#include "lmemory.h"

le_timer_system le_timer_manager;

le_timer_addr le_timer_create(void (*function)(le_data *data),
                              le_data *callback_data) {
  le_timer_addr timer_addr = 0;
  if (le_timer_manager.capacity <= le_timer_manager.count) {
    size_t new_capacity = le_timer_manager.capacity * 2;
    le_timer_manager.timers =
        le_realloc(le_timer_manager.timers, sizeof(le_timer) * new_capacity);
    le_timer_manager.capacity = new_capacity;
  }

  timer_addr = le_timer_manager.count;
  le_timer_manager.count++;
  le_timer *timer = &le_timer_manager.timers[timer_addr];
  timer->count = 0;
  timer->limit = 0;
  timer->flag_deleted = 0;
  timer->period = 0;
  timer->callback_data = *callback_data;
  timer->function = function;
  timer->time_passed = 0;
  return timer_addr;
}

void le_timer_system_initialize(void) {
  le_timer_manager.count = 0;
  le_timer_manager.timers = (le_timer *)le_malloc(sizeof(le_timer) * 1);
  le_timer_manager.capacity = 1;
}

le_timer *le_timer_get(le_timer_addr timer_addr) {
  if (le_timer_manager.count <= timer_addr) {
    le_error_out_of_bounds("timer system");
    le_error_critical("timer get");
  }
  return &le_timer_manager.timers[timer_addr];
}

void le_timer_system_update(float dt) {
  for (size_t i = 0; i < le_timer_manager.count; i++) {
    le_timer *timer = &le_timer_manager.timers[i];
    if (!timer->flag_deleted) {
      timer->time_passed += dt;
      if (timer->period <= timer->time_passed) {
        timer->function(&timer->callback_data);
        // callback might create a new timer so we cant trust that pointer
        // anymore.
        timer = &le_timer_manager.timers[i];
        timer->count++;
        timer->time_passed -= timer->period;
        if (timer->count == timer->limit) {
          timer->flag_deleted = 1;
        }
      }
    }
  }
}
