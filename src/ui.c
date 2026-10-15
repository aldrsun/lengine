#include "ui.h"

#include <stdio.h>
#include <string.h>

#include <raylib.h>
#include <raymath.h>

#include "lmemory.h"
#include "entity.h"
#include "container.h"
#include "event.h"

// CONTAINER FUNCTIONS
// {
le_ui_system_list le_ui_manager;

void le_ui_manager_reset(void) {
  if (le_ui_manager.systems) {
    for (size_t sindex = 0; sindex < le_ui_manager.count; sindex++) {
      le_ui_system_reset(&le_ui_manager.systems[sindex]);
    }
    free(le_ui_manager.systems);
    le_ui_manager.systems = NULL;
  }
}

void le_ui_manager_zero_init(void) {
  le_ui_manager = (le_ui_system_list){
      .capacity = 0,
      .count = 0,
      .systems = 0,
  };
}
le_ui_system_addr
le_ui_system_create(le_entity_system_addr entity_system_addr,
                    le_animation_system_addr animation_system_addr) {
  if (!le_ui_manager.systems) {
    le_ui_manager.systems = (le_ui_system *)le_malloc(sizeof(le_ui_system) * 1);
    le_ui_system_zero_init(&le_ui_manager.systems[0]);
    le_ui_manager.capacity = 1;
    le_ui_manager.count = 1;
    return 0;
  }

  for (size_t i = 0; i < le_ui_manager.count; i++) {
    if (le_ui_manager.systems[i].flag_deleted) {
      le_ui_system_zero_init(&le_ui_manager.systems[i]);
      return i;
    }
  }

  if (le_ui_manager.capacity <= le_ui_manager.count) {
    size_t new_capacity = le_ui_manager.capacity * 2;
    le_ui_manager.systems = (le_ui_system *)le_realloc(
        le_ui_manager.systems, sizeof(le_ui_system) * new_capacity);
    le_ui_manager.capacity = new_capacity;
  }

  size_t new_system_index = le_ui_manager.count;
  le_ui_manager.count++;
  le_ui_system *ui_system = &le_ui_manager.systems[new_system_index];
  le_ui_system_zero_init(ui_system);
  ui_system->entity_system_addr = entity_system_addr;
  ui_system->animation_system_addr = animation_system_addr;
  return new_system_index;
}

void le_ui_system_remove(le_ui_system_addr system_index) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= system_index, "ui_system",
                  "ui_system_remove");
#endif
  le_ui_system *ui_system = &le_ui_manager.systems[system_index];
  le_ui_system_reset(ui_system);
  ui_system->flag_deleted = 1;
}

void le_ui_system_reset(le_ui_system *ui_system) {
  if (!ui_system) {
    le_error_not_found("ui system");
    return;
  }

  if (!ui_system->contexts) {
    return;
  }

  for (size_t i = 0; i < ui_system->count; i++) {
    le_ui_context_reset(&ui_system->contexts[i]);
  }

  free(ui_system->contexts);
  ui_system->contexts = NULL;
}

void le_ui_system_apply_element_remove(le_ui_system_addr system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= system_addr, "ui_system",
                  "ui_system_appy_element_remove");
#endif

  le_ui_system *system = &le_ui_manager.systems[system_addr];

  for (size_t i = 0; i < system->element_remove_queue_count; i++) {
    le_ui_element *element = le_ui_element_get(system->element_remove_queue[i]);
    size_t fixed_animation_count = element->animation_count;
    for (size_t i = 0; i < fixed_animation_count; i++) {
      le_animation_remove(element->animations[i]);
    }

    le_entity_remove(element->entity_addr);
    le_ui_element_reset(element);
    element->flag_deleted = 1;
  }

  system->element_remove_queue_count = 0;
}

void le_ui_system_zero_init(le_ui_system *ui_system) {
  *ui_system = (le_ui_system){
      .count = 0,
      .capacity = 0,
      .flag_deleted = 0,
      .contexts = NULL,
      .element_remove_queue_count = 0,
  };
}

