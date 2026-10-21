#include "renderer.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "lerror.h"
#include "lmemory.h"
#include "resource.h"

static void le_renderable_remove_ptr(le_renderable *renderable);

static const char *line2d_vs =
    "#version 330\n"
    "layout(location = 0) in vec2 vertexPosition;\n"
    "layout(location = 1) in vec4 vertexColor;\n"
    "out vec4 fragColor;\n"
    "uniform mat4 mvp;\n"
    "void main() {\n"
    "    fragColor = vertexColor;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 0.0, 1.0);\n"
    "}\n";

static const char *line2d_fs = "#version 330\n"
                               "in vec4 fragColor;\n"
                               "out vec4 finalColor;\n"
                               "void main() {\n"
                               "    finalColor = fragColor;\n"
                               "}\n";

static void le_line_renderer_ensure_capacity(le_line_renderer2d *r,
                                             size_t needed_lines) {
  if (needed_lines <= r->capacity)
    return;

  size_t new_capacity = (r->capacity == 0) ? 1024 : r->capacity * 2;
  while (new_capacity < needed_lines) {
    new_capacity *= 2;
  }

  r->vertices = (le_vertex2d *)le_realloc(r->vertices, new_capacity * 6 *
                                                           sizeof(le_vertex2d));

  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);

  r->vao_id = rlLoadVertexArray();
  rlEnableVertexArray(r->vao_id);

  r->vbo_id = rlLoadVertexBuffer(
      NULL, (int)(new_capacity * 6 * sizeof(le_vertex2d)), true);

  // attribute 0: vec2 vertexPosition (offset 0)
  rlSetVertexAttribute(0, 2, RL_FLOAT, false, sizeof(le_vertex2d), 0);
  rlEnableVertexAttribute(0);

  // attribute 1: vec4 vertexColor (offset 8)
  rlSetVertexAttribute(1, 4, RL_UNSIGNED_BYTE, true, sizeof(le_vertex2d),
                       offsetof(le_vertex2d, r));
  rlEnableVertexAttribute(1);

  rlDisableVertexArray();

  r->capacity = new_capacity;
}

le_line_renderer2d le_line_renderer_init(size_t initial_capacity) {
  le_line_renderer2d r = {0};
  r.capacity = 0;
  r.vertices = NULL;
  r.vao_id = 0;
  r.vbo_id = 0;

  r.shader = LoadShaderFromMemory(line2d_vs, line2d_fs);
  r.flag_shader_exist = 1;
  r.mvp_loc = GetShaderLocation(r.shader, "mvp");

  le_line_renderer_ensure_capacity(&r, initial_capacity > 0 ? initial_capacity
                                                            : 1024);

  return r;
}

static void le_line_renderer_draw(le_line_renderer2d *r,
                                  lpool *pool_renderable) {
  size_t count = pool_renderable->count;
  if (count == 0)
    return;

  le_line_renderer_ensure_capacity(r, pool_renderable->count);

  size_t active_lines = 0;
  le_vertex2d *v = r->vertices;

  for (size_t i = 0; i < count; i++) {
    le_renderable *renderable =
        (le_renderable *)((uint8_t *)pool_renderable->elements +
                          i * sizeof(le_renderable));
    if (!pool_renderable->occupied[i] || renderable->flag_hidden)
      continue;

    const le_renderable_line2d *l = &renderable->line2d;
    if (l->thickness <= 0.0f)
      continue;

    float dx = l->end.x - l->start.x;
    float dy = l->end.y - l->start.y;
    float len_sqr = dx * dx + dy * dy;
    if (len_sqr <= 0.00001f)
      continue;

    float inv_len = 1.0f / sqrtf(len_sqr);
    float half_th = l->thickness * 0.5f;
    float nx = -dy * inv_len * half_th;
    float ny = dx * inv_len * half_th;

    float x1 = l->start.x - nx, y1 = l->start.y - ny;
    float x2 = l->start.x + nx, y2 = l->start.y + ny;
    float x3 = l->end.x + nx, y3 = l->end.y + ny;
    float x4 = l->end.x - nx, y4 = l->end.y - ny;

    Color c = l->color;
    size_t vi = active_lines * 6;

    v[vi + 0] = (le_vertex2d){x1, y1, c.r, c.g, c.b, c.a};
    v[vi + 1] = (le_vertex2d){x2, y2, c.r, c.g, c.b, c.a};
    v[vi + 2] = (le_vertex2d){x3, y3, c.r, c.g, c.b, c.a};

    v[vi + 3] = (le_vertex2d){x1, y1, c.r, c.g, c.b, c.a};
    v[vi + 4] = (le_vertex2d){x3, y3, c.r, c.g, c.b, c.a};
    v[vi + 5] = (le_vertex2d){x4, y4, c.r, c.g, c.b, c.a};

    active_lines++;
  }

  if (active_lines == 0)
    return;

  int active_vertices = (int)(active_lines * 6);

  rlDrawRenderBatchActive();
  rlUpdateVertexBuffer(r->vbo_id, r->vertices,
                       active_vertices * sizeof(le_vertex2d), 0);

  Matrix matMVP =
      MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());

  rlEnableShader(r->shader.id);
  SetShaderValueMatrix(r->shader, r->mvp_loc, matMVP);

  rlEnableVertexArray(r->vao_id);
  rlDrawVertexArray(0, active_vertices);
  rlDisableVertexArray();

  rlDisableShader();
}

