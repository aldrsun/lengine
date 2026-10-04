#include "entity.h"
#include "lengine.h"

#include "renderer.h"
#include <raymath.h>


// CONTAINER FUNCTIONS
// {
le_entity_system_list le_entity_manager;

void le_entity_manager_reset() {
  if (le_entity_manager.systems) {
    for (size_t sindex = 0; sindex < le_entity_manager.count; sindex ++) {
      le_entity_system_reset(&le_entity_manager.systems[sindex]);
    }
    free(le_entity_manager.systems);
    le_entity_manager.systems = NULL;
  }
}

void le_entity_manager_set_active_context(le_entity_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_entity_manager.count <= context_addr.system_index,
                  "entity_system", "entity_manager_set_active_context");
  LE_BOUNDS_CHECK(le_entity_manager.systems[context_addr.system_index].count <= context_addr.context_index,
                  "entity_context", "entity_manager_set_active_context");
#endif // LE_DEBUG
  le_entity_manager.active_context = context_addr;
}


void le_entity_manager_set_active_render_system(le_render_system_addr render_system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_render_manager.count <= render_system_addr,
                  "render_system", "entity_manager_set_active_render_system");
#endif
  le_entity_manager.active_render_system = render_system_addr;
}

void le_entity_manager_set_active_physics_system(le_physics_system_addr physics_system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_physics_manager.count <= physics_system_addr,
                  "physics_system", "entity_manager_set_active_physics_system");
#endif
  le_entity_manager.active_physics_system = physics_system_addr;
}

void le_entity_manager_zero_init() {
  le_entity_manager = (le_entity_system_list) {
    .capacity = 0,
    .count = 0,
    .systems = 0,
  };
}
le_entity_system_addr le_entity_system_create() {
  if (!le_entity_manager.systems) {
    le_entity_manager.systems = (le_entity_system*) le_malloc(sizeof(le_entity_system) * 1);
    le_entity_system_zero_init(&le_entity_manager.systems[0]);
    le_entity_manager.capacity = 1;
    le_entity_manager.count = 1;
    return 0;
  }

  for (size_t i = 0; i < le_entity_manager.count; i ++) {
    if (le_entity_manager.systems[i].flag_deleted) {
      le_entity_system_zero_init(&le_entity_manager.systems[i]);
      return i;
    }
  }

  if (le_entity_manager.capacity <= le_entity_manager.count) {
    size_t new_capacity = le_entity_manager.capacity * 2;
    le_entity_manager.systems = (le_entity_system*) le_realloc(
                                                               le_entity_manager.systems,
                                                               sizeof(le_entity_system) * new_capacity
                                                               );
    le_entity_manager.capacity = new_capacity;
  }

  size_t new_system_index = le_entity_manager.count;
  le_entity_manager.count ++;
  le_entity_system_zero_init(&le_entity_manager.systems[new_system_index]);

  return new_system_index;
}

void le_entity_system_remove(le_entity_system_addr system_index) {
#ifdef LE_DEBUG
  if (le_entity_manager.count <= system_index) {
    le_error_out_of_bounds("render system");
    return;
  }
#endif
  le_entity_system *render_system = &le_entity_manager.systems[system_index];
  le_entity_system_reset(render_system);
  render_system->flag_deleted = 1;
}

void le_entity_system_reset(le_entity_system *render_system) {
  if (!render_system) {
    le_error_not_found("render system");
    return;
  }

  if (!render_system->contexts) {
    return;
  }

  for (size_t i = 0; i < render_system->count; i ++) {
    le_entity_context_reset(&render_system->contexts[i]);
  }

  free(render_system->contexts);
  render_system->contexts = NULL;
}

void le_entity_system_zero_init(le_entity_system *render_system) {
  *render_system = (le_entity_system) {
    .count = 0,
    .capacity = 0,
    .flag_deleted = 0,
    .contexts = NULL,
  };
}

