#include "event.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "container.h"
#include "lmemory.h"

le_event_system_list le_event_manager = {
    .capacity = 0,
    .count = 0,
    .systems = NULL,
};

void le_event_manager_reset(void) {
  if (le_event_manager.systems) {
    for (size_t i = 0; i < le_event_manager.count; i++) {
      le_event_system_reset(&le_event_manager.systems[i]);
    }
    free(le_event_manager.systems);
    le_event_manager.systems = NULL;
  }
  le_event_manager_zero_init();
}

void le_event_manager_zero_init(void) {
  le_event_manager = (le_event_system_list){
      .capacity = 0,
      .count = 0,
      .systems = NULL,
  };
}

le_event_system_addr le_event_system_create(void) {
  if (!le_event_manager.systems) {
    le_event_manager.systems =
        (le_event_system *)le_malloc(sizeof(le_event_system) * 1);
    le_event_manager.capacity = 1;
    le_event_manager.count = 0;
  }

  for (size_t i = 0; i < le_event_manager.count; i++) {
    if (le_event_manager.systems[i].flag_deleted) {
      le_event_system_reset(&le_event_manager.systems[i]);
      le_event_system_zero_init(&le_event_manager.systems[i]);
      return i;
    }
  }

  if (le_event_manager.capacity <= le_event_manager.count) {
    size_t new_capacity = le_event_manager.capacity * 2;
    le_event_manager.systems = (le_event_system *)le_realloc(
        le_event_manager.systems, sizeof(le_event_system) * new_capacity);
    le_event_manager.capacity = new_capacity;
  }

  size_t system_new_index = le_event_manager.count;
  le_event_system *sys = &le_event_manager.systems[le_event_manager.count];
  le_event_manager.count++;
  le_event_system_zero_init(sys);

  return system_new_index;
}

void le_event_system_remove(le_event_system_addr system_addr) {
  le_event_manager.systems[system_addr].flag_deleted = 1;
}

void le_event_system_reset(le_event_system *system) {
  for (size_t j = 0; j < LE_EVENT_MAX_EVENT_TYPES; j++) {
    if (system->event_channels[j].listeners) {
      system->event_channels[j].count = 0;
      system->event_channels[j].capacity = 0;
      if (system->event_channels[j].listeners) {
        free(system->event_channels[j].listeners);
        system->event_channels[j].listeners = NULL;
      }
    }
  }
}

void le_event_system_zero_init(le_event_system *system) {
  *system = (le_event_system){
      .flag_deleted = 0,
      .event_queue_count = 0,
  };
  for (size_t i = 0; i < LE_EVENT_MAX_EVENT_TYPES; i++) {
    system->event_channels[i].count = 0;
    system->event_channels[i].capacity = 0;
    system->event_channels[i].listeners = NULL;
  }
}

le_event_listener_addr
le_event_listener_create(le_event_channel_addr channel_addr,
                         void (*callback)(void *value, le_data *data),
                         void *value) {
  le_event_listener_addr addr = {.system_index = channel_addr.system_index,
                                 .channel_index = channel_addr.channel_index};

#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_event_manager.count <= channel_addr.system_index,
                  "event_system", "event_listener_create");
  LE_BOUNDS_CHECK(LE_EVENT_MAX_EVENT_TYPES <= channel_addr.channel_index,
                  "event_channel", "event_listener_create");
#endif // LE_DEBUG

  le_event_channel *ec = &le_event_manager.systems[channel_addr.system_index]
                              .event_channels[channel_addr.channel_index];
  for (size_t i = 0; i < ec->count; i++) {
    if (ec->listeners[i].flag_deleted) {
      le_event_listener *listener = &ec->listeners[i];
      le_event_listener_zero_init(listener);
      listener->callback = callback;
      listener->value = value;
      addr.listener_index = i;
      return addr;
    }
  }

  size_t lcount = ec->count;
  ec->count++;

  if (ec->capacity <= lcount) {
    size_t new_capacity = ec->capacity * 2;
    if (new_capacity == 0) {
      new_capacity = 1;
      ec->listeners = (le_event_listener *)le_malloc(sizeof(le_event_listener) *
                                                     new_capacity);

    } else {
      ec->listeners = (le_event_listener *)le_realloc(
          ec->listeners, sizeof(le_event_listener) * new_capacity);
    }
    ec->capacity = new_capacity;
  }

  le_event_listener *listener = &ec->listeners[lcount];
  le_event_listener_zero_init(listener);
  listener->callback = callback;
  listener->value = value;
  addr.listener_index = lcount;
  return addr;
}

void le_event_listener_remove(le_event_listener_addr addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_event_manager.count <= addr.system_index, "event_system",
                  "event_listener_remove");
  LE_BOUNDS_CHECK(LE_EVENT_MAX_EVENT_TYPES <= addr.channel_index,
                  "event_channel", "event_listener_remove");
  LE_BOUNDS_CHECK(le_event_manager.systems[addr.system_index]
                          .event_channels[addr.channel_index]
                          .count <= addr.listener_index,
                  "event_listener", "event_listener_remove");