void le_line_renderer_free(le_line_renderer2d *r) {
  if (r->flag_shader_exist) {
    UnloadShader(r->shader);
    r->flag_shader_exist = 0;
  }
  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);
  if (r->vertices != NULL)
    le_free(r->vertices);
  *r = (le_line_renderer2d){0};
}

// 2D passthrough shader: bypasses 3D depth, normals, and textures completely
static const char *rect2d_vs =
    "#version 330\n"
    "layout(location = 0) in vec2 vertexPosition;\n"
    "layout(location = 1) in vec4 vertexColor;\n"
    "out vec4 fragColor;\n"
    "uniform mat4 mvp;\n"
    "void main() {\n"
    "    fragColor = vertexColor;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 0.0, 1.0);\n"
    "}\n";

static const char *rect2d_fs = "#version 330\n"
                               "in vec4 fragColor;\n"
                               "out vec4 finalColor;\n"
                               "void main() {\n"
                               "    finalColor = fragColor;\n"
                               "}\n";

static void le_rect_renderer_ensure_capacity(le_rect_renderer2d *r,
                                             size_t needed_rects) {
  if (needed_rects <= r->capacity)
    return;

  size_t new_capacity = (r->capacity == 0) ? 1024 : r->capacity * 2;
  while (new_capacity < needed_rects) {
    new_capacity *= 2;
  }

  r->vertices = (le_vertex2d *)le_realloc(r->vertices, new_capacity * 6 *
                                                           sizeof(le_vertex2d));

  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);

  r->vao_id = rlLoadVertexArray();
  rlEnableVertexArray(r->vao_id);

  r->vbo_id = rlLoadVertexBuffer(
      NULL, (int)(new_capacity * 6 * sizeof(le_vertex2d)), true);

  // attribute 0: vec2 vertexPosition (offset 0)
  rlSetVertexAttribute(0, 2, RL_FLOAT, false, sizeof(le_vertex2d), 0);
  rlEnableVertexAttribute(0);

  // attribute 1: vec4 vertexColor (offset 8)
  rlSetVertexAttribute(1, 4, RL_UNSIGNED_BYTE, true, sizeof(le_vertex2d),
                       (int)offsetof(le_vertex2d, r));
  rlEnableVertexAttribute(1);

  rlDisableVertexArray();

  r->capacity = new_capacity;
}

le_rect_renderer2d le_rect_renderer_init(size_t max_rects) {
  le_rect_renderer2d r = {0};
  r.capacity = 0;
  r.vertices = NULL;
  r.vao_id = 0;
  r.vbo_id = 0;

  r.shader = LoadShaderFromMemory(rect2d_vs, rect2d_fs);
  r.flag_shader_exist = 1;
  r.mvp_loc = GetShaderLocation(r.shader, "mvp");

  le_rect_renderer_ensure_capacity(&r, max_rects > 0 ? max_rects : 1024);

  return r;
}

static void le_rect_renderer_draw(le_rect_renderer2d *r,
                                  lpool *pool_renderable) {
  size_t count = pool_renderable->count;
  if (count == 0)
    return;

  le_rect_renderer_ensure_capacity(r, count);

  size_t active_rects = 0;
  le_vertex2d *v = r->vertices;

  for (size_t i = 0; i < count; i++) {
    le_renderable *renderable =
        (le_renderable *)((uint8_t *)pool_renderable->elements +
                          i * sizeof(le_renderable));
    if (!pool_renderable->occupied[i] || renderable->flag_hidden)
      continue;

    const le_renderable_rectangle_v *rect = &renderable->rectangle_v;
    if (rect->size.x <= 0.0f || rect->size.y <= 0.0f)
      continue;

    float x0 = rect->position.x;
    float y0 = rect->position.y;
    float x1 = x0 + rect->size.x;
    float y1 = y0 + rect->size.y;

    Color c = rect->color_bg;
    size_t vi = active_rects * 6;

    // Quad Triangle 1: Top-Left, Bottom-Left, Top-Right
    v[vi + 0] = (le_vertex2d){x0, y0, c.r, c.g, c.b, c.a};
    v[vi + 1] = (le_vertex2d){x0, y1, c.r, c.g, c.b, c.a};
    v[vi + 2] = (le_vertex2d){x1, y0, c.r, c.g, c.b, c.a};

    // Quad Triangle 2: Top-Right, Bottom-Left, Bottom-Right
    v[vi + 3] = (le_vertex2d){x1, y0, c.r, c.g, c.b, c.a};
    v[vi + 4] = (le_vertex2d){x0, y1, c.r, c.g, c.b, c.a};
    v[vi + 5] = (le_vertex2d){x1, y1, c.r, c.g, c.b, c.a};

    active_rects++;
  }

  if (active_rects == 0)
    return;

  int active_vertices = (int)(active_rects * 6);

  rlDrawRenderBatchActive();

  rlUpdateVertexBuffer(r->vbo_id, r->vertices,
                       active_vertices * sizeof(le_vertex2d), 0);

  Matrix matModelView = rlGetMatrixModelview();
  Matrix matProjection = rlGetMatrixProjection();
  Matrix matMVP = MatrixMultiply(matModelView, matProjection);

  rlEnableShader(r->shader.id);
  SetShaderValueMatrix(r->shader, r->mvp_loc, matMVP);

  rlEnableVertexArray(r->vao_id);
  rlDrawVertexArray(0, active_vertices);
  rlDisableVertexArray();

  rlDisableShader();
}

