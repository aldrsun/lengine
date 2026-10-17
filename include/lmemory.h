#ifndef LMEMORY_H
#define LMEMORY_H

#include <stddef.h>

void *le_malloc(size_t size);

void *le_calloc(size_t num, size_t size);

void *le_realloc(void *ptr, size_t size);

void le_free(void *ptr);

#endif // LMEMORY_H
