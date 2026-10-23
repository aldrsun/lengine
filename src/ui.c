#include "ui.h"

#include <math.h>
#include <string.h>

#include <raylib.h>
#include <raymath.h>

#include "animation.h"
#include "event.h"
#include "lerror.h"
#include "lmemory.h"

// { STATIC HELPERS
static inline void le_ui_element_destroy_now_without_check(le_ui_element_addr);
static inline void
le_ui_element_destroy_now_if_exist(le_ui_element_addr ui_element_addr);

static int le_ui_system_still_active(le_ui_system_addr ui_system_addr) {
  if (!le_ui_system_get(ui_system_addr)) {
    return 0;
  }
  if (!le_ui_listeners.flag_listeners_registered) {
    return 1;
  }
  return lpool_handle_equal(le_ui_listeners.ui_system_addr, ui_system_addr);
}

static void le_ui_element_set_visual_state(le_ui_element *ui_element,
                                           le_renderable_button_state state) {
  if (ui_element->type != LE_UI_BUTTON || !ui_element->flag_renderable_exists) {
    return;
  }
  le_renderable_button_change_state(ui_element->renderable_addr, state);
}

static int le_ui_context_get_camera(le_ui_context *ui_context,
                                    Camera2D *camera) {
  le_render_context *render_context =
      le_render_context_get(ui_context->render_context_addr);
  if (!render_context || !render_context->flag_use_camera2d) {
    return 0;
  }
  le_render_system *render_system =
      le_render_system_get(ui_context->render_context_addr.system_addr);
  if (!render_system) {
    return 0;
  }
  *camera = render_system->camera2d;
  return 1;
}

static Vector2 le_ui_context_physics_to_render(le_ui_context *ui_context,
                                               Vector2 in) {
  if (ui_context->physics_to_render_transformation) {
    return ui_context->physics_to_render_transformation(in);
  }
  return in;
}

static Vector2 le_ui_context_size_to_render(le_ui_context *ui_context,
                                            Vector2 size) {
  Vector2 size_render = le_ui_context_physics_to_render(ui_context, size);
  size_render.x = fabsf(size_render.x);
  size_render.y = fabsf(size_render.y);
  return size_render;
}

static Vector2 le_ui_context_mouse_to_local(le_ui_context *ui_context,
                                            Vector2 mouse_position) {
  Camera2D camera;
  if (le_ui_context_get_camera(ui_context, &camera)) {
    mouse_position = GetScreenToWorld2D(
        GetWorldToScreen2D(mouse_position, le_render_manager.window_camera),
        camera);
  }
  if (ui_context->render_to_physics_transformation) {
    mouse_position =
        ui_context->render_to_physics_transformation(mouse_position);
  }
  return mouse_position;
}
// } STATIC HELPERS

// CONTAINER FUNCTIONS
// {

le_ui_system_list le_ui_manager = {0};

void le_ui_manager_reset(void) {
  if (!le_ui_manager.pool_ui_system.flag_initialized)
    return;

  size_t ui_system_count = le_ui_manager.pool_ui_system.count;
  for (size_t sindex = 0; sindex < ui_system_count; sindex++) {
    le_ui_system_addr ui_system_addr =
        lpool_handle_at(&le_ui_manager.pool_ui_system, sindex);
    if (!le_ui_system_get(ui_system_addr)) {
      continue;
    }

    le_ui_system_remove(ui_system_addr);
  }

  lpool_free(&le_ui_manager.pool_ui_system);

  le_ui_event_state = (le_ui_event_data){0};
  if (le_ui_listeners.flag_listeners_registered) {
    le_ui_listeners_remove();
  }
}

le_ui_system_addr
le_ui_system_create(le_render_system_addr render_system_addr,
                    le_animation_system_addr animation_system_addr) {
  if (!le_ui_manager.pool_ui_system.flag_initialized) {
    lpool_init(&le_ui_manager.pool_ui_system, sizeof(le_ui_system));
  }

  le_ui_system_addr new_system_addr = lpool_add(&le_ui_manager.pool_ui_system);
  le_ui_system *new_ui_system = le_ui_system_get(new_system_addr);
  lpool_init(&new_ui_system->pool_ui_context, sizeof(le_ui_context));
  lpool_init(&new_ui_system->pool_element_remove_queue,
             sizeof(le_ui_element_addr));
  new_ui_system->render_system_addr = render_system_addr;
  new_ui_system->animation_system_addr = animation_system_addr;
  return new_system_addr;
}

void le_ui_system_remove(le_ui_system_addr ui_system_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_system_remove: ui_system does not exist");
    return;
  }
  le_ui_system_reset(ui_system_addr);

  if (le_ui_listeners.flag_listeners_registered &&
      lpool_handle_equal(le_ui_listeners.ui_system_addr, ui_system_addr)) {
    le_ui_listeners_remove();
    le_ui_event_state = (le_ui_event_data){0};
  }

  lpool_free(&ui_system->pool_ui_context);
  lpool_free(&ui_system->pool_element_remove_queue);
  lpool_remove(&le_ui_manager.pool_ui_system, ui_system_addr);
}

void le_ui_system_reset(le_ui_system_addr ui_system_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_system_reset: ui_system does not exist");
    return;
  }

  if (!ui_system->pool_ui_context.flag_initialized) {
    LE_ERROR_CRITICAL("le_ui_system_reset: pool_ui_context is not initialized");
    return;
  }

  size_t ui_context_count = ui_system->pool_ui_context.count;
  for (size_t i = 0; i < ui_context_count; i++) {
    if (!le_ui_context_get_at(ui_system, i))
      continue;
    le_ui_context_remove((le_ui_context_addr){
        .system_addr = ui_system_addr,
        .context = lpool_handle_at(&ui_system->pool_ui_context, i),
    });
  }

  lpool_clear(&ui_system->pool_ui_context);
  lpool_clear(&ui_system->pool_element_remove_queue);

  if (le_ui_listeners.flag_listeners_registered &&
      lpool_handle_equal(le_ui_listeners.ui_system_addr, ui_system_addr)) {
    le_ui_event_state = (le_ui_event_data){0};
  }
}

