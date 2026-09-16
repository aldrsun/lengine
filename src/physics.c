#include "physics.h"
#include "lengine.h"

// CONTAINER FUNCTIONS
// {
le_physics_system_list le_physics_manager;

void le_physics_manager_reset() {
  if (le_physics_manager.systems) {
    for (size_t sindex = 0; sindex < le_physics_manager.count; sindex ++) {
      le_physics_system_reset(&le_physics_manager.systems[sindex]);
    }
    free(le_physics_manager.systems);
    le_physics_manager.systems = NULL;
  }
}

void le_physics_manager_set_active_context(le_physics_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_physics_manager.count <= context_addr.system_index,
                  "ui_system", "ui_manager_set_active_context");
  LE_BOUNDS_CHECK(le_physics_manager.systems[context_addr.system_index].count <= context_addr.context_index,
                  "ui_context", "ui_manager_set_active_context");
#endif // LE_DEBUG
  le_physics_manager.active_context = context_addr;
}

le_physics_system_addr le_physics_system_create() {
  if (!le_physics_manager.systems) {
    le_physics_manager.systems = (le_physics_system*) le_malloc(sizeof(le_physics_system) * 1);
    le_physics_system_zero_init(&le_physics_manager.systems[0]);
    le_physics_manager.capacity = 1;
    le_physics_manager.count = 1;
    return 0;
  }

  for (size_t i = 0; i < le_physics_manager.count; i ++) {
    if (le_physics_manager.systems[i].flag_deleted) {
      le_physics_system_zero_init(&le_physics_manager.systems[i]);
      return i;
    }
  }

  if (le_physics_manager.capacity <= le_physics_manager.count) {
    size_t new_capacity = le_physics_manager.capacity * 2;
    le_physics_manager.systems = (le_physics_system*) le_realloc(
                                                               le_physics_manager.systems,
                                                               sizeof(le_physics_system) * new_capacity
                                                               );
    le_physics_manager.capacity = new_capacity;
  }

  size_t new_system_index = le_physics_manager.count;
  le_physics_manager.count ++;
  le_physics_system_zero_init(&le_physics_manager.systems[new_system_index]);

  return new_system_index;
}

void le_physics_system_remove(le_physics_system_addr system_index) {
#ifdef LE_DEBUG
  if (le_physics_manager.count <= system_index) {
    le_error_out_of_bounds("physics system");
    return;
  }
#endif
  le_physics_system *physics_system = &le_physics_manager.systems[system_index];
  le_physics_system_reset(physics_system);
  physics_system->flag_deleted = 1;
}

void le_physics_system_reset(le_physics_system *physics_system) {
  if (!physics_system) {
    le_error_not_found("physics system");
    return;
  }

  if (!physics_system->contexts) {
    return;
  }

  for (size_t i = 0; i < physics_system->count; i ++) {
    le_physics_context_reset(&physics_system->contexts[i]);
  }

  free(physics_system->contexts);
  physics_system->contexts = NULL;
}

void le_physics_system_zero_init(le_physics_system *system) {
  *system = (le_physics_system) {
    .count = 0,
    .capacity = 0,
    .flag_deleted = 0,
    .contexts = NULL
  };
}

le_physics_context_addr le_physics_context_create(le_physics_system_addr system_addr) {
  le_physics_context_addr addr = {
    .system_index = system_addr
  };
  if (le_physics_manager.count <= system_addr) {
    le_error_not_found("physics system");
    le_error_critical("physics context create");
  }

  le_physics_system *physics_system = &le_physics_manager.systems[system_addr];

  if (!physics_system->contexts) {
    physics_system->contexts = (le_physics_context*) le_malloc(sizeof(le_physics_context) * 1);
    physics_system->capacity = 1;
    physics_system->count = 0;
  }

  for (size_t i = 0; i < physics_system->count; i ++) {
    if (physics_system->contexts[i].flag_deleted) {
      le_physics_context_zero_init(&physics_system->contexts[i]);
      addr.context_index = i;
      return addr;
    }
  }

  if (physics_system->capacity <= physics_system->count) {
    size_t new_capacity = physics_system->capacity * 2;
    physics_system->contexts = (le_physics_context*) le_realloc(
                                                                    physics_system->contexts,
                                                                    sizeof(le_physics_context) * new_capacity
                                                                    );
    physics_system->capacity = new_capacity;
  }

  size_t new_context_index = physics_system->count;
  physics_system->count++;

  le_physics_context *new_context = &physics_system->contexts[new_context_index];
  le_physics_context_zero_init(new_context);

  addr.context_index = new_context_index;
  return addr;
}

void le_physics_context_make_active(le_physics_context_addr context_addr) {
  return;
}

void le_physics_context_make_deactive(le_physics_context_addr context_addr) {
  return;
}

