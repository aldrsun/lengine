#ifndef EVENT_H
#define EVENT_H

#include <stdint.h>
#include <stdio.h>

#include <raylib.h>

#include "address.h"
#include "custom_data.h"

#define LE_EVENT_MAX_EVENT_TYPES 256
#define LE_EVENT_QUEUE_CAPACITY 1000

// EVENT TYPES AND DATA

typedef enum {
  LE_EVENT_UNDEFINED = 0,
  LE_EVENT_MOUSE_MOVE,

  LE_EVENT_MOUSE_PRESS_L,
  LE_EVENT_MOUSE_DOWN_L,
  LE_EVENT_MOUSE_RELEASE_L,
  LE_EVENT_MOUSE_DRAG_L,

  LE_EVENT_MOUSE_PRESS_R,
  LE_EVENT_MOUSE_DOWN_R,
  LE_EVENT_MOUSE_RELEASE_R,
  LE_EVENT_MOUSE_DRAG_R,

  LE_EVENT_MOUSE_WHEEL_DRAG,
  LE_EVENT_MOUSE_WHEEL_MOVE,

  LE_EVENT_KEYBOARD,
  LE_EVENT_TEXT_INPUT,

  LE_EVENT_WINDOW_RESIZE,

  LE_EVENT_CORE_SIZE
} le_event_type;

// EVENT SYSTEM ARCHITECTURE

typedef struct {
  size_t type;
  le_data data;
} le_event;

typedef struct {
  int flag_deleted;
  void *value;
  void (*callback)(void *value, le_data *data);
} le_event_listener;

typedef struct {
  size_t count;
  size_t capacity;
  le_event_listener *listeners;
} le_event_channel;

typedef struct {
  int flag_deleted;
  size_t event_queue_count;
  le_event event_queue[LE_EVENT_QUEUE_CAPACITY];
  le_event_channel event_channels[LE_EVENT_MAX_EVENT_TYPES];
} le_event_system;

typedef struct {
  size_t count;
  size_t capacity;
  le_event_system *systems;
} le_event_system_list;

extern le_event_system_list le_event_manager;

void le_event_update();

void le_event_manager_reset();
void le_event_manager_zero_init();

le_event_system_addr le_event_system_create();
void le_event_system_remove(le_event_system_addr system_addr);
void le_event_system_reset(le_event_system *system);
void le_event_system_zero_init(le_event_system *system);

le_event_listener_addr
le_event_listener_create(le_event_channel_addr channel_addr,
                         void (*callback)(void *value, le_data *data),
                         void *value);
void le_event_listener_remove(le_event_listener_addr listener_addr);
void le_event_listener_zero_init(le_event_listener *listener);

void le_event_dispatch(le_event_channel_addr channel_addr, le_data *data);

void le_event_system_events_handle(le_event_system_addr system_addr);
void le_event_all_events_handle();

#endif // EVENT_H