le_ui_context_addr le_ui_context_create(le_ui_system_addr system_addr) {
  le_ui_context_addr addr = {.system_index = system_addr};

#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= system_addr, "ui_system",
                  "ui_context_create");
#endif

  le_ui_system *ui_system = &le_ui_manager.systems[system_addr];

  if (!ui_system->contexts) {
    ui_system->contexts = (le_ui_context *)le_malloc(sizeof(le_ui_context) * 1);
    ui_system->capacity = 1;
    ui_system->count = 0;
  }

  le_entity_context_addr entity_context_addr = le_entity_context_create(
      ui_system->entity_system_addr, LE_RENDER_CONTEXT_2D);

  for (size_t i = 0; i < ui_system->count; i++) {
    if (ui_system->contexts[i].flag_deleted) {
      le_ui_context *context = &ui_system->contexts[i];
      le_ui_context_zero_init(context);
      context->entity_context_addr = entity_context_addr;
      addr.context_index = i;
      return addr;
    }
  }

  if (ui_system->capacity <= ui_system->count) {
    size_t new_capacity = ui_system->capacity * 2;
    ui_system->contexts = (le_ui_context *)le_realloc(
        ui_system->contexts, sizeof(le_ui_context) * new_capacity);
    ui_system->capacity = new_capacity;
  }

  size_t new_context_index = ui_system->count;
  ui_system->count++;

  le_ui_context *context = &ui_system->contexts[new_context_index];
  le_ui_context_zero_init(context);
  context->entity_context_addr = entity_context_addr;
  context->camera_2d = NULL;
  context->render_to_physics_transformation = NULL;
  context->physics_to_render_transformation = NULL;
  addr.context_index = new_context_index;
  return addr;
}

le_ui_context *le_ui_context_get(le_ui_context_addr context_addr) {
  return &le_ui_manager.systems[context_addr.system_index]
              .contexts[context_addr.context_index];
}

void le_ui_context_make_active(le_ui_context_addr context_addr) {
  le_ui_context *context = le_ui_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted ui context active");
  }
  context->flag_handle_events = 1;

  for (size_t ielement = 0; ielement < context->count; ielement++) {
    for (size_t ianim = 0; ianim < context->elements[ielement].animation_count;
         ianim++) {
      le_animation_continue(context->elements[ielement].animations[ianim]);
    }
  }

  le_entity_context_make_active(context->entity_context_addr);
}

void le_ui_context_make_deactive(le_ui_context_addr context_addr) {
  le_ui_context *context = le_ui_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted ui context deactive");
  }
  context->flag_handle_events = 0;

  for (size_t ielement = 0; ielement < context->count; ielement++) {
    for (size_t ianim = 0; ianim < context->elements[ielement].animation_count;
         ianim++) {
      le_animation_pause(context->elements[ielement].animations[ianim]);
    }
  }

  le_entity_context_make_deactive(context->entity_context_addr);
}

void le_ui_context_remove(le_ui_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= context_addr.system_index, "ui_system",
                  "ui_context_remove");
  LE_BOUNDS_CHECK(le_ui_manager.systems[context_addr.system_index].count <=
                      context_addr.context_index,
                  "ui_context", "ui_context_remove");
#endif
  le_ui_context *ui_context = &le_ui_manager.systems[context_addr.system_index]
                                   .contexts[context_addr.context_index];

  le_entity_context_remove(ui_context->entity_context_addr);

  le_ui_context_reset(ui_context);
  ui_context->flag_deleted = 1;
}

void le_ui_context_reset(le_ui_context *ui_context) {
  if (!ui_context) {
    le_error_not_found("ui context");
    return;
  }

  if (!ui_context->elements) {
    return;
  }

  for (size_t i = 0; i < ui_context->count; i++) {
    le_ui_element_reset(&ui_context->elements[i]);
  }

  free(ui_context->elements);
  ui_context->elements = NULL;
}

void le_ui_context_zero_init(le_ui_context *context) {
  *context = (le_ui_context){
      .count = 0,
      .capacity = 0,
      .elements = NULL,
  };
}

