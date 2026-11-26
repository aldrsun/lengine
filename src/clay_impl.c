/*
 * clay_impl.c - Clay's implementation (clay.h is a single-header library:
 * exactly one .c file defines CLAY_IMPLEMENTATION before including it).
 *
 * Clay is third-party code: its own warnings under -Wall -Wextra are
 * silenced here only.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wstrict-prototypes"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#pragma GCC diagnostic pop
