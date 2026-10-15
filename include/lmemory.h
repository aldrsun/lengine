#ifndef LMEMORY_H
#define LMEMORY_H

#include <stddef.h>

void *le_malloc(size_t size);

void *le_realloc(void *ptr, size_t size);

#endif // LMEMORY_H
