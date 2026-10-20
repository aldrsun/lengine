#ifndef LE_CONTAINER_H
#define LE_CONTAINER_H

#include "lerror.h"

#define LE_BOUNDS_CHECK(condition, type_name, func_name)                       \
  do {                                                                         \
    if (condition) {                                                           \
      le_error_out_of_bounds(type_name);                                       \
      LE_ERROR_CRITICAL(func_name);                                            \
    }                                                                          \
  } while (0)
#else
#define LE_BOUNDS_CHECK(condition, type_name, func_name)

#endif // LE_CONTAINER_H
