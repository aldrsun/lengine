#include "timer.h"

#include <math.h>

#include "lerror.h"

le_timer_system_list le_timer_manager;

void le_timer_manager_reset(void) {
  if (le_timer_manager.flag_in_update) {
    LE_ERROR_CRITICAL(
        "le_timer_manager_reset: timer callbacks cant reset timer_manager");
    return;
  }

  if (!le_timer_manager.pool_timer_system.flag_initialized)
    return;

  // manager reset restarts generations but we will trust users will handle that
  // correctly.
  size_t timer_system_count = le_timer_manager.pool_timer_system.count;
  for (size_t system_index = 0; system_index < timer_system_count;
       system_index++) {
    le_timer_system *timer_system = le_timer_system_get_at(system_index);
    if (timer_system) {
      lpool_free(&timer_system->pool_timer);
    }
  }
  if (le_timer_manager.pool_timer_system.flag_initialized) {
    lpool_free(&le_timer_manager.pool_timer_system);
  }
}

le_timer_system_addr le_timer_system_create(void) {
  if (!le_timer_manager.pool_timer_system.flag_initialized) {
    lpool_init(&le_timer_manager.pool_timer_system, sizeof(le_timer_system));
  }
  le_timer_system_addr new_timer_system_addr =
      lpool_add(&le_timer_manager.pool_timer_system);

  le_timer_system *new_timer_system = (le_timer_system *)lpool_get(
      &le_timer_manager.pool_timer_system, new_timer_system_addr);

  lpool_init(&new_timer_system->pool_timer, sizeof(le_timer));
  new_timer_system->update_counter = 0;

  return new_timer_system_addr;
}

void le_timer_system_remove(le_timer_system_addr system_addr) {
  le_timer_system *timer_system = le_timer_system_get(system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL(
        "le_timer_system_remove: tried to remove unexisting timer_system");
    return;
  }
  lpool_free(&timer_system->pool_timer);
  lpool_remove(&le_timer_manager.pool_timer_system, system_addr);
}

le_timer_addr le_timer_create(le_timer_system_addr system_addr,
                              le_timer_create_data *timer_create_data) {
  le_timer_system *timer_system = (le_timer_system *)lpool_get(
      &le_timer_manager.pool_timer_system, system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL("le_timer_create: timer_system does not exist");
    return (le_timer_addr){0};
  }
  if (!timer_create_data) {
    LE_ERROR_CRITICAL("le_timer_create: timer_create_data cannot be NULL");
    return (le_timer_addr){0};
  }
  if (!timer_create_data->callback || !timer_create_data->callback_data) {
    LE_ERROR_CRITICAL(
        "le_timer_create: callback and callback_data cant be NULL");
    return (le_timer_addr){0};
  }

  if (!(timer_create_data->period >= 0.0f)) {
    LE_ERROR_CRITICAL("le_timer_create: period cant be negative");
    return (le_timer_addr){0};
  }

  lpool_handle new_timer_handle = lpool_add(&timer_system->pool_timer);
  le_timer_addr new_timer_addr = (le_timer_addr){
      .timer_system_addr = system_addr,
      .timer = new_timer_handle,
  };

  le_timer *timer = lpool_get(&timer_system->pool_timer, new_timer_handle);
  if (!timer) {
    LE_ERROR_CRITICAL(
        "le_timer_create: problem using lpool_get with newly added timer");
    return (le_timer_addr){0};
  }

  timer->count = 0;
  timer->time_passed = 0;
  timer->limit = timer_create_data->limit;
  timer->period = timer_create_data->period;
  timer->callback = timer_create_data->callback;
  timer->callback_data = *timer_create_data->callback_data;
  timer->created_at_update = timer_system->update_counter;

  return new_timer_addr;
}

void le_timer_remove(le_timer_addr timer_addr) {
  le_timer_system *timer_system = lpool_get(&le_timer_manager.pool_timer_system,
                                            timer_addr.timer_system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL("le_timer_remove: timer_system does not exist");
    return;
  }

  if (!lpool_get(&timer_system->pool_timer, timer_addr.timer)) {
    LE_ERROR_CRITICAL("le_timer_remove: timer does not exist");
    return;
  }

  lpool_remove(&timer_system->pool_timer, timer_addr.timer);
}

void le_timer_system_update(le_timer_system_addr timer_system_addr, float dt) {
  le_timer_system *timer_system = (le_timer_system *)lpool_get(
      &le_timer_manager.pool_timer_system, timer_system_addr);
  if (!timer_system) {
    LE_ERROR_CRITICAL("le_timer_system_update: timer_system does not exist");
    return;
  }

  if (le_timer_manager.flag_in_update) {
    LE_ERROR_CRITICAL("le_timer_system_update: we said timer callbacks should "
                      "NOT call le_timer_system_update");
    return;
  }

  le_timer_manager.flag_in_update = 1;
  timer_system->update_counter++;

  for (size_t i = 0; i < timer_system->pool_timer.count; i++) {
    le_timer *timer = le_timer_get_at(timer_system, i);
    if (!timer) {
      continue;
    }
    if (timer->created_at_update == timer_system->update_counter) {
      continue;
    }

    timer->time_passed += dt;
    if (timer->period <= timer->time_passed) {
      lpool_handle handle_timer = lpool_handle_at(&timer_system->pool_timer, i);

      // if callback creates a timer triggering realloc,
      // &timer->callback_data dangles, rest of the callback. so we use a local
      // copy instead
      le_data local_callback_data = timer->callback_data;
      timer->callback(&local_callback_data);
      timer_system = le_timer_system_get(timer_system_addr);
      if (!timer_system) { // callback removed this system
        break;
      }
      timer = lpool_get(&timer_system->pool_timer, handle_timer);
      if (!timer) { // callback removed this timer
        continue;
      }
      // copy that because a callback might change its data for later use...
      timer->callback_data = local_callback_data;
      timer->count++;
      timer->time_passed -= timer->period;
      // if time_passed > 2*period, at the start, keep just one and drop the
      // rest
      if (timer->period == 0.0f) {
        timer->time_passed = 0.0f;
      } else if (timer->time_passed > timer->period) {
        timer->time_passed = fmodf(timer->time_passed, timer->period);
      }
      if (timer->limit && timer->limit <= timer->count) {
        le_timer_remove((le_timer_addr){.timer_system_addr = timer_system_addr,
                                        .timer = handle_timer});
      }
    }
  }

  le_timer_manager.flag_in_update = 0;
}