#endif // LE_DEBUG

  le_event_manager.systems[addr.system_index]
      .event_channels[addr.channel_index]
      .listeners[addr.listener_index]
      .flag_deleted = 1;
}

void le_event_listener_zero_init(le_event_listener *listener) {
  *listener = (le_event_listener){
      .flag_deleted = 0,
      .callback = NULL,
  };
}

void le_event_system_events_handle(le_event_system_addr system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_event_manager.count <= system_addr, "event_system",
                  "event_system_events_handle");
#endif // LE_DEBUG
  le_event_system *sys = &le_event_manager.systems[system_addr];
  if (sys->flag_deleted)
    return;
  size_t event_queue_count = sys->event_queue_count;
  for (size_t ievent = 0; ievent < event_queue_count; ievent++) {
    sys = &le_event_manager.systems[system_addr];
    le_event_type type = sys->event_queue[ievent].type;
    le_event_channel *ec = &sys->event_channels[type];
    for (size_t ilistener = 0; ilistener < ec->count; ilistener++) {
      if (!ec->listeners[ilistener].flag_deleted) {
        ec->listeners[ilistener].callback(ec->listeners[ilistener].value,
                                          &sys->event_queue[ievent].data);
      }
    }
    if (type < LE_EVENT_CORE_SIZE)
      continue;
    if (sys->event_queue[ievent].data.custom_data.flag_free)
      free(sys->event_queue[ievent].data.custom_data.ptr);
  }

  sys = &le_event_manager.systems[system_addr];
  if (sys->event_queue_count < event_queue_count) {
    // a listener re-created this system, its queue is already empty
    // probably it will change when event is rewritten using lpool
    return;
  }
  size_t remaining_count = sys->event_queue_count - event_queue_count;
  memmove(sys->event_queue, sys->event_queue + event_queue_count,
          sizeof(le_event) * remaining_count);
  sys->event_queue_count = remaining_count;
}

void le_event_handle_all_events(void) {
  for (size_t sindex = 0; sindex < le_event_manager.count; sindex++) {
    le_event_system_events_handle(sindex);
  }
}

void le_event_dispatch(le_event_channel_addr channel_addr, le_data *data) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_event_manager.count <= channel_addr.system_index,
                  "event_system", "event_dispatch");
  LE_BOUNDS_CHECK(LE_EVENT_MAX_EVENT_TYPES <= channel_addr.channel_index,
                  "event_channel", "event_dispatch");
#endif // LE_DEBUG
  le_event_system *sys = &le_event_manager.systems[channel_addr.system_index];
  if (LE_EVENT_QUEUE_CAPACITY <= sys->event_queue_count) {
    le_error_event_queue_overflow();
    return;
  }
  sys->event_queue[sys->event_queue_count].type = channel_addr.channel_index;

  if (LE_EVENT_CORE_SIZE <= channel_addr.channel_index) {
    if (data) {
      sys->event_queue[sys->event_queue_count].data.custom_data =
          data->custom_data;
    } else {
      sys->event_queue[sys->event_queue_count].data =
          (le_data)(le_data_custom_data){NULL, 0};
    }
  } else {
    switch (channel_addr.channel_index) {
    case LE_EVENT_MOUSE_MOVE:
    case LE_EVENT_MOUSE_DRAG_L:
    case LE_EVENT_MOUSE_DRAG_R:
    case LE_EVENT_MOUSE_WHEEL_DRAG:
      sys->event_queue[sys->event_queue_count].data.mouse_move =
          data->mouse_move;
      break;
    case LE_EVENT_MOUSE_PRESS_L:
    case LE_EVENT_MOUSE_PRESS_R:
    case LE_EVENT_MOUSE_DOWN_L:
    case LE_EVENT_MOUSE_DOWN_R:
    case LE_EVENT_MOUSE_RELEASE_L:
    case LE_EVENT_MOUSE_RELEASE_R:
      sys->event_queue[sys->event_queue_count].data =
          (le_data)data->mouse_position;
      break;
    case LE_EVENT_MOUSE_WHEEL_MOVE:
      sys->event_queue[sys->event_queue_count].data =
          (le_data)data->mouse_wheel_move;
      break;
    case LE_EVENT_KEYBOARD:
      sys->event_queue[sys->event_queue_count].data.keydown = data->keydown;
      break;
    case LE_EVENT_TEXT_INPUT:
      sys->event_queue[sys->event_queue_count].data.text = data->text;
      break;
    case LE_EVENT_WINDOW_RESIZE:
      sys->event_queue[sys->event_queue_count].data.window_resize =
          data->window_resize;
      break;
    }
  }
  sys->event_queue_count++;
}
