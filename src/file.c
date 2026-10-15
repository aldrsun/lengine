#include "file.h"

#include <raylib.h>

#include "lerror.h"

void le_fread(void *restrict ptr, size_t size, size_t n,
              FILE *restrict stream) {
  size_t r = fread(ptr, size, n, stream);
  if (r > 0) {
    return;
  } else if (ferror(stream)) {
    perror("fread error.");
    le_error_critical_file("Error while reading the file");
  } else if (feof(stream)) {
    TraceLog(LOG_DEBUG,
             "Reached the end of the file unexpectedly. Read %zu bytes.", r);
    le_error_critical_file("Error while reading the file");
  }
}

void le_fwrite(const void *restrict ptr, size_t size, size_t n,
               FILE *restrict s) {
  size_t w = fwrite(ptr, size, n, s);
  if (w < n) {
    perror("fwrite error.");
    le_error_critical_file("Error while writing to file");
  }
}