le_ui_element_addr le_ui_element_create(le_ui_context_addr context_addr) {
  le_ui_element_addr ui_element_addr = {
      .system_index = context_addr.system_index,
      .context_index = context_addr.context_index,
  };

#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= context_addr.system_index, "ui_system",
                  "ui_element_create");
  LE_BOUNDS_CHECK(le_ui_manager.systems[context_addr.system_index].count <=
                      context_addr.context_index,
                  "ui_context", "ui_element_create");
#endif

  le_ui_context *ui_context = le_ui_context_get(context_addr);
  le_entity_addr entity_addr =
      le_entity_create_ui_element(ui_context->entity_context_addr);

  int created = 0;

  if (!ui_context->elements) {
    ui_context->elements =
        (le_ui_element *)le_malloc(sizeof(le_ui_element) * 1);
    ui_context->capacity = 1;
    ui_context->count = 1;
    ui_element_addr.element_index = 0;
    created = 1;
  }

  if (!created) {
    for (size_t i = 0; i < ui_context->count; i++) {
      if (ui_context->elements[i].flag_deleted) {
        le_ui_element *element = &ui_context->elements[i];
        le_ui_element_zero_init(element);
        ui_element_addr.element_index = i;
        created = 1;
        break;
      }
    }
  }

  if (!created) {
    if (ui_context->capacity <= ui_context->count) {
      size_t new_capacity = ui_context->capacity * 2;
      ui_context->elements = (le_ui_element *)le_realloc(
          ui_context->elements, sizeof(le_ui_element) * new_capacity);
      ui_context->capacity = new_capacity;
    }

    ui_element_addr.element_index = ui_context->count;
    ui_context->count++;
  }

  le_ui_element *element = &ui_context->elements[ui_element_addr.element_index];
  le_ui_element_zero_init(element);
  element->entity_addr = entity_addr;
  return ui_element_addr;
}

void le_ui_element_disable(le_ui_element_addr element_addr) {
  le_ui_element_get_renderable_ptr(element_addr)->type =
      LE_RENDERABLE_UNDEFINED;
  le_ui_element_get(element_addr)->flag_handle_events = 0;
}

void le_ui_element_enable(le_ui_element_addr element_addr) {
  le_ui_element_get_renderable_ptr(element_addr)->type = LE_RENDERABLE_BUTTON;
  le_ui_element_get(element_addr)->flag_handle_events = 1;
}

le_ui_element *le_ui_element_get(le_ui_element_addr element_addr) {
  return &le_ui_manager.systems[element_addr.system_index]
              .contexts[element_addr.context_index]
              .elements[element_addr.element_index];
}

le_entity_addr le_ui_element_get_entity_addr(le_ui_element_addr element_addr) {
  le_ui_element *element = le_ui_element_get(element_addr);
  return element->entity_addr;
}

le_renderable *
le_ui_element_get_renderable_ptr(le_ui_element_addr element_addr) {
  return le_entity_get_renderable(le_ui_element_get_entity_addr(element_addr));
}

void le_ui_element_set_position(le_ui_element_addr element_addr,
                                Vector2 position) {
  le_entity *entity =
      le_entity_get(le_ui_element_get(element_addr)->entity_addr);
  le_renderable_ui_set_position(entity->renderable, position);
  le_physics_object_set_position(entity->physics_object,
                                 (Vector3){position.x, position.y, 0});
}

void le_ui_element_move(le_ui_element_addr element_addr, Vector2 displacement) {
  le_entity *entity =
      le_entity_get(le_ui_element_get(element_addr)->entity_addr);
  le_renderable_ui_move(entity->renderable, displacement);
  le_physics_object_move(entity->physics_object,
                         (Vector3){displacement.x, displacement.y, 0});
}

le_animation_addr
le_ui_element_animate(le_ui_element_addr element_addr,
                      le_animation_ui_move_create_data *animation_data) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_ui_manager.count <= element_addr.system_index, "ui_system",
                  "ui_element_animate");
  LE_BOUNDS_CHECK(le_ui_manager.systems[element_addr.system_index].count <=
                      element_addr.context_index,
                  "ui_context", "ui_element_animate");
  LE_BOUNDS_CHECK(le_ui_manager.systems[element_addr.system_index]
                          .contexts[element_addr.context_index]
                          .count <= element_addr.element_index,
                  "ui_element", "ui_element_animate");
