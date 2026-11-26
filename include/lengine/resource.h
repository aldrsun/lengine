#ifndef LE_RESOURCE_H
#define LE_RESOURCE_H

#include <stdint.h>
#include <stdlib.h>

#include <raylib.h>

#include "address.h"

typedef struct {
  Texture2D texture;
  uint8_t flag_is_loaded;
} le_resource_texture;

typedef struct {
  size_t capacity;
  le_resource_texture *textures;
} le_resource_texture_list;

typedef struct {
  Font font;
  uint8_t flag_is_loaded;
  uint8_t flag_is_default_font;
} le_resource_font;

typedef struct {
  size_t capacity;
  le_resource_font *fonts;
} le_resource_font_list;

typedef struct {
  le_resource_texture_list texture_list;
  le_resource_font_list font_list;
} le_resource_system;

typedef struct {
  size_t count;
  size_t capacity;
  le_resource_system *systems;
} le_resource_system_list;

extern le_resource_system_list le_resource_manager;

void le_resource_manager_reset(void);

le_resource_system_addr le_resource_system_create(void);
void le_resource_system_free(le_resource_system_addr system_addr);

void le_resource_texture_reserve(le_resource_system_addr system_addr,
                                 size_t capacity);
void le_resource_texture_load(le_resource_system_addr system_addr, size_t label,
                              const char *file);
void le_resource_font_reserve(le_resource_system_addr system_addr,
                              size_t capacity);
void le_resource_font_load(le_resource_system_addr system_addr, size_t label,
                           const char *file);
void le_resource_model_reserve(le_resource_system_addr system_addr,
                               size_t capacity);
void le_resource_model_load(le_resource_system_addr system_addr, size_t label,
                            const char *file);

#endif // LE_RESOURCE_H