le_entity_context_addr le_entity_context_create(le_entity_system_addr system_addr, le_render_context_type render_context_type) {
  le_entity_context_addr addr = {
    .system_index = system_addr
  };
  if (le_entity_manager.count <= system_addr) {
    le_error_not_found("render system");
    le_error_critical("render context create");
  }

  le_entity_system *entity_system = &le_entity_manager.systems[system_addr];

  if (!entity_system->contexts) {
    entity_system->contexts = (le_entity_context*) le_malloc(sizeof(le_entity_context) * 1);
    entity_system->capacity = 1;
    entity_system->count = 0;
  }

  le_render_context_addr render_context = le_render_context_create(le_entity_manager.active_render_system, render_context_type);
  le_physics_context_addr physics_context = le_physics_context_create(le_entity_manager.active_physics_system);

  for (size_t i = 0; i < entity_system->count; i ++) {
    if (entity_system->contexts[i].flag_deleted) {
      le_entity_context *context = &entity_system->contexts[i];
      le_entity_context_zero_init(context);
      addr.context_index = i;
      context->render_context = render_context;
      context->physics_context = physics_context;
      return addr;
    }
  }

  if (entity_system->capacity <= entity_system->count) {
    size_t new_capacity = entity_system->capacity * 2;
    entity_system->contexts = (le_entity_context*) le_realloc(
                                                                    entity_system->contexts,
                                                                    sizeof(le_entity_context) * new_capacity
                                                                    );
    entity_system->capacity = new_capacity;
  }

  size_t new_context_index = entity_system->count;
  entity_system->count++;

  le_entity_context *context = &entity_system->contexts[new_context_index];
  le_entity_context_zero_init(context);

  context->render_context = render_context;
  context->physics_context = physics_context;

  addr.context_index = new_context_index;
  return addr;
}

le_entity_context *le_entity_context_get(le_entity_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_entity_manager.count <= context_addr.system_index,
                  "entity_system", "entity_context_get");
  LE_BOUNDS_CHECK(le_entity_manager.systems[context_addr.system_index].count <= context_addr.context_index,
                  "entity_context", "entity_context_get");
#endif
  return &le_entity_manager.systems[context_addr.system_index].contexts[context_addr.context_index];
}

void le_entity_context_make_active(le_entity_context_addr context_addr) {
  le_entity_context *context = le_entity_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted entity context active");
  }
  le_render_context_make_active(context->render_context);
  le_physics_context_make_active(context->physics_context);
}

void le_entity_context_make_deactive(le_entity_context_addr context_addr) {
  le_entity_context *context = le_entity_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted entity context deactive");
  }
  le_render_context_make_deactive(context->render_context);
  le_physics_context_make_deactive(context->physics_context);
}

void le_entity_context_remove(le_entity_context_addr context_addr) {
#ifdef LE_DEBUG
  if (le_entity_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("entity_system");
    return;
  }

  if (le_entity_manager.systems[context_addr.system_index].count <= context_addr.context_index) {
    le_error_out_of_bounds("entity_context");
    return;
  }
#endif
  le_entity_context *entity_context = &le_entity_manager
    .systems[context_addr.system_index]
    .contexts[context_addr.context_index];

  le_render_context_remove(entity_context->render_context);
  le_physics_context_remove(entity_context->physics_context);

  le_entity_context_reset(entity_context);
  entity_context->flag_deleted = 1;
}

void le_entity_context_reset(le_entity_context *render_context) {
  if (!render_context) {
    le_error_not_found("render context");
    return;
  }

  if (!render_context->entities) {
    return;
  }

  /* // no data to free
  for (size_t i = 0; i < render_context->count; i ++) {
    le_entity_reset(&render_context->entities[i]);
  }
  */
  free(render_context->entities);
  render_context->entities = NULL;
}

void le_entity_context_zero_init(le_entity_context *context) {
  *context = (le_entity_context) {
    .count = 0,
    .capacity = 0,
    .entities = NULL,
  };
}

