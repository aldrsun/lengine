#include "resource.h"
#include "lengine.h"

#include <raylib.h>

le_resource_system_list le_resource_manager;

void le_resource_manager_reset() {
  if (le_resource_manager.systems) {
    for (size_t i = 0; i < le_resource_manager.count; i ++) {
      le_resource_system_free(&le_resource_manager.systems[i]);
    }
    free(le_resource_manager.systems);
  }

  le_resource_manager.systems = le_malloc(sizeof(le_resource_system_list) * 1);
  le_resource_manager.capacity = 1;
  le_resource_manager.count = 0;
}

le_resource_system *le_resource_system_create() {
  if (!le_resource_manager.systems) {
    le_resource_manager_reset();
  }

  if (le_resource_manager.capacity <= le_resource_manager.count) {
    size_t new_capacity = le_resource_manager.capacity * 2;
    le_resource_manager.systems = le_realloc(le_resource_manager.systems, sizeof(le_resource_system) * 1);
    le_resource_manager.capacity = new_capacity;
  }

  le_resource_system *sys = &le_resource_manager.systems[le_resource_manager.count];
  le_resource_manager.count ++;
  sys->texture_list.count = 0;
  sys->texture_list.textures = le_malloc(sizeof(le_resource_texture) * 1);
  sys->texture_list.capacity = 1;
  sys->model_list.count = 0;
  sys->model_list.models = le_malloc(sizeof(le_resource_model) * 1);
  sys->model_list.capacity = 1;
  return sys;
}

void le_resource_system_free(le_resource_system *resource_system) {
  for (size_t i = 0; i < resource_system->model_list.count; i ++) {
    UnloadModel(resource_system->model_list.models[i].model);
  }
  free(resource_system->model_list.models);
  for (size_t i = 0; i < resource_system->texture_list.count; i ++) {
    UnloadTexture(resource_system->texture_list.textures[i].texture);
  }
  free(resource_system->texture_list.textures);
  free(resource_system);
}

void le_resource_texture_reserve(le_resource_system *system, size_t capacity) {
  if(!system) {
    le_error_not_found("resource system");
    return;
  }
  if (capacity <= system->texture_list.capacity) {
    return;
  }

  system->texture_list.textures = (le_resource_texture*) le_realloc(
                                                                    system->texture_list.textures,
                                                                    sizeof(le_resource_texture) * capacity);
  system->texture_list.capacity = capacity;
}

void le_resource_texture_load(le_resource_system *system, size_t label, const char *file) {
  if (!system) {
    le_error_not_found("resource system");
    return;
  }
  if (system->texture_list.capacity <= label) {
    le_error_out_of_bounds("texture list");
    return;
  }
  system->texture_list.textures[label].texture = LoadTexture(file);
  TraceLog(LOG_DEBUG, "loaded texture.id = %zu", system->texture_list.textures[label].texture.id);
}

void le_resource_model_reserve(le_resource_system *system, size_t capacity) {
  if (!system) {
    le_error_not_found("resource system");
    return;
  }
  if (capacity <= system->model_list.capacity) {
    return;
  }
  system->model_list.models = (le_resource_model*) le_realloc(
                                                              system->model_list.models,
                                                              sizeof(le_resource_model) * capacity
                                                              );
  system->model_list.capacity = capacity;
}
void le_resource_model_load(le_resource_system *system, size_t label, const char *file) {
  if (!system) {
    le_error_not_found("model system");
    return;
  }
  if (system->model_list.capacity <= label) {
    le_error_out_of_bounds("model list");
    return;
  }
  system->model_list.models[label].model = LoadModel(file);
}