void le_physics_context_remove(le_physics_context_addr context_addr) {
#ifdef LE_DEBUG
  if (le_physics_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("physics system");
    return;
  }

  if (le_physics_manager.systems[context_addr.system_index].count <= context_addr.context_index) {
    le_error_out_of_bounds("physics context");
    return;
  }
#endif
  le_physics_context *physics_context = &le_physics_manager
    .systems[context_addr.system_index]
    .contexts[context_addr.context_index];
  le_physics_context_reset(physics_context);
  physics_context->flag_deleted = 1;
}

void le_physics_context_reset(le_physics_context *physics_context) {
  if (!physics_context) {
    le_error_not_found("physics context");
    return;
  }

  if (!physics_context->objects) {
    return;
  }

  /* // no data to free in object
  for (size_t i = 0; i < physics_context->count; i ++) {
    le_physics_object_reset(&physics_context->objects[i]);
  }
  */
  free(physics_context->objects);
  physics_context->objects = NULL;
}

void le_physics_context_zero_init(le_physics_context *context) {
  *context = (le_physics_context) {
    .count = 0,
    .capacity = 0,
    .flag_deleted = 0,
    .objects = NULL,
  };
}

le_physics_object_addr le_physics_object_create(le_physics_context_addr context_addr) {
  le_physics_object_addr object_addr = {
    .system_index = context_addr.system_index,
    .context_index = context_addr.context_index,
  };
#ifdef LE_DEBUG
  if (le_physics_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("physics system");
    le_error_critical("object create");
  }

  if (le_physics_manager.systems[context_addr.system_index].count <= context_addr.context_index) {
    le_error_out_of_bounds("physics context");
    le_error_critical("object create");
  }
#endif
  le_physics_context *physics_context = &le_physics_manager.systems[context_addr.system_index].contexts[context_addr.context_index];

  if (!physics_context->objects) {
    physics_context->objects = (le_physics_object*) le_malloc(sizeof(le_physics_object) * 1);
    physics_context->capacity = 1;
    physics_context->count = 0;
  }

  for (size_t i = 0; i < physics_context->count; i ++) {
    if (physics_context->objects[i].flag_deleted) {
      le_physics_object_zero_init(&physics_context->objects[i]);
      object_addr.object_index = i;
      return object_addr;
    }
  }

  if (physics_context->capacity <= physics_context->count) {
    size_t new_capacity = physics_context->capacity * 2;
    physics_context->objects = (le_physics_object*) le_realloc(
                                                              physics_context->objects,
                                                              sizeof(le_physics_object) * new_capacity
                                                              );
    physics_context->capacity = new_capacity;
  }

  size_t new_object_index = physics_context->count;
  physics_context->count ++;

  le_physics_object *new_object = &physics_context->objects[new_object_index];
  le_physics_object_zero_init(new_object);

  object_addr.object_index = new_object_index;
  return object_addr;
}

le_physics_object_addr le_physics_object_create_active_context() {
  return le_physics_object_create(le_physics_manager.active_context);
}

le_physics_object *le_physics_object_get(le_physics_object_addr object_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_physics_manager.count <= object_addr.system_index,
                  "physics_system", "physics_object_get");
  LE_BOUNDS_CHECK(le_physics_manager.systems[object_addr.system_index].count <= object_addr.context_index,
                  "physics_context", "physics_object_get");
  LE_BOUNDS_CHECK(le_physics_manager.systems[object_addr.system_index].contexts[object_addr.context_index].count <= object_addr.object_index,
                  "physics_object", "physics_object_get");
#endif
  return &le_physics_manager
    .systems[object_addr.system_index]
    .contexts[object_addr.context_index]
    .objects[object_addr.object_index];
}

void le_physics_object_remove(le_physics_object_addr object_addr) {
  le_physics_object *object = &le_physics_manager
    .systems[object_addr.system_index]
    .contexts[object_addr.context_index]
    .objects[object_addr.object_index];

  //  le_physics_object_reset(object); // no data to free in object
  object->flag_deleted = 1;
}

void le_physics_object_zero_init(le_physics_object *object) {
  *object = (le_physics_object) {
    .bounding_box.position = (Vector3) {0, 0, 0},
    .bounding_box.size = (Vector3) {0, 0, 0},
    .flag_deleted = 0,
  };
}
// }

void le_physics_object_set_position(le_physics_object_addr object_addr, Vector3 position) {
  le_physics_object *physics_object = le_physics_object_get(object_addr);
  physics_object->bounding_box.position = position;
}

void le_physics_object_move(le_physics_object_addr object_addr, Vector3 displacement) {
  le_physics_object *physics_object = le_physics_object_get(object_addr);
  physics_object->bounding_box.position.x += displacement.x;
  physics_object->bounding_box.position.y += displacement.y;
}

void le_physics_object_set_size(le_physics_object_addr object_addr, Vector3 size) {
  le_physics_object *physics_object = le_physics_object_get(object_addr);
  physics_object->bounding_box.size.x = size.x;
  physics_object->bounding_box.size.y = size.y;
}