static void le_ui_event_state_forget(le_ui_element_addr *ui_element_addr) {
  if (le_ui_event_state.is_hovered_exists &&
      le_ui_is_equal_element_addr(&le_ui_event_state.hovered, ui_element_addr))
    le_ui_event_state.is_hovered_exists = 0;
  if (le_ui_event_state.is_pressed_exists &&
      le_ui_is_equal_element_addr(&le_ui_event_state.pressed, ui_element_addr))
    le_ui_event_state.is_pressed_exists = 0;
  if (le_ui_event_state.is_rpressed_exists &&
      le_ui_is_equal_element_addr(&le_ui_event_state.rpressed, ui_element_addr))
    le_ui_event_state.is_rpressed_exists = 0;
}

static void
le_ui_event_state_forget_context(le_ui_context_addr *ui_context_addr) {
  int *exists[3] = {
      &le_ui_event_state.is_hovered_exists,
      &le_ui_event_state.is_pressed_exists,
      &le_ui_event_state.is_rpressed_exists,
  };
  le_ui_element_addr *addrs[3] = {
      &le_ui_event_state.hovered,
      &le_ui_event_state.pressed,
      &le_ui_event_state.rpressed,
  };
  for (size_t i = 0; i < 3; i++) {
    if (!*exists[i] || !le_ui_is_equal_context_addr(&addrs[i]->context_addr,
                                                    ui_context_addr)) {
      continue;
    }
    le_ui_element *ui_element = le_ui_element_get(*addrs[i]);
    if (ui_element) {
      le_ui_element_set_visual_state(ui_element,
                                     LE_RENDERABLE_BUTTON_STATE_DEFAULT);
    }
    *exists[i] = 0;
  }
}

void le_ui_system_apply_element_remove(le_ui_system_addr ui_system_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL(
        "le_ui_system_apply_element_remove: ui_system does not exist");
    return;
  }

  size_t remove_queue_count = ui_system->pool_element_remove_queue.count;
  for (size_t i = 0; i < remove_queue_count; i++) {
    le_ui_element_addr *ui_element_addr =
        lpool_get_at(&ui_system->pool_element_remove_queue, i);
    if (!ui_element_addr) {
      continue;
    }

    le_ui_element_destroy_now_if_exist(*ui_element_addr);
  }

  lpool_clear(&ui_system->pool_element_remove_queue);
}

le_ui_context_addr le_ui_context_create(le_ui_system_addr ui_system_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_context_create: ui_system does not exist");
    return (le_ui_context_addr){0};
  }

  le_ui_context_addr new_context_addr = {.system_addr = ui_system_addr};
  lpool_handle new_context_handle = lpool_add(&ui_system->pool_ui_context);
  new_context_addr.context = new_context_handle;

  le_ui_context *new_ui_context = le_ui_context_get(new_context_addr);

  lpool_init(&new_ui_context->pool_ui_element, sizeof(le_ui_element));

  new_ui_context->render_context_addr = le_render_context_create(
      ui_system->render_system_addr, LE_RENDER_CONTEXT_2D);

  new_ui_context->flag_handle_events = 1;

  return new_context_addr;
}

void le_ui_context_set_world_space(
    le_ui_context_addr ui_context_addr,
    Vector2 (*physics_to_render_transformation)(Vector2 in),
    Vector2 (*render_to_physics_transformation)(Vector2 in)) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL(
        "le_ui_context_set_world_space: ui_context does not exist");
    return;
  }

  le_render_context *render_context =
      le_render_context_get(ui_context->render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL("le_ui_context_set_world_space: ui_context's "
                      "render_context does not exist");
    return;
  }

  render_context->flag_use_camera2d = 1;
  ui_context->physics_to_render_transformation =
      physics_to_render_transformation;
  ui_context->render_to_physics_transformation =
      render_to_physics_transformation;
}

void le_ui_context_make_active(le_ui_context_addr ui_context_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_context_make_active: ui_context does not exist");
    return;
  }
  ui_context->flag_handle_events = 1;

  le_render_context_make_active(ui_context->render_context_addr);
}

void le_ui_context_make_deactive(le_ui_context_addr ui_context_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_context_make_deactive: ui_context does not exist");
    return;
  }
  ui_context->flag_handle_events = 0;
  le_ui_event_state_forget_context(&ui_context_addr);

  le_render_context_make_deactive(ui_context->render_context_addr);
}

void le_ui_context_remove(le_ui_context_addr ui_context_addr) {
  le_ui_system *ui_system = le_ui_system_get(ui_context_addr.system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_context_remove: ui_system does not exist");
    return;
  }

  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_context_remove: ui_context does not exist");
    return;
  }

  le_ui_context_reset(ui_context_addr);
  le_render_context_remove(ui_context->render_context_addr);

  lpool_free(&ui_context->pool_ui_element);
  lpool_remove(&ui_system->pool_ui_context, ui_context_addr.context);
}

void le_ui_context_reset(le_ui_context_addr ui_context_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_context_reset: ui_context does not exist");
    return;
  }

  if (!ui_context->pool_ui_element.flag_initialized) {
    LE_ERROR_CRITICAL(
        "le_ui_context_reset: pool_ui_element is not initialized");
    return;
  }

  size_t element_count = ui_context->pool_ui_element.count;
  for (size_t i = 0; i < element_count; i++) {
    if (!le_ui_element_get_at(ui_context, i))
      continue;

    le_ui_element_destroy_now_without_check((le_ui_element_addr){
        .context_addr = ui_context_addr,
        .element = lpool_handle_at(&ui_context->pool_ui_element, i),
    });
  }

  le_render_context_reset(ui_context->render_context_addr);
}