#endif
  le_ui_system *ui_system = &le_ui_manager.systems[element_addr.system_index];
  le_ui_element *ui_element = &le_ui_manager.systems[element_addr.system_index]
                                   .contexts[element_addr.context_index]
                                   .elements[element_addr.element_index];
  if (LE_UI_ELEMENT_MAX_ANIMATION_COUNT <= ui_element->animation_count) {
    le_error_critical("max animation count exceeded");
  }
  le_animation_addr animation_addr = le_animation_create_ui_move(
      ui_system->animation_system_addr, animation_data, element_addr);
  for (size_t i = 0; i < ui_element->animation_count; i++) {
    if (le_animation_get(ui_element->animations[i])->flag_deleted) {
      ui_element->animations[i] = animation_addr;
      return animation_addr;
    }
  }

  animation_data->element_addr = element_addr;
  ui_element->animations[ui_element->animation_count] = animation_addr;
  ui_element->animation_count++;

  return animation_addr;
}

void le_ui_element_remove(le_ui_element_addr ui_element_addr) {
  le_ui_system *system = &le_ui_manager.systems[ui_element_addr.system_index];
  if (system->element_remove_queue_count ==
      LE_UI_ELEMENT_REMOVE_QUEUE_CAPACITY - 1) {
    le_error_critical("element_remove_queue filled.");
  }
  system->element_remove_queue[system->element_remove_queue_count] =
      ui_element_addr;
  system->element_remove_queue_count++;

  le_ui_element *element = le_ui_element_get(ui_element_addr);
  if (element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    le_ui_element_remove(element->button_double_state.buttons[0]);
    le_ui_element_remove(element->button_double_state.buttons[1]);
  }
}

void le_ui_element_reset(le_ui_element *element) {
  if (!element) {
    le_error_not_found("ui");
    return;
  }

  if (element->type == LE_UI_BUTTON) {
    le_renderable_remove(le_entity_get_renderable_addr(element->entity_addr));
  }
  if (element->type == LE_UI_BUTTON_DOUBLE_STATE) {
    // TODO :
    // These must be activated because checking if some rendereable will render
    // uses renderable type. And deactivation makes type
    // LE_RENDERABLE_UNDEFINED. So render system do not know its type when it is
    // not active. This is bad design, will be fixed.
    le_ui_element_enable(element->button_double_state.buttons[0]);
    le_ui_element_enable(element->button_double_state.buttons[1]);
  }
}

void le_ui_element_zero_init(le_ui_element *ui_element) {
  *ui_element = (le_ui_element){
      .type = LE_UI_UNDEFINED,
      .flag_deleted = 0,
      .entity_addr = {0, 0, 0},
  };
}

int le_ui_is_equal_element_addr(le_ui_element_addr *addr1,
                                le_ui_element_addr *addr2) {
  return addr1->system_index == addr2->system_index &&
         addr1->context_index == addr2->context_index &&
         addr1->element_index == addr2->element_index;
}

// } // CONTAINER FUNCTIONS

le_ui_element_addr
le_ui_button_create(le_ui_context_addr context_addr,
                    le_ui_button_create_data *button_create_data) {
  le_ui_element_addr ui_element_addr = le_ui_element_create(context_addr);

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  ui_element->is_draggable = button_create_data->is_draggable;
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

  Vector2 render_position = button_create_data->position;
  Vector2 render_size = button_create_data->size;
  le_ui_context *context = le_ui_context_get(context_addr);
  if (context->physics_to_render_transformation) {
    render_position =
        context->physics_to_render_transformation(button_create_data->position);
    render_size =
        context->physics_to_render_transformation(button_create_data->size);
    render_size.y = -render_size.y;
    render_position.y -= render_size.y;
  }

  le_entity *entity =
      le_entity_get(le_ui_element_get_entity_addr(ui_element_addr));
  le_renderable *renderable = le_renderable_get(entity->renderable);
  renderable->type = LE_RENDERABLE_BUTTON;
  le_physics_object *physics_object =
      le_physics_object_get(entity->physics_object);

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
    color_data->text =
        le_malloc(strlen(button_create_data->color_data.text) + 1);
    memcpy(color_data->text, button_create_data->color_data.text,
           strlen(button_create_data->color_data.text) + 1);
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
  *physics_object = (le_physics_object){
      .bounding_box.position = (Vector3){button_create_data->position.x,
                                         button_create_data->position.y, 0},
      .bounding_box.size =
          (Vector3){button_create_data->size.x, button_create_data->size.y, 0},
      .flag_deleted = 0,
  };

  le_renderable_button_initialize(&renderable->button);
  return ui_element_addr;
}