void le_rect_renderer_free(le_rect_renderer2d *r) {
  if (r->flag_shader_exist) {
    UnloadShader(r->shader);
    r->flag_shader_exist = 0;
  }
  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);
  if (r->vertices != NULL)
    le_free(r->vertices);
  *r = (le_rect_renderer2d){0};
}

static void
le_render_context_init_batches(le_render_context_addr render_context_addr) {
  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL(
        "le_render_context_init_batches: render_context does not exist");
    return;
  }
  switch (render_context->type) {
  case LE_RENDER_CONTEXT_ALL_LINE2D:
    render_context->line_renderer = le_line_renderer_init(0);
    break;
  case LE_RENDER_CONTEXT_ALL_RECTANGLE_V:
    render_context->rect_renderer = le_rect_renderer_init(0);
    break;
  default:
    break;
  }
}

// CONTAINER FUNCTIONS
// {
le_render_system_list le_render_manager = (le_render_system_list){
    .pool_render_system = (lpool){0},
    .window_camera =
        (Camera2D){
            .offset = (Vector2){0.0f, 0.0f},
            .target = (Vector2){0.0f, 0.0f},
            .rotation = 0.0f,
            .zoom = 1.0f,
        },
    .virtual_resolution_width = LE_VIRTUAL_RESOLUTION_WIDTH,
    .virtual_resolution_height = LE_VIRTUAL_RESOLUTION_HEIGHT,
};

void le_render_manager_reset(void) {
  if (!le_render_manager.pool_render_system.flag_initialized)
    return;

  size_t render_system_count = le_render_manager.pool_render_system.count;
  for (size_t sindex = 0; sindex < render_system_count; sindex++) {
    le_render_system *render_system = le_render_system_get_at(sindex);
    if (!render_system) {
      continue;
    }
    le_render_system_addr render_system_addr =
        lpool_handle_at(&le_render_manager.pool_render_system, sindex);
    le_render_system_remove(render_system_addr);
  }

  lpool_free(&le_render_manager.pool_render_system);

  le_render_manager.window_camera = (Camera2D){.offset = (Vector2){0, 0},
                                               .rotation = 0,
                                               .target = (Vector2){0, 0},
                                               .zoom = 1};
  le_render_manager.virtual_resolution_width = LE_VIRTUAL_RESOLUTION_WIDTH;
  le_render_manager.virtual_resolution_height = LE_VIRTUAL_RESOLUTION_HEIGHT;
}

void le_render_manager_set_resource_system(
    le_resource_system_addr resource_system_addr) {
  le_render_manager.resource_system_addr = resource_system_addr;
}

void le_render_manager_set_virtual_resolution(size_t width, size_t height) {
  le_render_manager.virtual_resolution_width = width;
  le_render_manager.virtual_resolution_height = height;
  if (le_render_manager.window_size.x > 0.0f &&
      le_render_manager.window_size.y > 0.0f) {
    le_render_manager_apply_window_size(le_render_manager.window_size);
  }
}

void le_render_manager_apply_window_size(Vector2 window_size) {
  TraceLog(LOG_DEBUG, "new_window_size = (%f, %f)", window_size.x,
           window_size.y);
  le_render_manager.window_size = window_size;
  float scale =
      fminf(window_size.x / le_render_manager.virtual_resolution_width,
            window_size.y / le_render_manager.virtual_resolution_height);
  float new_offset_x =
      (window_size.x - (le_render_manager.virtual_resolution_width * scale)) *
      0.5f;
  float new_offset_y =
      (window_size.y - (le_render_manager.virtual_resolution_height * scale)) *
      0.5f;

  size_t render_system_count = le_render_manager.pool_render_system.count;
  for (size_t sindex = 0; sindex < render_system_count; sindex++) {
    le_render_system *render_system = le_render_system_get_at(sindex);
    if (!render_system) {
      continue;
    }
    render_system->camera2d.offset.x = window_size.x / 2.0f;
    render_system->camera2d.offset.y = window_size.y / 2.0f;
  }

  le_render_manager.window_camera.zoom = scale;
  le_render_manager.window_camera.offset.x = new_offset_x;
  le_render_manager.window_camera.offset.y = new_offset_y;
}

