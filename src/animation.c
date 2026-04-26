#include "animation.h"

#include <memory.h>
#include <raylib.h>
#include <raymath.h>
#include <string.h>
#include <time.h>

#include "address.h"
#include "lmemory.h"
#include "lerror.h"
#include "container.h"
#include "renderer.h"
#include "ui.h"
#include "entity.h"

le_animation_system_list le_animation_manager = {
  .capacity = 0,
  .count = 0,
  .systems = NULL,
};

void le_animation_manager_reset() {
  if (le_animation_manager.systems) {
    for (size_t sindex = 0; sindex < le_animation_manager.count; sindex ++) {
      le_animation_system_reset(&le_animation_manager.systems[sindex]);
    }
    free(le_animation_manager.systems);
    le_animation_manager.systems = NULL;
  }
}

void le_animation_manager_zero_init() {
  le_animation_manager = (le_animation_system_list) {
    .capacity = 0,
    .count = 0,
    .systems = NULL,
  };
}

le_animation_system_addr le_animation_system_create() {
  if (!le_animation_manager.systems) {
    le_animation_manager.systems = (le_animation_system*) le_malloc(sizeof(le_animation_system) * 1);
    le_animation_system_zero_init(&le_animation_manager.systems[0]);
    le_animation_manager.capacity = 1;
    le_animation_manager.count = 1;
    return 0;
  }

  for (size_t i = 0; i < le_animation_manager.count; i ++) {
    if (le_animation_manager.systems[i].flag_deleted) {
      le_animation_system_zero_init(&le_animation_manager.systems[i]);
      return i;
    }
  }

  if (le_animation_manager.capacity <= le_animation_manager.count) {
    size_t new_capacity = le_animation_manager.capacity * 2;
    le_animation_manager.systems = (le_animation_system*) le_realloc(
                                                               le_animation_manager.systems,
                                                               sizeof(le_animation_system) * new_capacity
                                                               );
    le_animation_manager.capacity = new_capacity;
  }

  size_t new_system_index = le_animation_manager.count;
  le_animation_manager.count ++;
  le_animation_system_zero_init(&le_animation_manager.systems[new_system_index]);

  return new_system_index;
}

void le_animation_system_remove(le_animation_system_addr system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count <= system_addr, "animationsystem", "animation_system_remove");
#endif
  le_animation_system *animation_system = &le_animation_manager.systems[system_addr];
  le_animation_system_reset(animation_system);
  animation_system->flag_deleted = 1;
}

void le_animation_system_reset(le_animation_system *animation_system) {
  if (!animation_system) {
    le_error_not_found("animation system");
    return;
  }

  free(animation_system->animations);
  animation_system->animations = NULL;
}

void le_animation_system_zero_init(le_animation_system *animation_system) {
  *animation_system = (le_animation_system) {
    .count = 0,
    .capacity = 0,
    .flag_deleted = 0,
    .animations = NULL,
  };
}

void le_animation_system_update_animations(le_animation_system_addr system_addr, float dt) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count <= system_addr,
                  "animation_system", "animation_system_update_animations");
#endif

  le_animation_system *system = &le_animation_manager.systems[system_addr];
  for (size_t i = 0; i < system->count; i ++) {
    le_animation *animation = &system->animations[i];
    if (animation->flag_deleted || animation->flag_pause) continue;
    switch (animation->type) {
    case LE_ANIMATION_UI:
      le_animation_update_ui_move(animation, dt);
      break;
    case LE_ANIMATION_MESH_MOVE:
      le_animation_update_mesh_move(animation, dt);
      break;
    case LE_ANIMATION_MESH_ROTATE:
      le_animation_update_mesh_rotate(animation, dt);
      break;
    case LE_ANIMATION_MESH_SCALE:
      le_animation_update_mesh_scale(animation, dt);
      break;
    case LE_ANIMATION_UNDEFINED:
    default:
      le_error_critical("animation type not specified");
      return;
    };
    if (animation->flag_finished) {
      le_animation_remove((le_animation_addr) {
          .system_index = system_addr,
          .animation_index = i
        });
    }
  }
}