le_entity *le_entity_create(le_entity_context_addr entity_context_addr) {
  le_entity_addr entity_addr = {
    .system_index = entity_context_addr.system_index,
    .context_index = entity_context_addr.context_index,
  };
#ifdef LE_DEBUG
  if (le_entity_manager.count <= entity_context_addr.system_index) {
    le_error_out_of_bounds("render system");
    le_error_critical("entity create");
  }

  if (le_entity_manager.systems[entity_context_addr.system_index].count <= entity_context_addr.context_index) {
    le_error_out_of_bounds("render context");
    le_error_critical("entity create");
  }
#endif

  int created = 0;

  le_entity_context *entity_context = le_entity_context_get(entity_context_addr);

  le_renderable_addr renderable_addr = le_renderable_create(entity_context->render_context);
  le_physics_object_addr physics_object_addr = le_physics_object_create(entity_context->physics_context);

  if (!entity_context->entities) {
    entity_context->entities = (le_entity*) le_malloc(sizeof(le_entity) * 1);
    entity_context->capacity = 1;
    entity_context->count = 1;
    entity_addr.entity_index = 0;
    created = 1;
  }

  if (!created) {
    for (size_t i = 0; i < entity_context->count; i ++) {
      if (entity_context->entities[i].flag_deleted) {
        entity_addr.entity_index = i;
        created = 1;
        break;
      }
    }
  }

  if (!created) {
    if (entity_context->capacity <= entity_context->count) {
      size_t new_capacity = entity_context->capacity * 2;
      entity_context->entities = (le_entity*) le_realloc(
                                                         entity_context->entities,
                                                         sizeof(le_entity) * new_capacity
                                                         );
      entity_context->capacity = new_capacity;
    }

    entity_addr.entity_index = entity_context->count;
    entity_context->count ++;
  }

  le_entity *entity = &entity_context->entities[entity_addr.entity_index];
  le_entity_zero_init(entity);
  entity->renderable = renderable_addr;
  entity->physics_object = physics_object_addr;
  entity->addr = entity_addr;
  return entity;
}

le_entity_addr le_entity_create_ui_element(le_entity_context_addr context_addr) {
  le_entity *entity = le_entity_create(context_addr);
  entity->type = LE_ENTITY_UI_ELEMENT;
  return entity->addr;
}

le_entity_addr le_entity_create_mesh_node(le_entity_context_addr context_addr) {
  le_entity *entity = le_entity_create(context_addr);
  entity->type = LE_ENTITY_MESH_NODE;
  le_entity_get_renderable(entity->addr)->type = LE_RENDERABLE_MESH_NODE;
  return entity->addr;
}

le_entity *le_entity_get(le_entity_addr entity_addr) {
  return &le_entity_manager
    .systems[entity_addr.system_index]
    .contexts[entity_addr.context_index]
    .entities[entity_addr.entity_index];
}

le_renderable *le_entity_get_renderable(le_entity_addr entity_addr) {
  return le_renderable_get(
                           le_entity_manager
                           .systems[entity_addr.system_index]
                           .contexts[entity_addr.context_index]
                           .entities[entity_addr.entity_index].renderable);
}

le_renderable_addr le_entity_get_renderable_addr(le_entity_addr entity_addr) {
  return le_entity_manager
                           .systems[entity_addr.system_index]
                           .contexts[entity_addr.context_index]
                           .entities[entity_addr.entity_index].renderable;
}

le_physics_object *le_entity_get_physics_object(le_entity_addr entity_addr) {
  return le_physics_object_get(
                           le_entity_manager
                           .systems[entity_addr.system_index]
                           .contexts[entity_addr.context_index]
                           .entities[entity_addr.entity_index].physics_object);
}

void le_entity_remove(le_entity_addr entity_addr) {
  le_entity *entity = &le_entity_manager
    .systems[entity_addr.system_index]
    .contexts[entity_addr.context_index]
    .entities[entity_addr.entity_index];

  le_renderable_remove(entity->renderable);
  le_physics_object_remove(entity->physics_object);

  // le_entity_reset(entity); // no data to free
  entity->flag_deleted = 1;
}

/* // no data to free
void le_entity_reset(le_entity *entity) {
  if (!entity) {
    le_error_not_found("entity");
    return;
  }
}
*/

void le_entity_zero_init(le_entity *entity) {
  *entity = (le_entity) {
    .flag_deleted = 0,
    .type = LE_ENTITY_UNDEFINED,
  };
}
// }