le_ui_element_addr le_ui_element_create(le_ui_context_addr ui_context_addr,
                                        int flag_create_renderable) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_element_create: ui_context_does not exist");
    return (le_ui_element_addr){0};
  }

  le_ui_element_addr new_ui_element_addr = {
      .context_addr = ui_context_addr,
  };

  lpool_handle new_element_handle = lpool_add(&ui_context->pool_ui_element);
  new_ui_element_addr.element = new_element_handle;

  le_ui_element *new_element =
      le_ui_element_get_at(ui_context, new_element_handle.index);

  if (flag_create_renderable) {
    le_renderable_addr renderable_addr =
        le_renderable_create(ui_context->render_context_addr);
    new_element->renderable_addr = renderable_addr;
    new_element->flag_renderable_exists = 1;
  }

  lpool_init(&new_element->pool_animation_addr, sizeof(le_animation_addr));
  return new_ui_element_addr;
}

void le_ui_element_disable(le_ui_element_addr ui_element_addr) {
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_disable: ui_element does not exist");
    return;
  }

  // disable only the active (and visible etc.) child.
  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_button_double_state *double_state = &ui_element->button_double_state;
    double_state->flag_enabled = 0;
    le_ui_element_disable(double_state->buttons[double_state->active_button]);
    return;
  }

  le_ui_element_set_visual_state(ui_element,
                                 LE_RENDERABLE_BUTTON_STATE_DEFAULT);
  le_ui_event_state_forget(&ui_element_addr);
  ui_element->flag_handle_events = 0;

  if (ui_element->flag_renderable_exists) {
    le_renderable *renderable =
        le_ui_element_get_renderable_ptr(ui_element_addr);
    if (!renderable) {
      LE_ERROR_CRITICAL(
          "le_ui_element_disable: ui_element's renderable does not exist");
      return;
    }
    renderable->flag_hidden = 1;
  }
}

void le_ui_element_enable(le_ui_element_addr ui_element_addr) {
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_enable: ui_element does not exist");
    return;
  }

  // enable only its active child.
  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_button_double_state *double_state = &ui_element->button_double_state;
    double_state->flag_enabled = 1;
    le_ui_element_enable(double_state->buttons[double_state->active_button]);
    return;
  }

  ui_element->flag_handle_events = 1;

  if (ui_element->flag_renderable_exists) {
    le_renderable *renderable =
        le_ui_element_get_renderable_ptr(ui_element_addr);
    if (!renderable) {
      LE_ERROR_CRITICAL(
          "le_ui_element_enable: ui_element's renderable does not exist");
      return;
    }
    renderable->flag_hidden = 0;
  }
}

static void le_ui_element_sync_renderable(le_ui_context *ui_context,
                                          le_ui_element *ui_element) {
  Vector2 position = ui_element->position;
  Vector2 size = ui_element->size;
  Vector2 size_render =
    le_ui_context_physics_to_render(ui_context, ui_element->size);

  if (size_render.x < 0.0f) {
    position.x += size.x;
    size_render.x = -size_render.x;
  }
  if (size_render.y < 0.0f) {
    position.y += size.y;
    size_render.y = -size_render.y;
  }

  le_renderable_ui_set_position(
      ui_element->renderable_addr,
      le_ui_context_physics_to_render(ui_context, position));
  le_renderable_ui_set_size(ui_element->renderable_addr, size_render);
}

void le_ui_element_set_position(le_ui_element_addr ui_element_addr,
                                Vector2 position) {
  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_element_set_position: ui_context does not exist");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_set_position: ui_element does not exist");
    return;
  }

  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_element_set_position(ui_element->button_double_state.buttons[0],
                               position);
    le_ui_element_set_position(ui_element->button_double_state.buttons[1],
                               position);
  }

  ui_element->position = position;

  if (ui_element->flag_renderable_exists) {
    le_ui_element_sync_renderable(ui_context, ui_element);
   /*
    le_renderable_ui_set_position(
        ui_element->renderable_addr,
        le_ui_context_physics_to_render(ui_context, position));
        */
  }
}

void le_ui_element_move(le_ui_element_addr ui_element_addr,
                        Vector2 displacement) {
  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_element_move: ui_context does not exist");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_move: ui_element does not exist");
    return;
  }

  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_element_move(ui_element->button_double_state.buttons[0],
                       displacement);
    le_ui_element_move(ui_element->button_double_state.buttons[1],
                       displacement);
  }

  ui_element->position = Vector2Add(ui_element->position, displacement);

  if (ui_element->flag_renderable_exists) {
    le_ui_element_sync_renderable(ui_context, ui_element);
    /*
    le_renderable_ui_move(
        ui_element->renderable_addr,
        le_ui_context_physics_to_render(ui_context, displacement));
        */
  }
}

void le_ui_element_set_size(le_ui_element_addr ui_element_addr, Vector2 size) {
  if (size.x <= 0.0f || size.y <= 0.0f) {
    LE_ERROR_CRITICAL(
        "le_ui_element_set_size: size.x and size.y must be positive");
    return;
  }

  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_element_set_size: ui_context does not exist");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_set_size: ui_element does not exist");
    return;
  }

  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_element_set_size(ui_element->button_double_state.buttons[0], size);
    le_ui_element_set_size(ui_element->button_double_state.buttons[1], size);
  }

  ui_element->size = size;

  if (ui_element->flag_renderable_exists) {
    le_ui_element_sync_renderable(ui_context, ui_element);
    /*
    le_renderable_ui_set_size(ui_element->renderable_addr,
    le_ui_context_size_to_render(ui_context, size));
    */
  }
}