void le_render_manager_set_window_size(Vector2 window_size) {
  SetWindowSize(window_size.x, window_size.y);
}

le_render_system_addr le_render_system_create(void) {
  if (!le_render_manager.pool_render_system.flag_initialized) {
    lpool_init(&le_render_manager.pool_render_system, sizeof(le_render_system));
  }
  le_render_system_addr new_render_system_addr =
      lpool_add(&le_render_manager.pool_render_system);
  le_render_system *render_system = (le_render_system *)lpool_get(
      &le_render_manager.pool_render_system, new_render_system_addr);
  le_render_system_zero_init(render_system);
  lpool_init(&render_system->pool_render_context, sizeof(le_render_context));
  lpool_init(&render_system->pool_render_context_order,
             sizeof(le_render_context_order_entry));
  return new_render_system_addr;
}

void le_render_system_remove(le_render_system_addr render_system_addr) {
  le_render_system *render_system = le_render_system_get(render_system_addr);
  if (!render_system) {
    LE_ERROR_CRITICAL("le_render_system_remove: render_system does not exist");
    return;
  }
  le_render_system_reset(render_system_addr);
  lpool_free(&render_system->pool_render_context);
  le_free(&render_system->pool_render_context_order);
  lpool_remove(&le_render_manager.pool_render_system, render_system_addr);
}

void le_render_system_reset(le_render_system_addr render_system_addr) {
  le_render_system *render_system = le_render_system_get(render_system_addr);
  if (!render_system) {
    LE_ERROR_CRITICAL("le_render_system_reset: render system does not exist");
    return;
  }

  if (!render_system->pool_render_context.flag_initialized) {
    LE_ERROR_CRITICAL("le_render_system_reset: render system exist but "
                      "pool_render_context uninitialized");
    return;
  }

  size_t render_context_count = render_system->pool_render_context.count;
  for (size_t i = 0; i < render_context_count; i++) {
    if (!le_render_context_get_at(render_system, i))
      continue;
    le_render_context_remove((le_render_context_addr){
        .system_addr = render_system_addr,
        .context = lpool_handle_at(&render_system->pool_render_context, i)});
  }

  lpool_clear(&render_system->pool_render_context_order);
}

void le_render_system_zero_init(le_render_system *render_system) {
  *render_system = (le_render_system){
      .camera2d =
          (Camera2D){
              .offset =
                  (Vector2){
                      le_render_manager.window_size.x / 2.0f,
                      le_render_manager.window_size.y / 2.0f,
                  },
              .zoom = 1.0f,
          },
  };
}

le_render_context_addr
le_render_context_create(le_render_system_addr render_system_addr,
                         le_render_context_type type) {
  le_render_system *render_system = le_render_system_get(render_system_addr);
  if (!render_system) {
    LE_ERROR_CRITICAL("le_render_context_create: render_system does not exist");
    return (le_render_context_addr){0};
  }
  le_render_context_addr new_context_addr = {.system_addr = render_system_addr};
  lpool_handle new_context_handle =
      lpool_add(&render_system->pool_render_context);
  new_context_addr.context = new_context_handle;

  render_system->flag_order_dirty = 1;

  lpool_handle new_context_order_handle =
      lpool_add(&render_system->pool_render_context_order);
  le_render_context_order_entry *new_context_order_entry = lpool_get(
      &render_system->pool_render_context_order, new_context_order_handle);
  new_context_order_entry->context = new_context_handle;
  new_context_order_entry->creation = render_system->context_creation_count;

  render_system->context_creation_count++;

  le_render_context *new_context = le_render_context_get(new_context_addr);
  lpool_init(&new_context->pool_renderable, sizeof(le_renderable));
  new_context->type = type;
  new_context->flag_hidden = 1;

  le_render_context_init_batches(new_context_addr);
  return new_context_addr;
}

void le_render_context_make_active(le_render_context_addr render_context_addr) {
  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL(
        "le_render_context_make_active: render_context does not exist");
    return;
  }
  render_context->flag_hidden = 0;
}

void le_render_context_make_deactive(
    le_render_context_addr render_context_addr) {
  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL(
        "le_render_context_make_deactive: render_context does not exist");
    return;
  }
  render_context->flag_hidden = 1;
}

void le_render_context_remove(le_render_context_addr render_context_addr) {
  le_render_context_reset(render_context_addr);

  le_render_system *render_system =
      le_render_system_get(render_context_addr.system_addr);
  if (!render_system) {
    LE_ERROR_CRITICAL("le_render_context_remove: render_system does not exist");
    return;
  }

  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL(
        "le_render_context_remove: render_context does not exist");
    return;
  }

  if (render_context->type == LE_RENDER_CONTEXT_ALL_LINE2D) {
    le_line_renderer_free(&render_context->line_renderer);
  }
  if (render_context->type == LE_RENDER_CONTEXT_ALL_RECTANGLE_V) {
    le_rect_renderer_free(&render_context->rect_renderer);
  }

  lpool_free(&render_context->pool_renderable);
  lpool_remove(&render_system->pool_render_context,
               render_context_addr.context);
}