void le_ui_button_set_position(le_ui_element_addr button_addr,
                               Vector2 position) {
  le_ui_element *button = le_ui_element_get(button_addr);
  le_entity *entity = le_entity_get(button->entity_addr);

  le_ui_context *context = le_ui_context_get((le_ui_context_addr){
      button_addr.system_index, button_addr.context_index});
  Vector2 position_render = position;
  if (context->physics_to_render_transformation) {
    position_render = context->physics_to_render_transformation(position);
  }

  le_renderable_ui_set_position(entity->renderable, position_render);

  le_physics_object_set_position(entity->physics_object,
                                 (Vector3){position.x, position.y, 0});
}

void le_ui_button_move(le_ui_element_addr button_addr, Vector2 displacement) {
  le_ui_element *button = le_ui_element_get(button_addr);
  le_ui_context *ui_context = le_ui_context_get((le_ui_context_addr){
      button_addr.system_index, button_addr.context_index});
  Vector2 displacement_render = displacement;
  if (ui_context->camera_2d && ui_context->physics_to_render_transformation) {
    displacement_render =
        ui_context->physics_to_render_transformation(displacement);
  }
  le_entity *entity = le_entity_get(button->entity_addr);

  le_renderable_addr renderable_addr = entity->renderable;
  le_renderable_ui_move(renderable_addr, displacement_render);

  le_physics_object_addr physics_object_addr = entity->physics_object;
  le_physics_object_move(physics_object_addr,
                         (Vector3){displacement.x, displacement.y, 0});
}

void le_ui_button_set_size(le_ui_element_addr button_addr, Vector2 size) {
  le_ui_element *button = le_ui_element_get(button_addr);
  le_entity *entity = le_entity_get(button->entity_addr);

  le_ui_context *context = le_ui_context_get((le_ui_context_addr){
      button_addr.system_index, button_addr.context_index});
  Vector2 size_render = size;
  if (context->physics_to_render_transformation) {
    size_render = context->physics_to_render_transformation(size);
    size_render.y = -size_render.y;
    le_renderable *renderable = le_renderable_get(entity->renderable);
    renderable->button.position.y -= size_render.y;
  }

  le_renderable_addr renderable_addr = entity->renderable;
  le_renderable_ui_set_size(renderable_addr, size_render);

  le_physics_object_addr physics_object_addr = entity->physics_object;
  le_physics_object_set_size(physics_object_addr, (Vector3){size.x, size.y, 0});
}

le_ui_element_addr le_ui_button_double_state_create(
    le_ui_context_addr context_addr,
    le_ui_button_create_data *button1_create_data,
    le_ui_button_create_data *button2_create_data) {
  le_ui_element_addr ui_element_addr = le_ui_element_create(context_addr);
  le_ui_element_addr button1_addr =
      le_ui_button_create(context_addr, button1_create_data);
  le_ui_element_addr button2_addr =
      le_ui_button_create(context_addr, button2_create_data);

  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  ui_element->is_draggable = 0;
  ui_element->flag_handle_events = 0;
  ui_element->type = LE_UI_BUTTON_DOUBLE_STATE;

  ui_element->button_double_state.buttons[0] = button1_addr;
  ui_element->button_double_state.buttons[1] = button2_addr;

  le_ui_element_disable(ui_element->button_double_state.buttons[1]);
  ui_element->button_double_state.active_button = 0;
  return ui_element_addr;
}

