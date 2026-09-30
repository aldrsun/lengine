#ifndef LE_FILE_H
#define LE_FILE_H

#include <stdio.h>

void le_fread(void *restrict ptr, size_t size,
              size_t n, FILE *restrict stream);
void le_fwrite(const void *restrict ptr, size_t size,
               size_t n, FILE *restrict s);

#endif