// { ANIMATION
void le_ui_context_animations_pause(le_ui_context_addr ui_context_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL(
        "le_ui_context_animations_pause: ui_context does not exist");
    return;
  }

  size_t element_count = ui_context->pool_ui_element.count;
  for (size_t ielement = 0; ielement < element_count; ielement++) {
    le_ui_element *ui_element = le_ui_element_get_at(ui_context, ielement);
    if (!ui_element) {
      continue;
    }

    size_t animation_count = ui_element->pool_animation_addr.count;
    for (size_t ianim = 0; ianim < animation_count; ianim++) {
      le_animation_addr *animation_addr = (le_animation_addr *)lpool_get_at(
          &ui_element->pool_animation_addr, ianim);
      if (!animation_addr) {
        continue;
      }
      if (!le_animation_get(*animation_addr)) {
        lpool_remove(&ui_element->pool_animation_addr,
                     lpool_handle_at(&ui_element->pool_animation_addr, ianim));
        continue;
      }
      le_animation_pause(*animation_addr);
    }
  }
}

void le_ui_context_animations_continue(le_ui_context_addr ui_context_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL(
        "le_ui_context_animations_continue: ui_context does not exist");
    return;
  }

  size_t element_count = ui_context->pool_ui_element.count;
  for (size_t ielement = 0; ielement < element_count; ielement++) {
    le_ui_element *ui_element = le_ui_element_get_at(ui_context, ielement);
    if (!ui_element) {
      continue;
    }

    size_t animation_count = ui_element->pool_animation_addr.count;
    for (size_t ianim = 0; ianim < animation_count; ianim++) {
      le_animation_addr *animation_addr = (le_animation_addr *)lpool_get_at(
          &ui_element->pool_animation_addr, ianim);
      if (!animation_addr) {
        continue;
      }
      if (!le_animation_get(*animation_addr)) {
        lpool_remove(&ui_element->pool_animation_addr,
                     lpool_handle_at(&ui_element->pool_animation_addr, ianim));
        continue;
      }
      le_animation_continue(*animation_addr);
    }
  }
}

void le_ui_animation_create_move(Vector2 target, float duration, float delay,
                                 le_ui_element_addr ui_element_addr) {
  le_ui_system *ui_system =
      le_ui_system_get(ui_element_addr.context_addr.system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_animation_create_move: ui_system does not exist");
    return;
  }

  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    LE_ERROR_CRITICAL("le_ui_animation_create_move: ui_context does not exist");
    return;
  }

  if (!le_animation_system_get(ui_system->animation_system_addr)) {
    LE_ERROR_CRITICAL(
        "le_ui_animation_create_move: animation_system does not exist");
    return;
  }

  if (!(duration > 0.0f)) {
    LE_ERROR_CRITICAL("le_ui_animation_create_move: duration must be positive");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_animation_create_move: ui_element does not exist");
    return;
  }

  // element position is already in physics coords
  Vector2 current_position = ui_element->position;

  le_ui_animation_move animation_move = (le_ui_animation_move){
      .speed = (Vector2){(target.x - current_position.x) / duration,
                         (target.y - current_position.y) / duration},
      .ui_element_addr = ui_element_addr,
  };

  le_animation_create_data animation_create_data = (le_animation_create_data){
      .callback_on_update = le_ui_animation_move_on_update,
      .callback_on_finish = le_ui_animation_move_on_finish,
      .data_on_update = &animation_move,
      .data_on_finish = &animation_move,
      .data_on_update_size = sizeof(le_ui_animation_move),
      .data_on_finish_size = sizeof(le_ui_animation_move),
      .delay = delay,
      .duration = duration,
  };

  le_animation_addr new_animation_addr = le_animation_create(
      ui_system->animation_system_addr, &animation_create_data);

  lpool_handle new_element_animation_handle =
      lpool_add(&ui_element->pool_animation_addr);
  le_animation_addr *new_element_animation = (le_animation_addr *)lpool_get(
      &ui_element->pool_animation_addr, new_element_animation_handle);
  *new_element_animation = new_animation_addr;
}

void le_ui_animation_move_on_finish(le_animation_addr animation_addr,
                                    void *animation_move_vptr) {
  le_ui_animation_move *animation_move =
      (le_ui_animation_move *)animation_move_vptr;

  le_ui_element *element = le_ui_element_get(animation_move->ui_element_addr);
  if (!element) {
    return;
  }

  size_t element_animation_count = element->pool_animation_addr.count;
  for (size_t i = 0; i < element_animation_count; i++) {
    le_animation_addr *element_animation_addr =
        lpool_get_at(&element->pool_animation_addr, i);
    if (!element_animation_addr) {
      continue;
    }
    if (le_animation_is_equal_animation_addr(element_animation_addr,
                                             &animation_addr)) {
      lpool_remove(&element->pool_animation_addr,
                   lpool_handle_at(&element->pool_animation_addr, i));
    }
  }
}

void le_ui_animation_move_on_update(le_animation_addr animation_addr,
                                    void *animation_move_vptr, float dt) {
  le_ui_animation_move *animation_move =
      (le_ui_animation_move *)animation_move_vptr;

  le_ui_element *element = le_ui_element_get(animation_move->ui_element_addr);
  if (!element) {
    if (le_animation_get(animation_addr)) {
      le_animation_finish_without_callback(animation_addr);
    }
    return;
  }

  le_ui_element_move(animation_move->ui_element_addr,
                     Vector2Scale(animation_move->speed, dt));
}
// } ANIMATION
static inline void
le_ui_element_destroy_now_without_check(le_ui_element_addr ui_element_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);

  le_ui_event_state_forget(&ui_element_addr);

  le_ui_element_reset(ui_element_addr);

  lpool_free(&ui_element->pool_animation_addr);
  lpool_remove(&ui_context->pool_ui_element, ui_element_addr.element);
}