void le_ui_button_double_state_change_state(le_ui_element_addr ui_element_addr,
                                            int state) {
  le_ui_element *ui_element = le_ui_element_get(ui_element_addr);
  le_ui_button_double_state *double_state = &ui_element->button_double_state;
  le_ui_element_disable(double_state->buttons[double_state->active_button]);
  le_ui_element_enable(double_state->buttons[state]);
  double_state->active_button = state;
}

// EVENT LISTENERS
// {
le_ui_event_data le_ui_event_state;
le_ui_listeners_data le_ui_listeners;

void le_ui_listeners_register(le_ui_system_addr ui_system_addr,
                              le_event_system_addr event_system) {
  void *ui_system_addr_data = (void *)ui_system_addr;
  le_ui_listeners = (le_ui_listeners_data){
      .flag_listeners_registered = 1,
      .le_ui_mouse_move_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_MOVE},
          le_ui_mouse_move, ui_system_addr_data),
      .le_ui_mouse_press_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_PRESS_L},
          le_ui_mouse_press, ui_system_addr_data),
      .le_ui_mouse_release_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_RELEASE_L},
          le_ui_mouse_release, ui_system_addr_data),
      .le_ui_mouse_rpress_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_PRESS_R},
          le_ui_mouse_rpress, ui_system_addr_data),
      .le_ui_mouse_rrelease_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_RELEASE_R},
          le_ui_mouse_rrelease, ui_system_addr_data),
      .le_ui_mouse_drag_listener = le_event_listener_create(
          (le_event_channel_addr){event_system, LE_EVENT_MOUSE_DRAG_L},
          le_ui_mouse_drag, ui_system_addr_data),
  };
}

void le_ui_listeners_remove(void) {
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_move_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_press_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_rpress_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_release_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_rrelease_listener);
  le_event_listener_remove(le_ui_listeners.le_ui_mouse_drag_listener);
}

void le_ui_mouse_move(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = (le_ui_system_addr)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_move.x, event_data->mouse_move.y},
      le_render_manager.window_camera);
  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
}

void le_ui_mouse_press(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = (le_ui_system_addr)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);
  le_ui_mouse_hover_element_get(ui_system_addr, mouse_position);
  if (le_ui_event_state.is_hovered_exists) {
    le_ui_event_state.is_pressed_exists = 1;
    le_ui_event_state.pressed = le_ui_event_state.hovered;

    le_ui_element *element = le_ui_element_get(le_ui_event_state.pressed);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_PRESSED);
  }
}

void le_ui_mouse_rpress(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = (le_ui_system_addr)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);
  le_ui_mouse_hover_element_get(ui_system_addr, mouse_position);
  if (le_ui_event_state.is_hovered_exists) {
    le_ui_event_state.is_rpressed_exists = 1;
    le_ui_event_state.rpressed = le_ui_event_state.hovered;
    le_ui_element *element = le_ui_element_get(le_ui_event_state.rpressed);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_PRESSED);
  }
}

void le_ui_mouse_release(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = (le_ui_system_addr)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);
  if (le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(le_ui_event_state.pressed);
    if (le_ui_mouse_is_hovering(mouse_position, le_ui_event_state.pressed)) {
      if (element->type == LE_UI_BUTTON) {
        le_ui_button *button_data = (le_ui_button *)&element->button;
        if (button_data->callback_press) {
          button_data->callback_press(&button_data->press_data);
        }
        if (button_data->event_press.channel_index != LE_EVENT_UNDEFINED) {
          le_event_dispatch(button_data->event_press, &button_data->press_data);
        }
      }
    }
  }

  // if callback creates an ui element, address might change
  // if callback changes scene, event state might change
  if (le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(le_ui_event_state.pressed);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_DEFAULT);
  }

  le_ui_event_state.is_pressed_exists = 0;

  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
}