void le_render_context_reset(le_render_context_addr render_context_addr) {
  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL("le_render_context_reset: render_context does not exist");
    return;
  }
  if (!render_context->pool_renderable.flag_initialized) {
    LE_ERROR_CRITICAL("le_render_context_reset: render_context exist but "
                      "pool_renderable uninitialized");
    return;
  }

  size_t renderable_count = render_context->pool_renderable.count;
  for (size_t i = 0; i < renderable_count; i++) {
    le_renderable *renderable = le_renderable_get_at(render_context, i);
    if (!renderable) {
      continue;
    }
    le_renderable_remove_ptr(renderable);
    lpool_remove(&render_context->pool_renderable,
                 lpool_handle_at(&render_context->pool_renderable, i));
  }
}

void le_renderable_reserve(le_render_context_addr context_addr, size_t size) {
  le_render_context *context = le_render_context_get(context_addr);
  if (!context) {
    LE_ERROR_CRITICAL("le_renderable_reserve: render_context does not exist");
    return;
  }

  lpool_reserve(&context->pool_renderable, size);
}

static int le_render_context_order_cmp(const void *a, const void *b) {
  const le_render_context_order_entry *x = a, *y = b;
  if (x->layer != y->layer)
    return x->layer < y->layer ? -1 : 1;
  return (x->creation > y->creation) - (x->creation < y->creation);
}

void le_render_system_sort_contexts(le_render_system_addr addr) {
  le_render_system *sys = le_render_system_get(addr);
  if (!sys) {
    LE_ERROR_CRITICAL(
        "le_render_system_sort_contexts: render_system does not exist");
    return;
  }

  lpool *order = &sys->pool_render_context_order;
  for (size_t i = 0; i < order->count; i++) {
    le_render_context_order_entry *entry = lpool_get_at(order, i);
    if (entry && !lpool_get(&sys->pool_render_context, entry->context))
      lpool_remove(order, lpool_handle_at(order, i));
  }

  lpool_sort(order, le_render_context_order_cmp);

  sys->flag_order_dirty = 0;
  sys->order_version++;
}

le_renderable_addr
le_renderable_create(le_render_context_addr render_context_addr) {
  le_render_context *render_context =
      le_render_context_get(render_context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL("le_renderable_create: render_context does not exist");
    return (le_renderable_addr){0};
  }
  le_renderable_addr new_renderable_addr = {
      .context_addr = render_context_addr,
  };

  lpool_handle new_renderable_handle =
      lpool_add(&render_context->pool_renderable);

  new_renderable_addr.renderable = new_renderable_handle;
  return new_renderable_addr;
}

le_renderable_addr *
le_renderable_create_bulk(le_render_context_addr context_addr, size_t count) {
  le_render_context *render_context = le_render_context_get(context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL(
        "le_renderable_create_bulk: render_context does not exist");
    return NULL;
  }

  le_renderable_reserve(context_addr, count);
  le_renderable_addr *renderable_addrs =
      (le_renderable_addr *)le_malloc(sizeof(le_renderable_addr) * count);

  for (size_t i = 0; i < count; i++) {
    renderable_addrs[i] = (le_renderable_addr){
        .context_addr = context_addr,
        .renderable = lpool_add(&render_context->pool_renderable),
    };
  }

  return renderable_addrs;
}

static void le_renderable_remove_ptr(le_renderable *renderable) {
  switch (renderable->type) {
  case LE_RENDERABLE_BUTTON:
    le_renderable_button_reset(&renderable->button);
    break;
  case LE_RENDERABLE_TEXT:
    le_renderable_text_reset(&renderable->text);
    break;
  case LE_RENDERABLE_TEXT_EX:
    le_renderable_text_ex_reset(&renderable->text_ex);
    break;
  case LE_RENDERABLE_UNDEFINED:
  case LE_RENDERABLE_RECTANGLE_V:
  case LE_RENDERABLE_LINE2D:
  default:
    break;
  }
}

void le_renderable_remove(le_renderable_addr renderable_addr) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable) {
    LE_ERROR_CRITICAL("le_renderable_remove: renderable does not exist");
    return;
  }
  le_renderable_remove_ptr(renderable);
  le_render_context *render_context =
      le_render_context_get(renderable_addr.context_addr);
  if (!render_context) {
    LE_ERROR_CRITICAL("le_renderable_remove: renderable exists but its "
                      "render_context does not");
    return;
  }
  lpool_remove(&render_context->pool_renderable, renderable_addr.renderable);
}
// }

void le_renderable_text_reset(le_renderable_text *text) {
  if (text->text) {
    le_free(text->text);
    text->text = NULL;
  }
}

void le_renderable_text_ex_reset(le_renderable_text_ex *text_ex) {
  if (text_ex->text) {
    le_free(text_ex->text);
    text_ex->text = NULL;
  }
}

