#ifndef RESOURCE_H
#define RESOURCE_H

#include <stdlib.h>
#include <raylib.h>

typedef struct {
  Texture2D texture;
} le_resource_texture;

typedef struct {
  size_t count;
  size_t capacity;
  le_resource_texture *textures;
} le_resource_texture_list;

typedef struct {
  Model model;
} le_resource_model;

typedef struct {
  size_t count;
  size_t capacity;
  le_resource_model *models;
} le_resource_model_list;

typedef struct {
  le_resource_model_list model_list;
  le_resource_texture_list texture_list;
} le_resource_system;

typedef struct {
  size_t count;
  size_t capacity;
  le_resource_system *systems;
} le_resource_system_list;

extern le_resource_system_list le_resource_manager;

void le_resource_manager_reset();

le_resource_system *le_resource_system_create();
void le_resource_system_free(le_resource_system *resource_system);

void le_resource_texture_reserve(le_resource_system *system, size_t capacity);
void le_resource_texture_load(le_resource_system *system, size_t label, const char *file);
void le_resource_model_reserve(le_resource_system *system, size_t capacity);
void le_resource_model_load(le_resource_system *system, size_t label, const char *file);

#endif // RESOURCE_H