void le_ui_mouse_rrelease(void *ui_system_addr_vptr, le_data *event_data) {
  le_ui_system_addr ui_system_addr = (le_ui_system_addr)ui_system_addr_vptr;
  Vector2 mouse_position = GetScreenToWorld2D(
      (Vector2){event_data->mouse_position.x, event_data->mouse_position.y},
      le_render_manager.window_camera);
  if (le_ui_event_state.is_rpressed_exists) {
    le_ui_element *element = le_ui_element_get(le_ui_event_state.rpressed);
    if (le_ui_mouse_is_hovering(mouse_position, le_ui_event_state.rpressed)) {
      if (element->type == LE_UI_BUTTON) {
        le_ui_button *button_data = (le_ui_button *)&element->button;
        if (button_data->callback_rpress) {
          button_data->callback_rpress(&button_data->rpress_data);
        }
        if (button_data->event_rpress.channel_index != LE_EVENT_UNDEFINED) {
          le_event_dispatch(button_data->event_rpress,
                            &button_data->rpress_data);
        }
      }
    }
  }

  le_ui_event_state.is_rpressed_exists = 0;

  le_ui_mouse_handle_hover(ui_system_addr, mouse_position);
}

void le_ui_mouse_drag(__attribute__((unused)) void *ptr,
                      le_data *event_data_screen) {
  if (!le_ui_event_state.is_pressed_exists)
    return;
  Vector2 previous_mouse_position;
  Vector2 mouse_position;
  Vector2 relative_delta;
  le_ui_context *context = le_ui_context_get(
      (le_ui_context_addr){le_ui_event_state.pressed.system_index,
                           le_ui_event_state.pressed.context_index});
  le_data event_data;
  if (context->camera_2d && context->render_to_physics_transformation) {
    previous_mouse_position = context->render_to_physics_transformation(
        GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x -
                                         event_data_screen->mouse_move.delta_x,
                                     event_data_screen->mouse_move.y -
                                         event_data_screen->mouse_move.delta_y},
                           *context->camera_2d));
    mouse_position = context->render_to_physics_transformation(
        GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x,
                                     event_data_screen->mouse_move.y},
                           *context->camera_2d));
    relative_delta = Vector2Subtract(mouse_position, previous_mouse_position);
    event_data.mouse_move_world = (le_data_mouse_move_world){
        .position = mouse_position, .delta = relative_delta};
  } else {
    event_data = *event_data_screen;
    previous_mouse_position =
        GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x -
                                         event_data_screen->mouse_move.delta_x,
                                     event_data_screen->mouse_move.y -
                                         event_data_screen->mouse_move.delta_y},
                           le_render_manager.window_camera);
    mouse_position =
        GetScreenToWorld2D((Vector2){event_data_screen->mouse_move.x,
                                     event_data_screen->mouse_move.y},
                           le_render_manager.window_camera);
    relative_delta = Vector2Subtract(mouse_position, previous_mouse_position);
  }
  le_ui_button *button = &le_ui_element_get(le_ui_event_state.pressed)->button;
  switch (le_ui_element_get(le_ui_event_state.pressed)->type) {
  case LE_UI_BUTTON:
    if (le_ui_element_get(le_ui_event_state.pressed)->is_draggable) {
      le_ui_button_move(le_ui_event_state.pressed, relative_delta);
    }
    if (button->callback_drag) {
      button->callback_drag(&button->drag_data, &event_data);
    }
    if (button->event_drag.channel_index != LE_EVENT_UNDEFINED) {
      le_event_dispatch(button->event_drag, &button->drag_data);
    }
    break;
  default:
    break;
  }
}

