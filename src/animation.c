#include "animation.h"

#include <stdalign.h>

#include <raylib.h>
#include <raymath.h>

#include "lmemory.h"

le_animation_system_list le_animation_manager = {0};

static inline void le_animation_free(le_animation *animation) {
  if (animation->data) {
    le_free(animation->data);
    animation->data = NULL;
    animation->data_on_finish = NULL;
    animation->data_on_update = NULL;
  }
}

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

  // probably user (of the lib) will only use this function on program exit,
  // but anyways... dead systems are not expensive, so we can keep the generations.
  lpool_clear(&le_animation_manager.pool_animation_system);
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
    LE_ERROR_CRITICAL(
        "le_animation_system_remove: animation_system does not exist");
    return;
  }

  size_t animation_count = animation_system->pool_animation.count;
  for (size_t i = 0; i < animation_count; i++) {
    le_animation *animation = le_animation_get_at(animation_system, i);
    if (!animation) {
      continue;
    }

    le_animation_free(animation);
  }

  lpool_free(&animation_system->pool_animation);
  lpool_remove(&le_animation_manager.pool_animation_system, system_addr);
}

void le_animation_system_reset(le_animation_system_addr animation_system_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    LE_ERROR_CRITICAL(
        "le_animation_system_reset: animation_system does not exist");
    return;
  }

  size_t animation_count = animation_system->pool_animation.count;
  for (size_t i = 0; i < animation_count; i++) {
    le_animation *animation = le_animation_get_at(animation_system, i);
    if (!animation) {
      continue;
    }

    le_animation_free(animation);
  }
  lpool_clear(&animation_system->pool_animation);
}

void le_animation_system_update_animations(
    le_animation_system_addr animation_system_addr, float dt) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    LE_ERROR_CRITICAL("le_animation_system_update_animations: animation_system "
                      "does not exist");
    return;
  }

  animation_system->update_counter++;

  for (size_t i = 0; i < animation_system->pool_animation.count; i++) {
    le_animation *animation = le_animation_get_at(animation_system, i);
    if (!animation || animation->flag_paused) {
      continue;
    }

    if (animation->created_at_update == animation_system->update_counter) {
      continue;
    }

    float animation_dt = dt;
    if (animation->delay > 0) {
      if (animation_dt <= animation->delay) {
        animation->delay -= animation_dt;
        continue;
      }
      animation_dt -= animation->delay;
      animation->delay = 0;
    }

    float step = fminf(animation_dt, animation->duration_left);
    animation->duration_left -= step;
    if (animation->duration_left <= 0.0f)
      animation->flag_finished = 1;

    le_animation_addr animation_addr_before_callback = (le_animation_addr){
        .animation_system_addr = animation_system_addr,
        .animation = lpool_handle_at(&animation_system->pool_animation, i),
    };

    if (animation->callback_on_update) {
      animation->callback_on_update(animation_addr_before_callback,
                                    animation->data_on_update, step);
    }

    animation = le_animation_get(animation_addr_before_callback);
    animation_system = le_animation_system_get(animation_system_addr);
    if (!animation_system) {
      break;
    }
    if (!animation) {
      continue;
    }

    if (animation->flag_finished) {
      if (animation->callback_on_finish) {
        animation->callback_on_finish(animation_addr_before_callback,
                                      animation->data_on_finish);
      }
      le_animation_remove_if_exists(animation_addr_before_callback);
      animation_system = le_animation_system_get(animation_system_addr);
      if (!animation_system) { // callback_on_finish may remove this.
        break;
      }
    }
  }
}

void le_animation_reserve(le_animation_system_addr animation_system_addr,
                          size_t size) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    LE_ERROR_CRITICAL("le_animation_reserve: animation_system does not exist");
    return;
  }

  lpool_reserve(&animation_system->pool_animation, size);
}

