#ifndef LERROR_H
#define LERROR_H

#include <stdlib.h>

#define LE_DECLARE_CRITICAL_ERROR_FUNC(name) void name(void)
#define LE_DEFINE_CRITICAL_ERROR_FUNC(name, message)                           \
  void name(void) {                                                            \
    TraceLog(LOG_ERROR, "%s", message);                                        \
    abort();                                                                   \
  }

#define LE_DECLARE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(name)                    \
  void name(const char *msg)
#define LE_DEFINE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(name, msg_sfx)            \
  void name(const char *msg) {                                                 \
    TraceLog(LOG_ERROR, "%s " #msg_sfx, msg);                                  \
    abort();                                                                   \
  }

#define LE_DECLARE_ERROR_FUNC(name) void name(void)
#define LE_DEFINE_ERROR_FUNC(name, message)                                    \
  void name(void) { TraceLog(LOG_ERROR, "%s", message); }

#define LE_DECLARE_ERROR_FUNC_CUSTOM_MESSAGE(name) void name(const char *msg)
#define LE_DEFINE_ERROR_FUNC_CUSTOM_MESSAGE(name, msg_sfx)                     \
  void name(const char *msg) { TraceLog(LOG_ERROR, "%s " #msg_sfx, msg); }

// C function errors

LE_DECLARE_CRITICAL_ERROR_FUNC(le_error_malloc_null);
LE_DECLARE_CRITICAL_ERROR_FUNC(le_error_calloc_null);
LE_DECLARE_CRITICAL_ERROR_FUNC(le_error_realloc_null);
LE_DECLARE_CRITICAL_ERROR_FUNC(le_error_free_null);

// Lengine specific errors
LE_DECLARE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(le_error_critical);
LE_DECLARE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(le_error_critical_file);

LE_DECLARE_ERROR_FUNC_CUSTOM_MESSAGE(le_error_out_of_bounds);
LE_DECLARE_ERROR_FUNC_CUSTOM_MESSAGE(le_error_not_found);

LE_DECLARE_ERROR_FUNC(le_error_event_queue_overflow);

#endif // LERROR_H
