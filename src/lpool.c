#include "lpool.h"

#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "lmemory.h"
#include "lerror.h"

typedef struct {
  size_t index;
  uint8_t flag_found;
} lpool_find;

static inline lpool_find lpool_find_unoccupied(lpool *pool) {
  for (size_t i = 0; i < pool->count; i++) {
    if (!pool->occupied[i]) {
      return (lpool_find){
          .index = i,
          .flag_found = 1,
      };
    }
  }
  return (lpool_find){
      .index = 0,
      .flag_found = 0,
  };
}

void lpool_init(lpool *pool, size_t element_size) {
  *pool = (lpool) {0};
  pool->element_size = element_size;
  pool->elements = le_malloc(element_size * 1);
  pool->occupied = le_calloc(1, sizeof(uint8_t));
  pool->capacity = 1;
}

size_t lpool_add(lpool *pool) {
  lpool_find find = lpool_find_unoccupied(pool);
  if (find.flag_found) {
    pool->occupied[find.index] = 1;
    memset((uint8_t *)pool->elements + (find.index * pool->element_size), 0, pool->element_size);
    return find.index;
  }
  if (pool->capacity <= pool->count) {
    size_t old_capacity = pool->capacity;
    size_t new_capacity = old_capacity * 2;
    pool->capacity = new_capacity;
    pool->elements = le_realloc(pool->elements,
                                pool->element_size * new_capacity);
    pool->occupied = le_realloc(pool->occupied,
                                sizeof(uint8_t) * new_capacity);
    memset(&pool->occupied[old_capacity], 0, sizeof(uint8_t) * (new_capacity - old_capacity));
  }
  size_t added_index = pool->count;
  pool->occupied[added_index] = 1;
  memset((uint8_t *)pool->elements + (added_index * pool->element_size), 0, pool->element_size);
  pool->count++;
  return added_index;
}

void *lpool_get(lpool *pool, size_t index) {
  if (pool->count <= index) {
    le_error_critical("called lpool_get on index >= count");
    return NULL;
  }
  if (pool->occupied[index]) {
    return (uint8_t *)pool->elements + (pool->element_size * index);
  } else {
    le_error_critical("called lpool_get on unoccupied element");
    return NULL;
  }
}

void lpool_remove(lpool *pool, size_t index) {
  if (pool->count <= index) {
    le_error_critical("called lpool_remove on index >= count");
    return;
  }
  if (!pool->occupied[index]) {
    le_error_critical("double remove on lpool");
    return;
  }
  pool->occupied[index] = 0;
}

void lpool_free(lpool *pool) {
  if (pool) {
    if (pool->elements) {
      le_free(pool->elements);
    }
    if (pool->occupied) {
      le_free(pool->occupied);
    }
    *pool = (lpool){0};
  }
}
