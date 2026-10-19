#include "animation.h"

#include <memory.h>
#include <raylib.h>
#include <raymath.h>

#include "container.h"
#include "ui.h"

le_animation_system_list le_animation_manager = {0};

void le_animation_manager_reset(void) {
  if (!le_animation_manager.pool_animation_system.flag_initialized)
    return;

  size_t animation_system_count =
      le_animation_manager.pool_animation_system.count;
  for (size_t sindex = 0; sindex < animation_system_count; sindex++) {
    le_animation_system *animation_system = le_animation_system_get_at(sindex);
    if (!animation_system) {
      continue;
    }
    le_animation_system_remove(
        lpool_handle_at(&le_animation_manager.pool_animation_system, sindex));
  }
  lpool_free(&le_animation_manager.pool_animation_system);
}

le_animation_system_addr le_animation_system_create(void) {
  if (!le_animation_manager.pool_animation_system.flag_initialized) {
    lpool_init(&le_animation_manager.pool_animation_system,
               sizeof(le_animation_system));
  }

  le_animation_system_addr new_system_addr =
      lpool_add(&le_animation_manager.pool_animation_system);
  le_animation_system *new_system = le_animation_system_get(new_system_addr);
  lpool_init(&new_system->pool_animation, sizeof(le_animation));
  return new_system_addr;
}

void le_animation_system_remove(le_animation_system_addr system_addr) {
  le_animation_system *animation_system = le_animation_system_get(system_addr);
  if (!animation_system) {
    le_error_critical(
        "le_animation_system_remove: animation_system does not exist");
    return;
  }

  lpool_free(&animation_system->pool_animation);
  lpool_remove(&le_animation_manager.pool_animation_system, system_addr);
}

void le_animation_system_reset(le_animation_system_addr animation_system_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    le_error_not_found("animation system");
    return;
  }

  lpool_clear(&animation_system->pool_animation);
}

void le_animation_system_update_animations(le_animation_system_addr system_addr,
                                           float dt) {
  le_animation_system *animation_system = le_animation_system_get(system_addr);
  if (!animation_system) {
    le_error_critical("le_animation_system_update_animations: animation_system "
                      "does not exist");
    return;
  }

  size_t animation_count = animation_system->pool_animation.count;
  for (size_t i = 0; i < animation_count; i++) {
    le_animation *animation = le_animation_get_at(animation_system, i);
    if (!animation) {
      continue;
    }
    if (animation->flag_paused)
      continue;
    switch (animation->type) {
    case LE_ANIMATION_UI:
      le_animation_update_ui_move(animation, dt);
      break;
    case LE_ANIMATION_UNDEFINED:
    default:
      TraceLog(LOG_ERROR, "le_animation_system_update_animations: animation "
                          "type is not specified");
      continue;
      break;
    };
    if (animation->flag_finished) {
      le_animation_finish((le_animation_addr){
          .animation_system_addr = system_addr,
          .animation = lpool_handle_at(&animation_system->pool_animation, i),
      });
    }
  }
}

void le_animation_update_ui_move(le_animation *animation, float dt) {
  if (animation->delay > 0) {
    if (dt <= animation->delay) {
      animation->delay -= dt;
      return;
    }
    dt -= animation->delay;
    animation->delay = 0;
  }

  float step = fminf(dt, animation->duration_left);
  animation->duration_left -= step;
  if (animation->duration_left <= 0.0f)
    animation->flag_finished = 1;

  le_ui_element_move(animation->ui_move.element_addr,
                     Vector2Scale(animation->ui_move.speed, step));
}

void le_animation_reserve(le_animation_system_addr animation_system_addr,
                          size_t size) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    le_error_critical("le_animation_reserve: animation_system does not exist");
    return;
  }

  lpool_reserve(&animation_system->pool_animation, size);
}

le_animation_addr
le_animation_create(le_animation_system_addr animation_system_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    le_error_critical("le_animation_create: animation_system does not exist");
    return (le_animation_addr){0};
  }

  le_animation_addr addr = (le_animation_addr){
      .animation_system_addr = animation_system_addr,
      .animation = lpool_add(&animation_system->pool_animation),
  };

  return addr;
}

void le_animation_remove_if_exists(le_animation_addr animation_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_addr.animation_system_addr);
  if (!animation_system) {
    return;
  }
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    return;
  }

  lpool_remove_if_exists(&animation_system->pool_animation,
                         animation_addr.animation);
}

void le_animation_remove(le_animation_addr animation_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_addr.animation_system_addr);
  if (!animation_system) {
    le_error_critical("le_animation_remove: animation_system does not exist");
    return;
  }
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    le_error_critical("le_animation_remove: animation does not exist");
    return;
  }

  lpool_remove(&animation_system->pool_animation, animation_addr.animation);
}

le_animation_addr
le_animation_create_ui_move(le_animation_system_addr system_addr,
                            le_animation_ui_move_create_data *animation_data,
                            le_ui_element_addr element_addr) {
  if (!le_animation_system_get(system_addr)) {
    le_error_critical(
        "le_animation_create_ui_move: animation_system does not exist");
    return (le_animation_addr){0};
  }

  if (animation_data->duration == 0.0f) {
    le_error_critical("animation duration cannot be 0");
    return (le_animation_addr){0};
  }

  le_animation_addr addr = le_animation_create(system_addr);

  le_animation *animation = le_animation_get(addr);
  *animation = (le_animation){
      .type = LE_ANIMATION_UI,
      .delay = animation_data->delay,
      .duration_left = animation_data->duration,
      .flag_paused = 0,
      .flag_finished = 0,
  };

  Vector2 current_position = le_renderable_ui_get_position(
      le_ui_element_get(element_addr)->renderable_addr);

  animation->ui_move = (le_animation_ui_move){
      .speed = (Vector2){(animation_data->move.x - current_position.x) /
                             animation_data->duration,
                         (animation_data->move.y - current_position.y) /
                             animation_data->duration},
      .element_addr = element_addr,
  };

  return addr;
}

void le_animation_ui_on_finish(le_ui_element_addr ui_element_addr,
                               le_animation_addr animation_addr) {
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    le_error_critical("le_animation_ui_on_finish: ui_element does not exist");
    return;
  }

  size_t animation_count = ui_element->pool_animation_addr.count;
  for (size_t i = 0; i < animation_count; i++) {
    le_animation_addr *iaddr_ptr =
        lpool_get_at(&ui_element->pool_animation_addr, i);
    if (!iaddr_ptr) {
      continue;
    }
    if (le_animation_is_equal_animation_addr(iaddr_ptr, &animation_addr)) {
      lpool_remove(&ui_element->pool_animation_addr,
                   lpool_handle_at(&ui_element->pool_animation_addr, i));
      break;
    }
  }
}

void le_animation_finish(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    le_error_critical("le_animation_remove: animation does not exist");
    return;
  }

  switch (animation->type) {
  case LE_ANIMATION_UI:
    le_animation_ui_on_finish(animation->ui_move.element_addr, animation_addr);
    break;
  default:
    break;
  }

  le_animation_remove(animation_addr);
}

void le_animation_pause(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    le_error_critical("le_animation_pause: animation does not exist");
    return;
  }

  animation->flag_paused = 1;
}

void le_animation_continue(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    le_error_critical("le_animation_continue: animation does not exist");
    return;
  }

  animation->flag_paused = 0;
}