static inline void
le_ui_element_destroy_now_if_exist(le_ui_element_addr ui_element_addr) {
  le_ui_context *ui_context = le_ui_context_get(ui_element_addr.context_addr);
  if (!ui_context) {
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    return;
  }

  le_ui_element_destroy_now_without_check(ui_element_addr);
}

void le_ui_element_remove(le_ui_element_addr ui_element_addr) {
  le_ui_system *ui_system =
      le_ui_system_get(ui_element_addr.context_addr.system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL("le_ui_element_remove: ui_system does not exist");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_remove: ui_element does not exist");
    return;
  }

  // we allow double remove in this function
  // because button_double_state removes its own children,
  // and le_ui_context_reset iterates over all of its ui elements,
  // hittind children's remove twice
  // later, it may help other nested le_ui_elements.
  if (ui_element->flag_queued_for_delete) {
    return;
  }

  lpool_handle new_remove_queue_entry_handle =
      lpool_add(&ui_system->pool_element_remove_queue);
  le_ui_element_addr *new_remove_queue_entry = lpool_get(
      &ui_system->pool_element_remove_queue, new_remove_queue_entry_handle);
  *new_remove_queue_entry = ui_element_addr;

  ui_element->flag_queued_for_delete = 1;

  if (ui_element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_element_remove(ui_element->button_double_state.buttons[0]);
    le_ui_element_remove(ui_element->button_double_state.buttons[1]);
  }

  ui_element->flag_handle_events = 0;
  le_ui_event_state_forget(&ui_element_addr);
  // le_ui_system_apply_element_remove will be called before rendering,
  // so we dont need to do anything for rendering.
}

void le_ui_element_reset(le_ui_element_addr ui_element_addr) {
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_element_reset: ui_element does not exist");
    return;
  }

  if (!ui_element->pool_animation_addr.flag_initialized) {
    LE_ERROR_CRITICAL("le_ui_element_reset: ui_element's pool_animation_addr "
                      "is not initialized");
    return;
  }

  size_t animation_count = ui_element->pool_animation_addr.count;
  for (size_t i = 0; i < animation_count; i++) {
    le_animation_addr *animation_addr =
        (le_animation_addr *)lpool_get_at(&ui_element->pool_animation_addr, i);
    if (!animation_addr) {
      continue;
    }
    le_animation_remove_if_exists(*animation_addr);
  }
  lpool_clear(&ui_element->pool_animation_addr);

  // removing a renderable does not depend on the element type
  if (ui_element->flag_renderable_exists) {
    le_renderable_remove(ui_element->renderable_addr);
  }
  ui_element->flag_renderable_exists = 0;
  ui_element->renderable_addr = (le_renderable_addr){0};
}

// } // CONTAINER FUNCTIONS

le_ui_element_addr
le_ui_button_create(le_ui_context_addr context_addr,
                    le_ui_button_create_data *button_create_data) {
  if (!button_create_data) {
    LE_ERROR_CRITICAL("le_ui_button_create: button_create_data cant be NULL");
    return (le_ui_element_addr){0};
  }
  if (!(button_create_data->size.x > 0.0f) ||
      !(button_create_data->size.y > 0.0f)) {
    LE_ERROR_CRITICAL(
        "le_ui_button_create: button's size.x and size.y must be positive");
    return (le_ui_element_addr){0};
  }
  if (button_create_data->render_type !=
          LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR &&
      button_create_data->render_type !=
          LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    LE_ERROR_CRITICAL("le_ui_button_create: unknown render_type");
    return (le_ui_element_addr){0};
  }

  le_ui_element_addr ui_element_addr = le_ui_element_create(context_addr, 1);

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_button_create: ui_element creation failed");
    return (le_ui_element_addr){0};
  }

  ui_element->flag_is_draggable = button_create_data->flag_is_draggable;
  ui_element->flag_handle_events = 1;
  ui_element->type = LE_UI_BUTTON;

  ui_element->button = (le_ui_button){
      .callback_hover = button_create_data->callback_hover,
      .callback_press = button_create_data->callback_press,
      .callback_rpress = button_create_data->callback_rpress,
      .callback_drag = button_create_data->callback_drag,
      .event_hover = button_create_data->event_hover,
      .event_press = button_create_data->event_press,
      .event_rpress = button_create_data->event_rpress,
      .event_drag = button_create_data->event_drag,
  };

  le_ui_button *ui_button = (le_ui_button *)&ui_element->button;
  if (button_create_data->hover_data) {
    ui_button->hover_data = *button_create_data->hover_data;
  }
  if (button_create_data->press_data) {
    ui_button->press_data = *button_create_data->press_data;
  }
  if (button_create_data->rpress_data) {
    ui_button->rpress_data = *button_create_data->rpress_data;
  }
  if (button_create_data->drag_data) {
    ui_button->drag_data = *button_create_data->drag_data;
  }

  le_ui_context *context = le_ui_context_get(context_addr);
  Vector2 render_position =
      le_ui_context_physics_to_render(context, button_create_data->position);
  Vector2 render_size =
      le_ui_context_size_to_render(context, button_create_data->size);

  le_renderable *renderable = le_renderable_get(ui_element->renderable_addr);
  renderable->type = LE_RENDERABLE_BUTTON;

  if (button_create_data->render_type ==
      LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {

    le_renderable_button_render_type_color *color_data =
        (le_renderable_button_render_type_color *)le_malloc(
            sizeof(le_renderable_button_render_type_color) * 1);
    *color_data = (le_renderable_button_render_type_color){
        .font_size = button_create_data->color_data.font_size,
        .font_spacing = button_create_data->color_data.font_spacing,
        .color_current = button_create_data->color_data.color_default,
        .color_default = button_create_data->color_data.color_default,
        .color_hover = button_create_data->color_data.color_hover,
        .color_press = button_create_data->color_data.color_press,
        .color_foreground = button_create_data->color_data.color_foreground,
        .color_border = button_create_data->color_data.color_border,
        .border_thickness = button_create_data->color_data.border_thickness,
        .font = button_create_data->color_data.font,
    };
    if (button_create_data->color_data.text) {
      color_data->text =
          le_malloc(strlen(button_create_data->color_data.text) + 1);
      memcpy(color_data->text, button_create_data->color_data.text,
             strlen(button_create_data->color_data.text) + 1);
    } else {
      color_data->text = NULL;
    }
    renderable->button = (le_renderable_button){
        .position = render_position,
        .size = render_size,
        .state = LE_RENDERABLE_BUTTON_STATE_DEFAULT,
        .render_type = LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR,
        .render_data = (void *)color_data};
  } else if (button_create_data->render_type ==
             LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    le_renderable_button_render_type_texture *texture_data =
        (le_renderable_button_render_type_texture *)le_malloc(
            sizeof(le_renderable_button_render_type_texture) * 1);
    texture_data->texture = button_create_data->texture_data.texture;

    renderable->button = (le_renderable_button){
        .position = render_position,
        .size = render_size,
        .state = LE_RENDERABLE_BUTTON_STATE_DEFAULT,
        .render_type = LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE,
        .render_data = (void *)texture_data};
  }

  ui_element->position = button_create_data->position;
  ui_element->size = button_create_data->size;

  le_renderable_button_initialize(&renderable->button);
  return ui_element_addr;
}

