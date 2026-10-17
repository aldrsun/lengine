#include "lerror.h"

#include <raylib.h>

// C function errors

LE_DEFINE_CRITICAL_ERROR_FUNC(le_error_malloc_null, "malloc returned null")
LE_DEFINE_CRITICAL_ERROR_FUNC(le_error_calloc_null, "calloc returned null")
LE_DEFINE_CRITICAL_ERROR_FUNC(le_error_realloc_null, "realloc returned null")
LE_DEFINE_CRITICAL_ERROR_FUNC(le_error_free_null, "free called with null")

// Lengine specific errors
LE_DEFINE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(le_error_critical,
                                             "critical error")
LE_DEFINE_CRITICAL_ERROR_FUNC_CUSTOM_MESSAGE(le_error_critical_file,
                                             "critical error: file")

LE_DEFINE_ERROR_FUNC_CUSTOM_MESSAGE(le_error_out_of_bounds, "out of bounds")
LE_DEFINE_ERROR_FUNC_CUSTOM_MESSAGE(le_error_not_found, "not found")

LE_DEFINE_ERROR_FUNC(le_error_event_queue_overflow, "event queue overflow")
