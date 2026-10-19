#ifndef LE_ANIMATION_H
#define LE_ANIMATION_H

#include <stdlib.h>
#include <string.h>

#include <raylib.h>

#include "address.h"
#include "lpool.h"

#define LE_ANIMATION_ON_FINISH_DATA_SIZE 64
#define LE_ANIMATION_MAX_DATA_SIZE 128

typedef enum {
  LE_ANIMATION_UNDEFINED,
  LE_ANIMATION_UI,
  LE_ANIMATION_PHYSICS,
} le_animation_type;

typedef struct {
  Vector2 move;
  float delay;
  float duration;
} le_animation_ui_move_create_data;

typedef struct {
  Vector2 speed;
  le_ui_element_addr element_addr;
} le_animation_ui_move;

typedef struct {
  le_animation_type type;
  float delay;
  float duration_left;
  int flag_paused;
  int flag_finished;
  union {
    le_animation_ui_move ui_move;
  };
} le_animation;

typedef struct {
  lpool pool_animation;
} le_animation_system;

typedef struct {
  lpool pool_animation_system;
} le_animation_system_list;

extern le_animation_system_list le_animation_manager;
void le_animation_manager_reset(void);

le_animation_system_addr le_animation_system_create(void);
void le_animation_system_remove(le_animation_system_addr animation_system_addr);
void le_animation_system_reset(le_animation_system_addr animation_system_addr);

void le_animation_system_update_animations(
    le_animation_system_addr animation_system_addr, float dt);
void le_animation_update_ui_move(le_animation *animation, float dt);

void le_animation_reserve(le_animation_system_addr animation_system_addr,
                          size_t count);
le_animation_addr
le_animation_create(le_animation_system_addr animation_system_addr);
void le_animation_remove_if_exists(le_animation_addr animation_addr);
void le_animation_remove(le_animation_addr animation_addr);

le_animation_addr
le_animation_create_ui_move(le_animation_system_addr animation_system_addr,
                            le_animation_ui_move_create_data *animation_data,
                            le_ui_element_addr element_addr);
void le_animation_ui_on_finish(le_ui_element_addr element_addr,
                               le_animation_addr animation_addr);

void le_animation_pause(le_animation_addr animation_addr);
void le_animation_continue(le_animation_addr animation_addr);
void le_animation_finish(le_animation_addr animation_addr);

// { STATIC INLINES
static inline le_animation_system *
le_animation_system_get(le_animation_system_addr animation_system_addr) {
  return (le_animation_system *)lpool_get(
      &le_animation_manager.pool_animation_system, animation_system_addr);
}

static inline le_animation_system *
le_animation_system_get_at(size_t animation_index) {
  return (le_animation_system *)lpool_get_at(
      &le_animation_manager.pool_animation_system, animation_index);
}

static inline le_animation *le_animation_get(le_animation_addr animation_addr) {
  le_animation_system *animation_system = (le_animation_system *)lpool_get(
      &le_animation_manager.pool_animation_system,
      animation_addr.animation_system_addr);
  if (!animation_system) {
    return NULL;
  }
  return (le_animation *)lpool_get(&animation_system->pool_animation,
                                   animation_addr.animation);
}

static inline le_animation *
le_animation_get_at(le_animation_system *animation_system,
                    size_t animation_index) {
  return (le_animation *)lpool_get_at(&animation_system->pool_animation,
                                      animation_index);
}

static inline int
le_animation_is_equal_animation_addr(le_animation_addr *addr1,
                                     le_animation_addr *addr2) {
  return lpool_handle_equal(addr1->animation_system_addr,
                            addr2->animation_system_addr) &&
         lpool_handle_equal(addr1->animation, addr2->animation);
}

// } STATIC INLINES

#endif // LE_ANIMATION_H
