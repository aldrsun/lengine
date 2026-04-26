#ifndef RESOURCE_H
#define RESOURCE_H

#include <stdlib.h>
#include <raylib.h>

typedef struct {
  size_t label;
  Model model;
} le_resource_model;

typedef struct {
  size_t count;
  size_t capacity;
  le_resource_model *models;
} le_resource_model_list;

typedef struct {
  le_resource_model_list model_list;
  // and others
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

void le_resource_model_reserve(le_resource_system *system, size_t capacity);
void le_resource_model_load(le_resource_system *system, size_t label, const char *file);

#endif // RESOURCE_H