le_animation_addr
le_animation_create(le_animation_system_addr animation_system_addr,
                    le_animation_create_data *animation_create_data) {
  if (!animation_create_data) {
    LE_ERROR_CRITICAL(
        "le_animation_create: animation_create_data cant be null");
    return (le_animation_addr){0};
  }

  le_animation_system *animation_system =
      le_animation_system_get(animation_system_addr);
  if (!animation_system) {
    LE_ERROR_CRITICAL("le_animation_create: animation_system does not exist");
    return (le_animation_addr){0};
  }

  size_t finish_size = animation_create_data->data_on_finish_size;
  size_t update_size = animation_create_data->data_on_update_size;
  size_t data_on_update_offset = LE_ALIGN_UP(
      animation_create_data->data_on_finish_size, alignof(max_align_t));
  size_t data_total_size =
      ((0 < finish_size) ? data_on_update_offset : 0) + update_size;

  if (!animation_create_data->data_on_finish && finish_size > 0) {
    LE_ERROR_CRITICAL("le_animation_create: data_on_finish_size > 0 but "
                      "data_on_finish is NULL");
    return (le_animation_addr){0};
  }

  if (animation_create_data->data_on_finish && !finish_size) {
    LE_ERROR_CRITICAL("le_animation_create: data_on_finish exists but "
                      "data_on_finish_size is 0");
    return (le_animation_addr){0};
  }

  if (!animation_create_data->data_on_update && update_size > 0) {
    LE_ERROR_CRITICAL("le_animation_create: data_on_update_size > 0 but "
                      "data_on_update is NULL");
    return (le_animation_addr){0};
  }

  if (animation_create_data->data_on_update && !update_size) {
    LE_ERROR_CRITICAL("le_animation_create: data_on_update exists but "
                      "data_on_update_size is 0");
    return (le_animation_addr){0};
  }

  if (!(animation_create_data->duration >= 0.0f) ||
      !(animation_create_data->delay >= 0.0f)) {
    LE_ERROR_CRITICAL(
        "le_animation_create: duration and delay must be positive or zero");
    return (le_animation_addr){0};
  }

  le_animation_addr new_animation_addr = (le_animation_addr){
      .animation_system_addr = animation_system_addr,
      .animation = lpool_add(&animation_system->pool_animation),
  };

  le_animation *new_animation = le_animation_get(new_animation_addr);

  *new_animation = (le_animation){
      .callback_on_finish = animation_create_data->callback_on_finish,
      .callback_on_update = animation_create_data->callback_on_update,
      .duration_left = animation_create_data->duration,
      .delay = animation_create_data->delay,
      .created_at_update = animation_system->update_counter,
  };

  if (data_total_size > 0) {
    new_animation->data = le_malloc(data_total_size);

    if (finish_size > 0) {
      new_animation->data_on_finish = new_animation->data;
      memcpy(new_animation->data_on_finish,
             animation_create_data->data_on_finish, finish_size);
    }

    if (update_size > 0) {
      new_animation->data_on_update =
          (uint8_t *)new_animation->data + data_on_update_offset;
      memcpy(new_animation->data_on_update,
             animation_create_data->data_on_update, update_size);
    }
  }

  return new_animation_addr;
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

  le_animation_free(animation);
  lpool_remove_if_exists(&animation_system->pool_animation,
                         animation_addr.animation);
}

void le_animation_remove(le_animation_addr animation_addr) {
  le_animation_system *animation_system =
      le_animation_system_get(animation_addr.animation_system_addr);
  if (!animation_system) {
    LE_ERROR_CRITICAL("le_animation_remove: animation_system does not exist");
    return;
  }
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    LE_ERROR_CRITICAL("le_animation_remove: animation does not exist");
    return;
  }

  le_animation_free(animation);
  lpool_remove(&animation_system->pool_animation, animation_addr.animation);
}

void le_animation_pause(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    LE_ERROR_CRITICAL("le_animation_pause: animation does not exist");
    return;
  }

  animation->flag_paused = 1;
}

void le_animation_continue(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    LE_ERROR_CRITICAL("le_animation_continue: animation does not exist");
    return;
  }

  animation->flag_paused = 0;
}

void le_animation_finish(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    LE_ERROR_CRITICAL("le_animation_continue: animation does not exist");
    return;
  }

  if (animation->flag_finished) {
    return;
  }
  animation->flag_finished = 1;

  if (animation->callback_on_finish) {
    animation->callback_on_finish(animation_addr, animation->data_on_finish);
  }

  // callback may remove its own animation
  le_animation_remove_if_exists(animation_addr);
}

void le_animation_finish_without_callback(le_animation_addr animation_addr) {
  le_animation *animation = le_animation_get(animation_addr);
  if (!animation) {
    LE_ERROR_CRITICAL("le_animation_continue: animation does not exist");
    return;
  }

  le_animation_remove(animation_addr);
}