le_ui_element_addr le_ui_button_double_state_create(
    le_ui_context_addr context_addr,
    le_ui_button_create_data *button1_create_data,
    le_ui_button_create_data *button2_create_data) {

  le_ui_element_addr ui_element_addr = le_ui_element_create(context_addr, 0);

  le_ui_element_addr button1_addr =
      le_ui_button_create(context_addr, button1_create_data);
  le_ui_element_addr button2_addr =
      le_ui_button_create(context_addr, button2_create_data);
  if (lpool_handle_is_null(button1_addr.element) ||
      lpool_handle_is_null(button2_addr.element)) {
    LE_ERROR_CRITICAL(
        "le_ui_button_double_state_create: button creation failed");
    return (le_ui_element_addr){0};
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  ui_element->flag_is_draggable = 0;
  ui_element->flag_handle_events = 0;
  ui_element->type = LE_UI_BUTTON_DOUBLE_STATE;

  ui_element->button_double_state.buttons[0] = button1_addr;
  ui_element->button_double_state.buttons[1] = button2_addr;

  ui_element->position = button1_create_data->position;
  ui_element->size =
      Vector2Max(button1_create_data->size, button2_create_data->size);
  ui_element->button_double_state.active_button = 0;
  ui_element->button_double_state.flag_enabled = 1;
  le_ui_element_disable(ui_element->button_double_state.buttons[1]);
  return ui_element_addr;
}

void le_ui_button_double_state_change_state(le_ui_element_addr ui_element_addr,
                                            uint8_t state) {
  if (state > 1) {
    LE_ERROR_CRITICAL(
        "le_ui_button_double_state_change_state: state should be 0 or 1");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL(
        "le_ui_button_double_state_change_state: ui_element does not exist");
    return;
  }
  le_ui_button_double_state *double_state = &ui_element->button_double_state;
  le_ui_element_addr old_button =
      double_state->buttons[double_state->active_button];
  le_ui_element_addr new_button = double_state->buttons[state];
  uint8_t flag_enabled = double_state->flag_enabled;
  double_state->active_button = state;

  le_ui_element_disable(old_button);
  if (flag_enabled) {
    le_ui_element_enable(new_button);
  }
}

// EVENT LISTENERS
// {
le_ui_event_data le_ui_event_state;
le_ui_listeners_data le_ui_listeners;

void le_ui_listeners_register(le_ui_system_addr ui_system_addr,
                              le_event_system_addr event_system) {
  if (le_ui_listeners.flag_listeners_registered) {
    le_ui_listeners_remove();
  }

  void *ui_system_addr_vptr = &le_ui_listeners.ui_system_addr;
  le_ui_listeners = (le_ui_listeners_data){
      .ui_system_addr = ui_system_addr,
      .flag_listeners_registered = 1,
      .le_ui_mouse_move_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_MOVE},
          le_ui_mouse_move, ui_system_addr_vptr),
      .le_ui_mouse_press_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_PRESS_L},
          le_ui_mouse_press, ui_system_addr_vptr),
      .le_ui_mouse_release_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_RELEASE_L},
          le_ui_mouse_release, ui_system_addr_vptr),
      .le_ui_mouse_rpress_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_PRESS_R},
          le_ui_mouse_rpress, ui_system_addr_vptr),
      .le_ui_mouse_rrelease_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_RELEASE_R},
          le_ui_mouse_rrelease, ui_system_addr_vptr),
      .le_ui_mouse_drag_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_DRAG_L},
          le_ui_mouse_drag, ui_system_addr_vptr),
  };
}

void le_ui_listeners_remove(void) {
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_move_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_press_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_rpress_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_release_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_rrelease_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_drag_listener);
  le_ui_listeners = (le_ui_listeners_data){0};
}

void le_ui_mouse_move(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = *(le_ui_system_addr *)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_move.x, event_data->mouse_move.y},
      le_render_manager.window_camera);
  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
}

