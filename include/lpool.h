#ifndef LPOOL_H
#define LPOOL_H

#include <stdlib.h>
#include <stdint.h>

typedef struct {
  size_t count;
  size_t capacity;
  size_t element_size;
  void *elements;
  uint8_t *occupied;
} lpool;

void lpool_init(lpool *pool, size_t element_size);
size_t lpool_add(lpool *pool);
void *lpool_get(lpool *pool, size_t index);
void lpool_remove(lpool *pool, size_t index);
void lpool_free(lpool *pool);
#endif