Vector2 le_renderable_ui_get_position(le_renderable_addr renderable_addr) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable) {
    LE_ERROR_CRITICAL(
        "le_renderable_ui_get_position: renderable does not exist");
    return (Vector2){0};
  }
  switch (renderable->type) {
  case LE_RENDERABLE_UNDEFINED:
    break;
  case LE_RENDERABLE_RECTANGLE_V:
    return renderable->rectangle_v.position;
    break;
  case LE_RENDERABLE_TEXT:
    return renderable->text.position;
    break;
  case LE_RENDERABLE_BUTTON:
    return renderable->button.position;
    break;
  default:
    LE_ERROR_CRITICAL("Unhandled type for renderable_set_position");
    return (Vector2){0};
    break;
  }
  return (Vector2){0, 0};
}

void le_renderable_ui_set_position(le_renderable_addr renderable_addr,
                                   Vector2 position) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable) {
    LE_ERROR_CRITICAL(
        "le_renderable_ui_set_position: renderable does not exist");
    return;
  }
  switch (renderable->type) {
  case LE_RENDERABLE_UNDEFINED:
    break;
  case LE_RENDERABLE_RECTANGLE_V:
    le_renderable_rectangle_v_set_position(&renderable->rectangle_v, position);
    break;
  case LE_RENDERABLE_TEXT:
    le_renderable_text_set_position(&renderable->text, position);
    break;
  case LE_RENDERABLE_BUTTON:
    le_renderable_button_set_position(&renderable->button, position);
    break;
  default:
    LE_ERROR_CRITICAL("Unhandled type for renderable_set_position");
    return;
    break;
  }
}

void le_renderable_ui_move(le_renderable_addr renderable_addr,
                           Vector2 displacement) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable) {
    LE_ERROR_CRITICAL("le_renderable_ui_move: renderable does not exist");
    return;
  }
  switch (renderable->type) {
  case LE_RENDERABLE_UNDEFINED:
    break;
  case LE_RENDERABLE_RECTANGLE_V:
    le_renderable_rectangle_v_move(&renderable->rectangle_v, displacement);
    break;
  case LE_RENDERABLE_TEXT:
    le_renderable_text_move(&renderable->text, displacement);
    break;
  case LE_RENDERABLE_BUTTON:
    le_renderable_button_move(&renderable->button, displacement);
    break;
  default:
    LE_ERROR_CRITICAL("Unhandled type for renderable_move");
    return;
    break;
  }
}

void le_renderable_ui_set_size(le_renderable_addr renderable_addr,
                               Vector2 size) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable) {
    LE_ERROR_CRITICAL("le_renderable_ui_set_size: renderable does not exist");
    return;
  }

  switch (renderable->type) {
  case LE_RENDERABLE_UNDEFINED:
    break;
  case LE_RENDERABLE_RECTANGLE_V:
    le_renderable_rectangle_v_set_size(&renderable->rectangle_v, size);
    break;
  case LE_RENDERABLE_TEXT:
    le_renderable_text_set_size(&renderable->text, size);
    break;
  case LE_RENDERABLE_BUTTON:
    le_renderable_button_set_size(&renderable->button, size);
    break;
  default:
    LE_ERROR_CRITICAL("Unhandled type for renderable_set_size");
    return;
    break;
  }
}

void le_renderable_rectangle_v_set_position(
    le_renderable_rectangle_v *rectangle_v, Vector2 position) {
  rectangle_v->position = position;
}

void le_renderable_rectangle_v_move(le_renderable_rectangle_v *rectangle_v,
                                    Vector2 displacement) {
  rectangle_v->position.x += displacement.x;
  rectangle_v->position.y += displacement.y;
}

void le_renderable_rectangle_v_set_size(le_renderable_rectangle_v *rectangle_v,
                                        Vector2 size) {
  rectangle_v->size = size;
}

void le_renderable_text_set_position(le_renderable_text *text,
                                     Vector2 position) {
  text->position = position;
}

void le_renderable_text_move(le_renderable_text *text, Vector2 displacement) {
  text->position.x += displacement.x;
  text->position.y += displacement.y;
}

void le_renderable_text_set_size(__attribute__((unused))
                                 le_renderable_text *text,
                                 __attribute__((unused)) Vector2 size) {
  LE_ERROR_CRITICAL("le_renderable_text_set_size did not implement yet");
}

static void le_renderable_button_center_text(le_renderable_button *button) {
  if (button->render_type != LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR ||
      !button->render_data) {
    return;
  }
  le_renderable_button_render_type_color *color_data =
      (le_renderable_button_render_type_color *)button->render_data;

  Vector2 text_size = {0.0f, 0.0f};
  if (color_data->text) {
    text_size = MeasureTextEx(
        color_data->font ? *color_data->font : GetFontDefault(),
        color_data->text, color_data->font_size, color_data->font_spacing);
  }
  color_data->text_relative_position.x = (button->size.x - text_size.x) / 2;
  color_data->text_relative_position.y = (button->size.y - text_size.y) / 2;
}

