#include "lmemory.h"

#include <stdlib.h>

#include "lerror.h"

void *le_malloc(size_t size) {
  void *tmp = malloc(size);
  if (tmp) {
    return tmp;
  } else {
    le_error_malloc_null();
    abort();
  }
}

void *le_realloc(void *ptr, size_t size) {
  void *tmp = realloc(ptr, size);
  if (tmp) {
    return tmp;
  } else {
    le_error_realloc_null();
    abort();
  }
}