void le_animation_update_ui_move(le_animation *animation, float dt) {
  Vector2 delta_move = (Vector2) { 0, 0 };
  if (animation->delay > 0) {
    if (animation->delay < dt) {
      delta_move.x += (dt - animation->delay) * animation->ui_move.speed.x;
      delta_move.y += (dt - animation->delay) * animation->ui_move.speed.y;
      animation->delay = 0;
      animation->duration_left -= dt;
    } else {
      animation->delay -= dt;
    }
  } else {
    if (animation->duration_left > dt) {
      delta_move.x += dt * animation->ui_move.speed.x;
      delta_move.y += dt * animation->ui_move.speed.y;
      animation->duration_left -= dt;
    } else {
      delta_move.x += animation->duration_left * animation->ui_move.speed.x;
      delta_move.y += animation->duration_left * animation->ui_move.speed.y;
      animation->duration_left = 0.0f;
      animation->flag_finished = 1;
    }
  }

  le_ui_element_move(animation->ui_move.element_addr, delta_move);
}

void le_animation_update_mesh_move(le_animation *animation, float dt) {
  Vector3 delta_move = (Vector3) { 0, 0, 0 };
  if (animation->delay > 0) {
    if (animation->delay < dt) {
      delta_move.x += (dt - animation->delay) * animation->mesh_move.speed.x;
      delta_move.y += (dt - animation->delay) * animation->mesh_move.speed.y;
      delta_move.z += (dt - animation->delay) * animation->mesh_move.speed.z;
      animation->delay = 0;
      animation->duration_left -= dt;
    } else {
      animation->delay -= dt;
    }
  } else {
    if (animation->duration_left > dt) {
      delta_move.x += dt * animation->mesh_move.speed.x;
      delta_move.y += dt * animation->mesh_move.speed.y;
      delta_move.z += dt * animation->mesh_move.speed.z;
      animation->duration_left -= dt;
    } else {
      le_renderable *renderable = le_renderable_get(animation->mesh_move.renderable_addr);
      delta_move.x += animation->duration_left * animation->mesh_move.speed.x;
      delta_move.y += animation->duration_left * animation->mesh_move.speed.y;
      delta_move.z += animation->duration_left * animation->mesh_move.speed.z;
      le_renderable_mesh_tree_move(animation->mesh_move.renderable_addr, delta_move, animation);
      // TODO : FIX FINAL POSITIONS
      //le_renderable_mesh_tree_set_position(animation->mesh_move.renderable_addr, animation->mesh_move.final_position, animation);
      animation->duration_left = 0.0f;
      animation->flag_finished = 1;

      for (size_t i = 0; i < renderable->mesh_node.animation_count; i ++) {
        if (le_animation_is_equal_animation_addr(&renderable->mesh_node.animations[i],
                                                 &animation->addr)) {
          renderable->mesh_node.animations[i] = renderable->mesh_node.animations[renderable->mesh_node.animation_count - 1];
          renderable->mesh_node.animation_count --;
          return;
        }
      }
      le_error_critical("mesh_move animation could not found to delete");
    }
  }

  le_renderable_mesh_tree_move(animation->mesh_move.renderable_addr, delta_move, animation);
}

void le_animation_update_mesh_rotate(le_animation *animation, float dt) {
  Vector2 delta_angle = {0};
  if (animation->delay > 0) {
    if (animation->delay < dt) {
      delta_angle.x += (dt - animation->delay) * animation->mesh_rotate.speed.x;
      delta_angle.y += (dt - animation->delay) * animation->mesh_rotate.speed.y;
      animation->delay = 0;
      animation->duration_left -= dt;
    } else {
      animation->delay -= dt;
      return;
    }
  } else {
    if (animation->duration_left > dt) {
      delta_angle.x += dt * animation->mesh_rotate.speed.x;
      delta_angle.y += dt * animation->mesh_rotate.speed.y;
      animation->duration_left -= dt;
    } else {
      le_renderable *renderable = le_renderable_get(animation->mesh_rotate.renderable_addr);
      animation->duration_left = 0.0f;
      animation->flag_finished = 1;
      // TODO : ADD A SEPARATE ANIMATION DELETE FUNCTION
      for (size_t i = 0; i < renderable->mesh_node.animation_count; i ++) {
        if (le_animation_is_equal_animation_addr(&renderable->mesh_node.animations[i],
                                                 &animation->addr)) {
          renderable->mesh_node.animations[i] = renderable->mesh_node.animations[renderable->mesh_node.animation_count - 1];
          renderable->mesh_node.animation_count --;
          return;
        }
      }
      le_error_critical("mesh_rotate animation could not found to delete");
    }
  }
  le_renderable_mesh_tree_rotate(animation->mesh_rotate.renderable_addr, delta_angle, animation);
}

void le_animation_update_mesh_scale(le_animation *animation, float dt) {

}

le_animation *le_animation_get(le_animation_addr animation_addr) {
  return &le_animation_manager.systems[animation_addr.system_index]
    .animations[animation_addr.animation_index];
}