void le_renderable_button_initialize(le_renderable_button *button) {
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {
    le_renderable_button_render_type_color *color_data =
        (le_renderable_button_render_type_color *)button->render_data;
    color_data->color_current = color_data->color_default;
    button->state = LE_RENDERABLE_BUTTON_STATE_DEFAULT;
    le_renderable_button_center_text(button);
  } else if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    ((le_renderable_button_render_type_texture *)button->render_data)->tint =
        WHITE;
  }
}

void le_renderable_button_reset(le_renderable_button *button) {
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {
    if (button->render_data) {
      le_renderable_button_render_type_color *color_data =
          (le_renderable_button_render_type_color *)button->render_data;
      if (color_data->text) {
        le_free(color_data->text);
        color_data->text = NULL;
      }
      le_free(button->render_data);
      button->render_data = NULL;
    }
  }
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    if (button->render_data) {
      le_free(button->render_data);
      button->render_data = NULL;
    }
  }
}

void le_renderable_button_set_position(le_renderable_button *button,
                                       Vector2 position) {
  button->position = position;
}

void le_renderable_button_move(le_renderable_button *button,
                               Vector2 displacement) {
  button->position.x += displacement.x;
  button->position.y += displacement.y;
}

void le_renderable_button_set_size(le_renderable_button *button, Vector2 size) {
  button->size = size;
  le_renderable_button_center_text(button);
}

void le_renderable_button_change_state(
    le_renderable_addr renderable_addr,
    le_renderable_button_state button_state) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  if (!renderable || renderable->type != LE_RENDERABLE_BUTTON) {
    LE_ERROR_CRITICAL("le_renderable_button_change_state: renderable does not "
                      "exist, or its type is not LE_RENDERABLE_BUTTON");
    return;
  }
  le_renderable_button *button = (le_renderable_button *)&renderable->button;
  if (button->state == button_state)
    return;

  if (!button->render_data) {
    LE_ERROR_CRITICAL(
        "le_renderable_button_set_size: button->render_data is NULL");
    return;
  }

  button->state = button_state;
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {
    le_renderable_button_render_type_color *color_data =
        (le_renderable_button_render_type_color *)button->render_data;
    switch (button_state) {
    case LE_RENDERABLE_BUTTON_STATE_DEFAULT:
      color_data->color_current = color_data->color_default;
      break;
    case LE_RENDERABLE_BUTTON_STATE_HOVERED:
      color_data->color_current = color_data->color_hover;
      break;
    case LE_RENDERABLE_BUTTON_STATE_PRESSED:
      color_data->color_current = color_data->color_press;
      break;
    };
  } else if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    le_renderable_button_render_type_texture *texture_data =
        (le_renderable_button_render_type_texture *)button->render_data;
    switch (button_state) {
    case LE_RENDERABLE_BUTTON_STATE_DEFAULT:
      texture_data->tint = WHITE;
      break;
    case LE_RENDERABLE_BUTTON_STATE_HOVERED:
      texture_data->tint = (Color){210, 210, 210, 255};
      break;
    case LE_RENDERABLE_BUTTON_STATE_PRESSED:
      texture_data->tint = (Color){150, 150, 150, 255};
      break;
    };
  }
}

void le_render_system_render(le_render_system_addr render_system_addr) {
  le_render_system *render_system = le_render_system_get(render_system_addr);
  if (!render_system) {
    LE_ERROR_CRITICAL("le_render_system_render: render_system does not exist");
    return;
  }

  if (render_system->flag_order_dirty)
    le_render_system_sort_contexts(render_system_addr);

  rlDisableDepthTest();
  rlDisableDepthMask();
  rlDisableBackfaceCulling();

  size_t context_order_count = render_system->pool_render_context_order.count;
  for (size_t i = 0; i < context_order_count; i++) {
    le_render_context_order_entry *context_order_entry =
        lpool_get_at(&render_system->pool_render_context_order, i);
    if (!context_order_entry) {
      continue;
    }
    le_render_context *context = lpool_get(&render_system->pool_render_context,
                                           context_order_entry->context);
    if (!context || context->flag_hidden) {
      continue;
    }
    if (context->type == LE_RENDER_CONTEXT_TYPE_UNDEFINED)
      continue;
    if (context->flag_use_camera2d) {
      BeginMode2D(render_system->camera2d);
    } else {
      BeginMode2D(le_render_manager.window_camera);
    }
    le_render_context_render_ptr(context);
    EndMode2D();
  }
}

