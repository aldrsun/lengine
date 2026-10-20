#ifndef LE_TIMER_H
#define LE_TIMER_H

#include <stdlib.h>

#include "address.h"
#include "custom_data.h"
#include "lerror.h"
#include "lpool.h"

/*
  each callback fires at most once per frame
    missed fires dropped

  limit = 0 for infinite

  period = 0 for exactly once a frame

  timer callbacks
    should not call le_timer_manager_reset
    should not call le_timer_system_update
    should not change callback_data without using the *ptr they are given
 */

typedef struct {
  le_data callback_data;
  void (*callback)(le_data *data);
  float period;
  float time_passed;
  size_t count;
  size_t limit;
  uint32_t created_at_update;
} le_timer;

typedef struct {
  void (*callback)(le_data *data);
  le_data *callback_data;
  float period;
  size_t limit;
} le_timer_create_data;

typedef struct {
  lpool pool_timer;
  uint32_t update_counter;
} le_timer_system;

typedef struct {
  lpool pool_timer_system;
  uint8_t flag_in_update;
} le_timer_system_list;

extern le_timer_system_list le_timer_manager;
void le_timer_manager_reset(void);

le_timer_system_addr le_timer_system_create(void);
void le_timer_system_remove(le_timer_system_addr system_addr);

le_timer_addr le_timer_create(le_timer_system_addr system_addr,
                              le_timer_create_data *timer_create_data);
void le_timer_remove(le_timer_addr timer_addr);

void le_timer_system_update(le_timer_system_addr timer_system_addr, float dt);

// { STATIC INLINES
static inline le_timer_system *
le_timer_system_get(le_timer_system_addr system_addr) {
  return (le_timer_system *)lpool_get(&le_timer_manager.pool_timer_system,
                                      system_addr);
}

static inline le_timer_system *le_timer_system_get_at(size_t index) {
  return (le_timer_system *)lpool_get_at(&le_timer_manager.pool_timer_system,
                                         index);
}

static inline le_timer_system *le_timer_system_get_at_ptr(size_t index) {
  return (le_timer_system *)lpool_get_at_ptr(
      &le_timer_manager.pool_timer_system, index);
}

static inline le_timer *le_timer_get(le_timer_addr timer_addr) {
  le_timer_system *timer_system = (le_timer_system *)lpool_get(
      &le_timer_manager.pool_timer_system, timer_addr.timer_system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL("le_timer_get: timer_system does not exist");
    return NULL;
  }
  return (le_timer *)lpool_get(&timer_system->pool_timer, timer_addr.timer);
}

static inline le_timer *le_timer_get_at(le_timer_addr timer_addr) {
  le_timer_system *timer_system = (le_timer_system *)lpool_get(
      &le_timer_manager.pool_timer_system, timer_addr.timer_system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL("le_timer_get_at: timer_system does not exist");
    return NULL;
  }
  return (le_timer *)lpool_get_at(&timer_system->pool_timer,
                                  timer_addr.timer.index);
}
// } STATIC INLINES

#endif // LE_TIMER_H