void le_animation_reserve(le_animation_system_addr system_addr, size_t count) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count <= system_addr,
                  "animation_system", "animation_reserve");
#endif
  le_animation_system *system = &le_animation_manager.systems[system_addr];

  if (system->capacity < count) {
    if (system->animations) {
      system->animations = (le_animation*) le_realloc(system->animations, count * sizeof(le_animation));
    } else {
      system->animations = (le_animation*) le_malloc(count * sizeof(le_animation));
    }
    system->capacity = count;
  }
}


le_animation_addr le_animation_create(le_animation_system_addr system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count <= system_addr,
                  "animation_system", "animation_create");
#endif
  le_animation_addr addr = {
    .system_index = system_addr
      };
  size_t new_animation_index;
  int created = 0;

  le_animation_system *animation_system = &le_animation_manager.systems[system_addr];

  if (!animation_system->animations) {
    animation_system->animations = (le_animation*) le_malloc(sizeof(le_animation) * 1);
    animation_system->capacity = 1;
    animation_system->count = 0;
    new_animation_index = 0;
    created = 1;
  }

  if (!created) {
    for (size_t i = 0; i < animation_system->count; i ++) {
      if (animation_system->animations[i].flag_deleted) {
        new_animation_index = i;
        created = 1;
        break;
      }
    }
  }

  if (!created) {
    if (animation_system->capacity <= animation_system->count) {
      size_t new_capacity = animation_system->capacity * 2;
      animation_system->animations = (le_animation*) le_realloc(
                                                                animation_system->animations,
                                                                sizeof(le_animation) * new_capacity
                                                                );
      animation_system->capacity = new_capacity;
    }
    new_animation_index = animation_system->count;
  }
  animation_system->count++;

  addr.animation_index = new_animation_index;
  le_animation_get(addr)->addr = addr;
  return addr;
}

le_animation_addr le_animation_create_ui_move(le_animation_system_addr system_addr,
                                                   le_animation_ui_move_create_data *animation_data,
                                                   le_ui_element_addr element_addr) {
  if (animation_data->duration == 0.0f) {
    le_error_critical("animation duration cannot be 0");
  }

  le_animation_addr addr = le_animation_create(system_addr);

  le_animation *animation = le_animation_get(addr);
  *animation = (le_animation) {
    .type = LE_ANIMATION_UI,
    .delay = animation_data->delay,
    .duration_left = animation_data->duration,
    .flag_deleted = 0,
    .flag_pause = 0,
    .flag_finished = 0,
  };

  Vector2 current_position = le_renderable_ui_get_position(le_entity_get(le_ui_element_get(animation->ui_move.element_addr)->entity)->renderable);

  animation->ui_move = (le_animation_ui_move) {
    .speed = (Vector2){(animation_data->move.x - current_position.x) / animation_data->duration,
                       (animation_data->move.y - current_position.y) / animation_data->duration},
    .element_addr = element_addr,
  };

  addr.animation_index = addr.animation_index;
  return addr;
}

le_animation_addr le_animation_create_mesh_move(le_animation_system_addr system_addr,
                                                le_animation_mesh_move_create_data *animation_data) {
  if (animation_data->duration == 0.0f) {
    le_error_critical("animation duration cannot be 0");
  }

  le_animation_addr addr =  le_animation_create(system_addr);

  le_animation *animation = le_animation_get(addr);
  *animation = (le_animation) {
    .addr = addr,
    .type = LE_ANIMATION_MESH_MOVE,
    .delay = animation_data->delay,
    .duration_left = animation_data->duration,
    .flag_deleted = 0,
    .flag_pause = 0,
    .flag_finished = 0,
  };

  le_renderable *renderable = le_renderable_get(animation_data->renderable_addr);
  renderable->mesh_node.animations[renderable->mesh_node.animation_count] = addr;
  renderable->mesh_node.animation_count ++;
  if (renderable->mesh_node.animation_count > LE_RENDERABLE_MAX_ANIMATION_COUNT) {
    le_error_critical("maximum renderable animation count exceeded");
  }

  le_render_context *context = le_render_context_get((le_render_context_addr) {
      .system_index = animation_data->renderable_addr.system_index,
      .context_index = animation_data->renderable_addr.context_index
    });
  le_transformation transformation = context->transforms[renderable->transform_addr.transform_index];
  Vector3 final_position = (Vector3) {
    transformation.m12 + animation_data->move.x,
    transformation.m13 + animation_data->move.y,
    transformation.m14 + animation_data->move.z,
  };
  animation->mesh_move = (le_animation_mesh_move) {
    .speed = (Vector3) {
      animation_data->move.x / animation_data->duration,
      animation_data->move.y / animation_data->duration,
      animation_data->move.z / animation_data->duration
    },
    .final_position = final_position,
    .renderable_addr = animation_data->renderable_addr,
    .physisc_object_addr = animation_data->physics_object_addr,
  };
  return addr;
}