void le_ui_mouse_handle_hover(le_ui_system_addr ui_system_addr,
                              Vector2 mouse_position) {
  int is_hover_exists_before = le_ui_event_state.is_hovered_exists;
  le_ui_element_addr hovered_before = le_ui_event_state.hovered;

  le_ui_mouse_hover_element_get(ui_system_addr, mouse_position);

  if (is_hover_exists_before && le_ui_event_state.is_hovered_exists &&
      !le_ui_is_equal_element_addr(&hovered_before,
                                   &le_ui_event_state.hovered) &&
      (!le_ui_event_state.is_pressed_exists ||
       (le_ui_event_state.is_pressed_exists &&
        !le_ui_is_equal_element_addr(&hovered_before,
                                     &le_ui_event_state.pressed)))) {
    le_ui_element *element = le_ui_element_get(hovered_before);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_DEFAULT);
  }

  if (is_hover_exists_before && !le_ui_event_state.is_hovered_exists &&
      !le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(hovered_before);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_DEFAULT);
  }

  if (le_ui_event_state.is_hovered_exists &&
      !le_ui_event_state.is_pressed_exists) {
    le_ui_element *element = le_ui_element_get(le_ui_event_state.hovered);
    le_entity *entity = le_entity_get(element->entity_addr);
    le_renderable_button_change_state(entity->renderable,
                                      LE_RENDERABLE_BUTTON_STATE_HOVERED);
  }
}

int le_ui_mouse_is_hovering(Vector2 mouse_position,
                            le_ui_element_addr element_addr) {
  le_ui_element *element = le_ui_element_get(element_addr);
  if (element->flag_deleted)
    return 0;
  le_physics_object *physics_object =
      le_entity_get_physics_object(element->entity_addr);
  le_ui_context *context = le_ui_context_get(
      (le_ui_context_addr){.system_index = element_addr.system_index,
                           .context_index = element_addr.context_index});

  if (context->camera_2d && context->render_to_physics_transformation) {
    mouse_position =
        context->render_to_physics_transformation(GetScreenToWorld2D(
            GetWorldToScreen2D(mouse_position, le_render_manager.window_camera),
            *context->camera_2d));
  }
  return CheckCollisionPointRec(
      mouse_position, (Rectangle){physics_object->bounding_box.position.x,
                                  physics_object->bounding_box.position.y,
                                  physics_object->bounding_box.size.x,
                                  physics_object->bounding_box.size.y});
}

void le_ui_mouse_hover_element_get(le_ui_system_addr ui_system_addr,
                                   Vector2 mouse_position) {
  le_ui_system *ui_system = &le_ui_manager.systems[ui_system_addr];
  if (!ui_system->count)
    return;

  for (size_t icontext = ui_system->count - 1;; icontext--) {
    le_ui_context *context = &ui_system->contexts[icontext];
    Vector2 mouse_position_final = mouse_position;
    if (context->flag_deleted || !context->flag_handle_events ||
        context->count == 0) {
      if (icontext != 0) {
        continue;
      } else {
        break;
      }
    }
    if (context->camera_2d && context->render_to_physics_transformation) {
      mouse_position_final =
          context->render_to_physics_transformation(GetScreenToWorld2D(
              GetWorldToScreen2D(mouse_position,
                                 le_render_manager.window_camera),
              *context->camera_2d));
    }

    for (size_t ielement = context->count - 1;; ielement--) {
      le_ui_element *element = &context->elements[ielement];
      if (!element->flag_deleted && element->flag_handle_events) {
        le_physics_object *physics_object =
            le_entity_get_physics_object(element->entity_addr);

        if (CheckCollisionPointRec(
                mouse_position_final,
                (Rectangle){physics_object->bounding_box.position.x,
                            physics_object->bounding_box.position.y,
                            physics_object->bounding_box.size.x,
                            physics_object->bounding_box.size.y})) {
          le_ui_element_addr current_hovered =
              (le_ui_element_addr){.system_index = ui_system_addr,
                                   .context_index = icontext,
                                   .element_index = ielement};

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
          case LE_UI_BUTTON:
            if (element->button.callback_hover) {
              element->button.callback_hover(&element->button.hover_data);
            }
            if (element->button.event_hover.channel_index !=
                LE_EVENT_UNDEFINED) {
              le_event_dispatch(element->button.event_hover,
                                &(element->button.hover_data));
            }
            break;
          default:
            break;
          }
          // ONLY GET ONE HOVERED
          return;
        }
      }
      if (ielement == 0)
        break;
    }
    if (icontext == 0)
      break;
  }

  le_ui_event_state.is_hovered_exists = 0;
}

// } // EVENT LISTENERS
