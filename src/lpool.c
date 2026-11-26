#include "lpool.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "lerror.h"
#include "lmemory.h"

static inline size_t lpool_pop_unoccupied(lpool *pool) {
  size_t index = pool->unoccupied_list[pool->unoccupied_count - 1];
  pool->unoccupied_count--;
  return index;
}

void lpool_init(lpool *pool, size_t element_size) {
  // TODO :
  // elements occupied and generations have same size. they can be reduced to
  // single allocation.
  *pool = (lpool){0};
  pool->element_size = element_size;
  pool->elements = le_malloc(element_size * 1);
  pool->occupied = le_calloc(1, sizeof(uint8_t));
  pool->unoccupied_list = le_malloc(sizeof(size_t) * 1);
  pool->unoccupied_count = 0;
  pool->unoccupied_capacity = 1;
  pool->generations = le_malloc(sizeof(uint32_t) * 1);
  pool->generations[0] = 1;
  pool->capacity = 1;
  pool->count = 0;
  pool->flag_initialized = 1;
}

void lpool_reserve(lpool *pool, size_t size) {
  if (!pool->flag_initialized) {
    LE_ERROR_CRITICAL("lpool_reserve: pool is uninitialized");
    return;
  }
  if (size <= pool->capacity) {
    return;
  }
  size_t old_capacity = pool->capacity;
  size_t new_capacity = size;
  pool->elements =
      le_realloc(pool->elements, pool->element_size * new_capacity);
  pool->occupied = le_realloc(pool->occupied, sizeof(uint8_t) * new_capacity);
  memset(&pool->occupied[old_capacity], 0,
         sizeof(uint8_t) * (new_capacity - old_capacity));
  pool->generations =
      le_realloc(pool->generations, sizeof(uint32_t) * new_capacity);
  for (size_t i = old_capacity; i < new_capacity; i++) {
    pool->generations[i] = 1;
  }
  pool->capacity = new_capacity;
}

lpool_handle lpool_add(lpool *pool) {
  if (!pool->flag_initialized) {
    LE_ERROR_CRITICAL("lpool_add called on unitialized lpool");
    return (lpool_handle){0};
  }

  if (pool->unoccupied_count > 0) {
    size_t added_index = lpool_pop_unoccupied(pool);
    pool->occupied[added_index] = 1;
    memset((uint8_t *)pool->elements + (added_index * pool->element_size), 0,
           pool->element_size);
    return (lpool_handle){.index = added_index,
                          .generation = pool->generations[added_index]};
  }

  if (pool->count == pool->capacity) {
    lpool_reserve(pool, pool->capacity * 2);
  }

  size_t added_index = pool->count;
  pool->count++;
  pool->occupied[added_index] = 1;
  memset((uint8_t *)pool->elements + (added_index * pool->element_size), 0,
         pool->element_size);
  return (lpool_handle){.index = added_index,
                        .generation = pool->generations[added_index]};
}

static inline void lpool_remove_without_check(lpool *pool,
                                              lpool_handle handle) {
  pool->occupied[handle.index] = 0;
  if (++pool->generations[handle.index] == 0) {
    pool->generations[handle.index]++;
  }
  if (pool->unoccupied_count == pool->unoccupied_capacity) {
    size_t new_unoccupied_capacity = pool->unoccupied_capacity * 2;
    pool->unoccupied_capacity = new_unoccupied_capacity;
    pool->unoccupied_list = le_realloc(
        pool->unoccupied_list, sizeof(size_t) * new_unoccupied_capacity);
  }
  pool->unoccupied_list[pool->unoccupied_count] = handle.index;
  pool->unoccupied_count++;
}

void lpool_remove_if_exists(lpool *pool, lpool_handle handle) {
  if (!lpool_get(pool, handle)) {
    return;
  }

  lpool_remove_without_check(pool, handle);
}

void lpool_remove(lpool *pool, lpool_handle handle) {
  if (!lpool_get(pool, handle)) {
    LE_ERROR_CRITICAL("lpool_remove: lpool_get failed");
    return;
  }

  lpool_remove_without_check(pool, handle);
}

void lpool_clear(lpool *pool) {
  if (!pool) {
    LE_ERROR_CRITICAL("lpool_clear: pool does not exist");
    return;
  }

  if (!pool->flag_initialized) {
    return;
  }

  for (size_t i = 0; i < pool->count; i++) {
    pool->occupied[i] = 0;
    if (++pool->generations[i] == 0) {
      pool->generations[i]++;
    }
  }

  pool->count = 0;
  pool->unoccupied_count = 0;
}

void lpool_free(lpool *pool) {
  if (!pool) {
    return;
  }
  if (!pool->flag_initialized) {
    LE_ERROR_CRITICAL("lpool_free called on unitialized lpool");
    return;
  }
  if (pool->elements) {
    le_free(pool->elements);
  }
  if (pool->generations) {
    le_free(pool->generations);
  }
  if (pool->occupied) {
    le_free(pool->occupied);
  }
  if (pool->unoccupied_list) {
    le_free(pool->unoccupied_list);
  }
  *pool = (lpool){0};
}

void lpool_copy(lpool *dst, const lpool *src) {
  if (!src->flag_initialized) {
    LE_ERROR_CRITICAL("lpool_copy: source pool is uninitialized");
    return;
  }
  if (dst == src) {
    return;
  }
  if (dst->flag_initialized) {
    lpool_free(dst);
  }

  *dst = *src;
  const size_t capacity = src->capacity;
  const size_t unoccupied_capacity = src->unoccupied_capacity;
  dst->elements = le_malloc(src->element_size * capacity);
  dst->generations = le_malloc(sizeof(uint32_t) * capacity);
  dst->occupied = le_malloc(sizeof(uint8_t) * capacity);
  dst->unoccupied_list = le_malloc(sizeof(size_t) * unoccupied_capacity);
  memcpy(dst->elements, src->elements, src->element_size * capacity);
  memcpy(dst->generations, src->generations, sizeof(uint32_t) * capacity);
  memcpy(dst->occupied, src->occupied, sizeof(uint8_t) * capacity);
  memcpy(dst->unoccupied_list, src->unoccupied_list,
         sizeof(size_t) * unoccupied_capacity);
}

void lpool_sort(lpool *pool, int (*cmp)(const void *, const void *)) {
  if (!pool->flag_initialized) {
    LE_ERROR_CRITICAL("lpool_sort: pool is uninitialized");
    return;
  }

  size_t w = 0;
  for (size_t i = 0; i < pool->count; i++) {
    if (!pool->occupied[i])
      continue;
    if (w != i) // w < i, so the regions never overlap
      memcpy((uint8_t *)pool->elements + w * pool->element_size,
             (uint8_t *)pool->elements + i * pool->element_size,
             pool->element_size);
    w++;
  }

  qsort(pool->elements, w, pool->element_size, cmp);

  for (size_t i = 0; i < pool->count; i++) {
    pool->occupied[i] = (i < w);
    if (++pool->generations[i] == 0)
      pool->generations[i]++;
  }
  pool->count = w;
  pool->unoccupied_count = 0;
}