le_animation_addr le_animation_create_mesh_rotate(le_animation_system_addr system_addr,
                                                  le_animation_mesh_rotate_create_data *animation_data) {
  if (animation_data->duration == 0.0f) {
    le_error_critical("animation duration cannot be 0");
  }

#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count <= system_addr,
                  "animation_system", "animation_create_mesh_rotate");
#endif

  le_animation_addr addr =  le_animation_create(system_addr);

  le_animation *animation = le_animation_get(addr);
  *animation = (le_animation) {
    .addr = addr,
    .type = LE_ANIMATION_MESH_ROTATE,
    .delay = animation_data->delay,
    .duration_left = animation_data->duration,
    .flag_deleted = 0,
    .flag_pause = 0,
    .flag_finished = 0,
  };

  le_renderable *renderable = le_renderable_get(animation_data->renderable_addr);
  renderable->mesh_node.animations[renderable->mesh_node.animation_count] = addr;
  renderable->mesh_node.animation_count ++;
  if (renderable->mesh_node.animation_count > LE_RENDERABLE_MAX_ANIMATION_COUNT) {
    le_error_critical("maximum renderable animation count exceeded");
  }

  animation->mesh_rotate = (le_animation_mesh_rotate) {
    .speed = (Vector2) {
      animation_data->angle.x / animation_data->duration,
      animation_data->angle.y / animation_data->duration
    },
    .renderable_addr = animation_data->renderable_addr,
    .physisc_object_addr = animation_data->physics_object_addr,
  };
  return addr;
}

void le_animation_ui_on_finish(le_ui_element_addr element_addr, le_animation_addr animation_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count < element_addr.system_index,
                  "ui_system", "ui_element_animate");
  LE_BOUNDS_CHECK(le_ui_manager.systems[element_addr.system_index].count <= element_addr.context_index,
                  "ui_context", "ui_element_animate");
  LE_BOUNDS_CHECK(le_ui_manager.systems[element_addr.system_index].contexts[element_addr.context_index].count <= element_addr.element_index,
                  "ui_element", "ui_element_animate");
#endif
  le_ui_element *element = &le_ui_manager.systems[element_addr.system_index].contexts[element_addr.context_index].elements[element_addr.element_index];

  for (size_t i = 0; i < element->animation_count; i ++) {
    if (le_animation_is_equal_animation_addr(&element->animations[i], &animation_addr)) {
      element->animations[i] = element->animations[element->animation_count - 1];
      element->animation_count --;
      break;
    }
  }
}

void le_animation_remove(le_animation_addr animation_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count < animation_addr.system_index,
                  "animation_system", "animation_remove");
  LE_BOUNDS_CHECK(le_animation_manager.systems[animation_addr.system_index].count <= animation_addr.animation_index,
                  "animations", "animation_remove");
#endif
  le_animation *animation = &le_animation_manager.systems[animation_addr.system_index].animations[animation_addr.animation_index];
  switch (animation->type) {
  case LE_ANIMATION_UI:
    le_animation_ui_on_finish(animation->ui_move.element_addr, animation_addr);
    break;
  default:
    break;
  }
  animation->flag_deleted = 1;
}

void le_animation_pause(le_animation_addr animation_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count < animation_addr.system_index,
                  "animation_system", "animation_pause");
  LE_BOUNDS_CHECK(le_animation_manager.systems[animation_addr.system_index].count <= animation_addr.animation_index,
                  "animations", "animation_pause");
#endif
  le_animation *animation = &le_animation_manager.systems[animation_addr.system_index].animations[animation_addr.animation_index];
  animation->flag_pause = 1;
}

void le_animation_continue(le_animation_addr animation_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_animation_manager.count < animation_addr.system_index,
                  "animation_system", "animation_pause");
  LE_BOUNDS_CHECK(le_animation_manager.systems[animation_addr.system_index].count <= animation_addr.animation_index,
                  "animations", "animation_pause");
#endif
  le_animation *animation = &le_animation_manager.systems[animation_addr.system_index].animations[animation_addr.animation_index];
  animation->flag_pause = 0;
}

int le_animation_is_equal_animation_addr(le_animation_addr *addr1, le_animation_addr *addr2) {
  return (addr1->system_index == addr2->system_index) && (addr1->animation_index == addr2->animation_index);
}