void le_render_context_render_ptr(le_render_context *render_context) {
  size_t renderable_count = render_context->pool_renderable.count;
  if (render_context->type == LE_RENDER_CONTEXT_2D) {
    for (size_t i = 0; i < renderable_count; i++) {
      le_renderable *renderable = le_renderable_get_at(render_context, i);
      if (!renderable || renderable->flag_hidden)
        continue;
      switch (renderable->type) {
      case LE_RENDERABLE_UNDEFINED:
        break;
      case LE_RENDERABLE_LINE2D:
        le_render_line2d(&renderable->line2d);
        break;
      case LE_RENDERABLE_RECTANGLE_V:
        le_render_rectangle_v(&renderable->rectangle_v);
        break;
      case LE_RENDERABLE_RECTANGLE_OUTLINED:
        le_render_rectangle_outlined(&renderable->rectangle_outlined);
        break;
      case LE_RENDERABLE_RECTANGLE_TEXTURED:
        le_render_rectangle_textured(&renderable->rectangle_textured);
        break;
      case LE_RENDERABLE_TEXT:
        if (renderable->text.text) {
          le_render_text(&renderable->text);
        }
        break;
      case LE_RENDERABLE_TEXT_EX:
        if (renderable->text_ex.text) {
          le_render_text_ex(&renderable->text_ex);
        }
        break;
      case LE_RENDERABLE_BUTTON:
        if (renderable->button.render_type ==
            LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {
          le_render_button_color(&renderable->button);
        } else if (renderable->button.render_type ==
                   LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
          le_render_button_texture(&renderable->button);
        }
        break;
      default:
        LE_ERROR_CRITICAL("unhandled 2D renderable type");
        continue;
        break;
      }
    }
  } else if (render_context->type == LE_RENDER_CONTEXT_ALL_LINE2D) {
    le_line_renderer_draw(&render_context->line_renderer,
                          &render_context->pool_renderable);
  } else if (render_context->type == LE_RENDER_CONTEXT_ALL_RECTANGLE_V) {
    le_rect_renderer_draw(&render_context->rect_renderer,
                          &render_context->pool_renderable);
  } else {
    LE_ERROR_CRITICAL(
        "le_render_context_render_ptr: unhandled render_context type");
    return;
  }
}

void le_render_line2d(le_renderable_line2d *line2d) {
  DrawLineEx(line2d->start, line2d->end, line2d->thickness, line2d->color);
}

void le_render_rectangle_v(le_renderable_rectangle_v *rectangle_v) {
  DrawRectangleV(rectangle_v->position, rectangle_v->size,
                 rectangle_v->color_bg);
}

void le_render_rectangle_outlined(
    le_renderable_rectangle_outlined *rectangle_outlined) {
  DrawRectangleRec(rectangle_outlined->rectangle,
                   rectangle_outlined->color_inside);
  DrawRectangleLinesEx(rectangle_outlined->rectangle,
                       rectangle_outlined->thickness,
                       rectangle_outlined->color_border);
}

void le_render_rectangle_textured(
    le_renderable_rectangle_textured *rectangle_textured) {
  Texture2D *texture =
      &le_resource_manager.systems[le_render_manager.resource_system_addr]
           .texture_list.textures[rectangle_textured->texture]
           .texture;
  DrawTexturePro(
      *texture, (Rectangle){0.0f, 0.0f, texture->width, texture->height},
      (Rectangle){rectangle_textured->position.x,
                  rectangle_textured->position.y, rectangle_textured->size.x,
                  rectangle_textured->size.y},
      (Vector2){rectangle_textured->size.x / 2, rectangle_textured->size.y / 2},
      rectangle_textured->rotation, WHITE);
}

void le_render_text(le_renderable_text *text) {
  DrawText(text->text, text->position.x, text->position.y, text->font_size,
           text->color);
}

void le_render_text_ex(le_renderable_text_ex *text_ex) {
  Font *font =
      &le_resource_manager.systems[le_render_manager.resource_system_addr]
           .font_list.fonts[text_ex->font]
           .font;
  DrawTextEx(*font, text_ex->text, text_ex->position, text_ex->font_size,
             text_ex->spacing, text_ex->tint);
}

void le_render_button_color(le_renderable_button *button) {
  le_renderable_button_render_type_color *color_data =
      (le_renderable_button_render_type_color *)button->render_data;
  DrawRectangleV(button->position, button->size, color_data->color_current);
  if (color_data->border_thickness > 0.001f) {
    DrawRectangleLinesEx((Rectangle){button->position.x, button->position.y,
                                     button->size.x, button->size.y},
                         color_data->border_thickness,
                         color_data->color_border);
  }
  DrawTextEx(
      color_data->font ? *color_data->font : GetFontDefault(), color_data->text,
      (Vector2){button->position.x + color_data->text_relative_position.x,
                button->position.y + color_data->text_relative_position.y},
      color_data->font_size, color_data->font_spacing,
      color_data->color_foreground);
}

void le_render_button_texture(le_renderable_button *button) {
  Texture2D *texture =
      &le_resource_manager.systems[le_render_manager.resource_system_addr]
           .texture_list
           .textures[((le_renderable_button_render_type_texture *)
                          button->render_data)
                         ->texture]
           .texture;
  DrawTexturePro(
      *texture, (Rectangle){0.0f, 0.0f, texture->width, texture->height},
      (Rectangle){button->position.x, button->position.y, button->size.x,
                  button->size.y},
      (Vector2){0.0f, 0.0f}, 0.0f,
      ((le_renderable_button_render_type_texture *)button->render_data)->tint);
}
