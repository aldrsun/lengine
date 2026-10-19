#ifndef LPOOL_H
#define LPOOL_H

#include <stdint.h>
#include <stdlib.h>

#include "address.h"
#include "lerror.h"

typedef struct {
  size_t count;
  size_t capacity;
  size_t element_size;
  void *elements;
  uint32_t *generations;
  uint8_t *occupied;
  size_t *unoccupied_list;
  size_t unoccupied_count;
  size_t unoccupied_capacity;
  uint8_t flag_initialized;
} lpool;

void lpool_init(lpool *pool, size_t element_size);
void lpool_reserve(lpool *pool, size_t size);
lpool_handle lpool_add(lpool *pool);
void lpool_remove_if_exists(lpool *pool, lpool_handle handle);
void lpool_remove(lpool *pool, lpool_handle handle);
void lpool_clear(lpool *pool);
void lpool_free(lpool *pool);

// { STATIC INLINES
static inline lpool_handle lpool_handle_at(lpool *pool, size_t index) {
  return (lpool_handle){
      .index = index,
      .generation = pool->generations[index],
  };
}

static inline void *lpool_get(lpool *pool, lpool_handle handle) {
  if (!pool->flag_initialized || pool->count <= handle.index ||
      pool->generations[handle.index] != handle.generation ||
      !pool->occupied[handle.index]) {
    return NULL;
  }
  return (uint8_t *)pool->elements + (pool->element_size * handle.index);
}

static inline void *lpool_get_ptr(lpool *pool, lpool_handle handle) {
  if (!pool->flag_initialized || pool->count <= handle.index ||
      pool->generations[handle.index] != handle.generation) {
    le_error_critical("lpool_get_ptr: pool uninitialized or handle.index >= "
                      "pool->count or generation mismatch ");
    return NULL;
  }
  return (uint8_t *)pool->elements + (pool->element_size * handle.index);
}

static inline void *lpool_get_at(lpool *pool, size_t index) {
  if (!pool->flag_initialized || pool->count <= index) {
    le_error_critical(
        "lpool_get_at: pool uninitialized or handle.index >= pool->count ");
    return NULL;
  }
  if (!pool->occupied[index]) {
    return NULL;
  }
  return (uint8_t *)pool->elements + (pool->element_size * index);
}

static inline void *lpool_get_at_ptr(lpool *pool, size_t index) {
  if (!pool->flag_initialized || pool->count <= index) {
    le_error_critical(
        "lpool_get_at_ptr: pool uninitialized or index >= pool->count ");
    return NULL;
  }
  return (uint8_t *)pool->elements + (pool->element_size * index);
}

static inline int lpool_handle_equal(lpool_handle a, lpool_handle b) {
  return (a.index == b.index) && (a.generation == b.generation);
}

static inline int lpool_handle_is_null(lpool_handle handle) {
  return handle.generation == 0;
}
// } STATIC INLINES
#endif