static void le_ui_mouse_press_common(le_ui_system_addr ui_system_addr,
                                     le_data *event_data,
                                     int *is_pressed_exists,
                                     le_ui_element_addr *pressed) {
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);

  // has user defined callbacks running inside this
  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
  if (!le_ui_system_still_active(ui_system_addr) ||
      !le_ui_event_state.is_hovered_exists) {
    return;
  }

  le_ui_element *element = le_ui_element_get(le_ui_event_state.hovered);
  if (!element) { // callback may delete element
    le_ui_event_state.is_hovered_exists = 0;
    return;
  }

  *is_pressed_exists = 1;
  *pressed = le_ui_event_state.hovered;
  le_ui_element_set_visual_state(element, LE_RENDERABLE_BUTTON_STATE_PRESSED);
}

void le_ui_mouse_press(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_mouse_press_common(*(le_ui_system_addr *)ui_system_addr_vptr,
                           event_data, &le_ui_event_state.is_pressed_exists,
                           &le_ui_event_state.pressed);
}

void le_ui_mouse_rpress(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_mouse_press_common(*(le_ui_system_addr *)ui_system_addr_vptr,
                           event_data, &le_ui_event_state.is_rpressed_exists,
                           &le_ui_event_state.rpressed);
}

static void le_ui_mouse_release_common(le_ui_system_addr ui_system_addr,
                                       le_data *event_data,
                                       int *is_pressed_exists,
                                       le_ui_element_addr *pressed,
                                       int flag_right) {
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);

  if (*is_pressed_exists) {
    le_ui_element_addr pressed_addr = *pressed;
    le_ui_element *element = le_ui_element_get(pressed_addr);
    if (element && element->type == LE_UI_BUTTON &&
        le_ui_mouse_is_hovering(mouse_position, pressed_addr)) {
      // we are copying because callback may change addresses of elements
      le_ui_button button = element->button;
      void (*callback)(le_data *) =
          flag_right ? button.callback_rpress : button.callback_press;
      le_data *data = flag_right ? &button.rpress_data : &button.press_data;
      le_event_channel_addr channel =
          flag_right ? button.event_rpress : button.event_press;

      if (callback) {
        callback(data);
      }

      // callbacks change their data through the pointer they are given
      element = le_ui_element_get(pressed_addr);
      if (element) {
        if (flag_right) {
          element->button.rpress_data = *data;
        } else {
          element->button.press_data = *data;
        }
      }

      if (!le_ui_system_still_active(ui_system_addr)) {
        // callback removed this system
        // hence we do not need to do anything for the element (pressed_addr)
        return;
        /*
        if (element) {
          le_ui_element_set_visual_state(element,
            LE_RENDERABLE_BUTTON_STATE_DEFAULT);
        }
        return;
        */
      }

      if (element && channel.channel_index != LE_EVENT_UNDEFINED) {
        le_event_dispatch(channel, data);
      }
    }
  }

  if (*is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(*pressed);
    if (element) {
      le_ui_element_set_visual_state(element,
                                     LE_RENDERABLE_BUTTON_STATE_DEFAULT);
    }
    *is_pressed_exists = 0;
  }

  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
}

void le_ui_mouse_release(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_mouse_release_common(*(le_ui_system_addr *)ui_system_addr_vptr,
                             event_data, &le_ui_event_state.is_pressed_exists,
                             &le_ui_event_state.pressed, 0);
}

void le_ui_mouse_rrelease(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_mouse_release_common(*(le_ui_system_addr *)ui_system_addr_vptr,
                             event_data, &le_ui_event_state.is_rpressed_exists,
                             &le_ui_event_state.rpressed, 1);
}

void le_ui_mouse_drag(void *ui_system_addr_vptr, le_data *event_data_screen) {
  if (!le_ui_event_state.is_pressed_exists)
    return;
  le_ui_system_addr ui_system_addr = *(le_ui_system_addr *)ui_system_addr_vptr;
  le_ui_element_addr pressed_addr = le_ui_event_state.pressed;

  le_ui_context *context = le_ui_context_get(pressed_addr.context_addr);
  if (!context) {
    LE_ERROR_CRITICAL(
        "le_ui_mouse_drag: pressed element's ui_context does not exist");
    return;
  }

  le_ui_element *ui_element = le_ui_element_get(pressed_addr);
  if (!ui_element) {
    LE_ERROR_CRITICAL("le_ui_mouse_drag: ui_element le_ui_event_state.pressed "
                      "does not exist");
    return;
  }
  if (ui_element->type != LE_UI_BUTTON) {
    return;
  }

  Vector2 previous_mouse_position = le_ui_context_mouse_to_local(
      context,
      GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x -
                                       event_data_screen->mouse_move.delta_x,
                                   event_data_screen->mouse_move.y -
                                       event_data_screen->mouse_move.delta_y},
                         le_render_manager.window_camera));
  Vector2 mouse_position = le_ui_context_mouse_to_local(
      context, GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x,
                                            event_data_screen->mouse_move.y},
                                  le_render_manager.window_camera));
  Vector2 relative_delta =
      Vector2Subtract(mouse_position, previous_mouse_position);

  le_data event_data = *event_data_screen;
  Camera2D camera;
  if (le_ui_context_get_camera(context, &camera)) {
    event_data.mouse_move_world = (le_data_mouse_move_world){
        .position = mouse_position, .delta = relative_delta};
  }

  if (ui_element->flag_is_draggable) {
    le_ui_element_move(pressed_addr, relative_delta);
  }

  le_ui_button button = ui_element->button;
  if (button.callback_drag) {
    button.callback_drag(&button.drag_data, &event_data);

    // callbacks can change their data through the pointer they are given

    ui_element = le_ui_element_get(pressed_addr);
    if (ui_element) {
      ui_element->button.drag_data = button.drag_data;
    }
    if (!ui_element || !le_ui_system_still_active(ui_system_addr)) {
      return;
    }
  }
  if (button.event_drag.channel_index != LE_EVENT_UNDEFINED) {
    le_event_dispatch(button.event_drag, &button.drag_data);
  }
}

