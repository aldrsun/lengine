#ifndef CONTAINER_H
#define CONTAINER_H

#ifdef LE_DEBUG
#define LE_BOUNDS_CHECK(condition, type_name, func_name)                       \
  do {                                                                         \
    if (condition) {                                                           \
      le_error_out_of_bounds(type_name);                                       \
      le_error_critical(func_name);                                            \
    }                                                                          \
  } while (0)
#else
#define LE_BOUNDS_CHECK(condition, type_name, func_name)
#endif // LE_DEBUG

#endif // CONTAINER_H