void le_ui_mouse_handle_hover(le_ui_system_addr ui_system_addr,
                              Vector2 mouse_position) {
  int is_hover_exists_before = le_ui_event_state.is_hovered_exists;
  le_ui_element_addr hovered_before = le_ui_event_state.hovered;

  // there are two user defined callbacks inside, so hovered_before
  // may not be a valid ui_element after this
  le_ui_mouse_hover_element_get(ui_system_addr, mouse_position);

  if (is_hover_exists_before && le_ui_event_state.is_hovered_exists &&
      !le_ui_is_equal_element_addr(&hovered_before,
                                   &le_ui_event_state.hovered) &&
      (!le_ui_event_state.is_pressed_exists ||
       (le_ui_event_state.is_pressed_exists &&
        !le_ui_is_equal_element_addr(&hovered_before,
                                     &le_ui_event_state.pressed)))) {
    le_ui_element *element = le_ui_element_get(hovered_before);
    if (element) {
      le_ui_element_set_visual_state(element,
                                     LE_RENDERABLE_BUTTON_STATE_DEFAULT);
    }
  }

  if (is_hover_exists_before && !le_ui_event_state.is_hovered_exists &&
      !le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(hovered_before);
    if (element) {
      le_ui_element_set_visual_state(element,
                                     LE_RENDERABLE_BUTTON_STATE_DEFAULT);
    }
  }

  if (le_ui_event_state.is_hovered_exists &&
      !le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(le_ui_event_state.hovered);
    if (!element) {
      LE_ERROR_CRITICAL("le_ui_mouse_handle_hover: le_ui_event_state.hovered "
                        "is not a valid ui_element");
      return;
    }
    le_ui_element_set_visual_state(element, LE_RENDERABLE_BUTTON_STATE_HOVERED);
  }
}

int le_ui_mouse_is_hovering(Vector2 mouse_position,
                            le_ui_element_addr ui_element_addr) {
  le_ui_element *element = le_ui_element_get(ui_element_addr);
  if (!element || !element->flag_handle_events ||
      element->flag_queued_for_delete) {
    return 0;
  }

  le_ui_context *context = le_ui_context_get(ui_element_addr.context_addr);
  if (!context) {
    LE_ERROR_CRITICAL(
        "le_ui_mouse_is_hovering: element exists but its context not");
    return 0;
  }
  if (!context->flag_handle_events) {
    return 0;
  }

  mouse_position = le_ui_context_mouse_to_local(context, mouse_position);
  return CheckCollisionPointRec(
      mouse_position, (Rectangle){element->position.x, element->position.y,
                                  element->size.x, element->size.y});
}

void le_ui_mouse_hover_element_get(le_ui_system_addr ui_system_addr,
                                   Vector2 mouse_position) {
  le_ui_system *ui_system = le_ui_system_get(ui_system_addr);
  if (!ui_system) {
    LE_ERROR_CRITICAL(
        "le_ui_mouse_hover_element_get: ui_system does not exist");
    return;
  }

  size_t ui_context_count = ui_system->pool_ui_context.count;
  for (size_t icontext = ui_context_count; icontext-- > 0;) {
    le_ui_context *ui_context = le_ui_context_get_at(ui_system, icontext);
    if (!ui_context || !ui_context->flag_handle_events ||
        ui_context->pool_ui_element.count == 0) {
      continue;
    }

    Vector2 mouse_position_final =
        le_ui_context_mouse_to_local(ui_context, mouse_position);

    size_t ui_element_count = ui_context->pool_ui_element.count;
    for (size_t ielement = ui_element_count; ielement-- > 0;) {
      le_ui_element *element = le_ui_element_get_at(ui_context, ielement);
      if (!element || !element->flag_handle_events ||
          element->flag_queued_for_delete) {
        continue;
      }

      if (CheckCollisionPointRec(
              mouse_position_final,
              (Rectangle){element->position.x, element->position.y,
                          element->size.x, element->size.y})) {
        le_ui_element_addr current_hovered = (le_ui_element_addr){
            .context_addr =
                (le_ui_context_addr){
                    .system_addr = ui_system_addr,
                    .context =
                        lpool_handle_at(&ui_system->pool_ui_context, icontext),
                },
            .element = lpool_handle_at(&ui_context->pool_ui_element, ielement),
        };

        // callbacks only at enter.
        if (le_ui_event_state.is_hovered_exists) {
          if (le_ui_is_equal_element_addr(&le_ui_event_state.hovered,
                                          &current_hovered)) {
            return;
          }
        }
        le_ui_event_state.is_hovered_exists = 1;
        le_ui_event_state.hovered = current_hovered;
        switch (element->type) {
        case LE_UI_BUTTON: {
          le_ui_button button = element->button;
          if (button.callback_hover) {
            button.callback_hover(&button.hover_data);

            // callbacks can change their data through the pointer they are
            // given
            element = le_ui_element_get(current_hovered);
            if (element) {
              element->button.hover_data = button.hover_data;
            }
            if (!element || !le_ui_system_still_active(ui_system_addr)) {
              return;
            }
          }
          if (button.event_hover.channel_index != LE_EVENT_UNDEFINED) {
            le_event_dispatch(button.event_hover, &(button.hover_data));
          }
        } break;
        default:
          break;
        }
        // ONLY GET ONE HOVERED
        return;
      }
    }
  }

  le_ui_event_state.is_hovered_exists = 0;
}

// } // EVENT LISTENERS
