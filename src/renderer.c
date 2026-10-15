#include "renderer.h"

#include "lengine.h"
#include "lerror.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

// Custom 2D passthrough shader: ignores depth/normals/textures completely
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

  // 1. Reallocate CPU memory
  r->vertices = (le_vertex2d *)realloc(r->vertices,
                                       new_capacity * 6 * sizeof(le_vertex2d));

  // 2. Free old GPU buffers
  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);

  // 3. Allocate new larger GPU buffer & VAO
  r->vao_id = rlLoadVertexArray();
  rlEnableVertexArray(r->vao_id);

  r->vbo_id = rlLoadVertexBuffer(
      NULL, (int)(new_capacity * 6 * sizeof(le_vertex2d)), true);

  // Attribute 0: vec2 vertexPosition (offset 0)
  rlSetVertexAttribute(0, 2, RL_FLOAT, false, sizeof(le_vertex2d), 0);
  rlEnableVertexAttribute(0);

  // Attribute 1: vec4 vertexColor (offset 8)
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

void le_line_renderer_draw(le_line_renderer2d *r,
                           const le_renderable *renderables, size_t count) {
  if (count == 0)
    return;

  // Expand buffer dynamically to fit all lines
  le_line_renderer_ensure_capacity(r, count);

  size_t active_lines = 0;
  le_vertex2d *v = r->vertices;

  for (size_t i = 0; i < count; i++) {
    if (renderables[i].flag_deleted)
      continue;

    const le_renderable_line2d *l = &renderables[i].line2d;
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

  // 1. Reallocate CPU buffer
  r->vertices = (le_vertex2d *)realloc(r->vertices,
                                       new_capacity * 6 * sizeof(le_vertex2d));

  // 2. Free old GPU buffers
  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);

  // 3. Re-create new larger GPU buffer & VAO
  r->vao_id = rlLoadVertexArray();
  rlEnableVertexArray(r->vao_id);

  r->vbo_id = rlLoadVertexBuffer(
      NULL, (int)(new_capacity * 6 * sizeof(le_vertex2d)), true);

  // Attribute 0: vec2 vertexPosition (offset 0)
  rlSetVertexAttribute(0, 2, RL_FLOAT, false, sizeof(le_vertex2d), 0);
  rlEnableVertexAttribute(0);

  // Attribute 1: vec4 vertexColor (offset 8) - passed as int, not pointer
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

void le_rect_renderer_draw(le_rect_renderer2d *r,
                           const le_renderable *renderables, size_t count) {
  if (count == 0)
    return;

  // Expand buffer dynamically if rectangle count exceeds capacity
  le_rect_renderer_ensure_capacity(r, count);

  size_t active_rects = 0;
  le_vertex2d *v = r->vertices;

  for (size_t i = 0; i < count; i++) {
    if (renderables[i].flag_deleted)
      continue;

    const le_renderable_rectangle_v *rect = &renderables[i].rectangle_v;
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

  // 1. Flush any pending standard Raylib draw batches
  rlDrawRenderBatchActive();

  // 2. Stream vertices to GPU in a single sub-buffer transfer
  rlUpdateVertexBuffer(r->vbo_id, r->vertices,
                       active_vertices * sizeof(le_vertex2d), 0);

  // 3. Extract active 2D Camera Modelview-Projection matrix
  Matrix matModelView = rlGetMatrixModelview();
  Matrix matProjection = rlGetMatrixProjection();
  Matrix matMVP = MatrixMultiply(matModelView, matProjection);

  // 4. Bind shader and draw entire batch in 1 GPU command
  rlEnableShader(r->shader.id);
  SetShaderValueMatrix(r->shader, r->mvp_loc, matMVP);

  rlEnableVertexArray(r->vao_id);
  rlDrawVertexArray(0, active_vertices);
  rlDisableVertexArray();

  rlDisableShader();
}

void le_rect_renderer_free(le_rect_renderer2d *r) {
  UnloadShader(r->shader);
  if (r->vao_id != 0)
    rlUnloadVertexArray(r->vao_id);
  if (r->vbo_id != 0)
    rlUnloadVertexBuffer(r->vbo_id);
  if (r->vertices != NULL)
    free(r->vertices);
}

// CONTAINER FUNCTIONS
// {
le_render_system_list le_render_manager = (le_render_system_list){
    .systems = NULL,
    .capacity = 0,
    .count = 0,
    .window_camera =
        (Camera2D){
            .offset = (Vector2){0.0f, 0.0f},
            .target = (Vector2){0.0f, 0.0f},
            .rotation = 0.0f,
            .zoom = 1.0f,
        },
};

void le_render_manager_reset() {
  if (le_render_manager.systems) {
    for (size_t sindex = 0; sindex < le_render_manager.count; sindex++) {
      le_render_system_reset(&le_render_manager.systems[sindex]);
    }
    free(le_render_manager.systems);
    le_render_manager.systems = NULL;
  }
  le_render_manager.window_camera = (Camera2D){.offset = (Vector2){0, 0},
                                               .rotation = 0,
                                               .target = (Vector2){0, 0},
                                               .zoom = 1};
}

void le_render_manager_set_resource_system(
    le_resource_system_addr resource_system_addr) {
  le_render_manager.resource_system_addr = resource_system_addr;
}

void le_render_manager_set_virtual_resolution(size_t width, size_t height) {
  le_render_manager.virtual_resolution_width = width;
  le_render_manager.virtual_resolution_height = height;
}

void le_render_manager_apply_window_size(Vector2 window_size) {
  TraceLog(LOG_DEBUG, "new_window_size = (%f, %f)", window_size.x,
           window_size.y);
  float scale =
      fminf(window_size.x / le_render_manager.virtual_resolution_width,
            window_size.y / le_render_manager.virtual_resolution_height);
  float new_offset_x =
      (window_size.x - (le_render_manager.virtual_resolution_width * scale)) *
      0.5f;
  float new_offset_y =
      (window_size.y - (le_render_manager.virtual_resolution_height * scale)) *
      0.5f;

  for (size_t i = 0; i < le_render_manager.count; i++) {
    if (le_render_manager.systems[i].flag_deleted)
      continue;
    le_render_manager.systems[i].camera2d.offset.x = window_size.x / 2.0f;
    le_render_manager.systems[i].camera2d.offset.y = window_size.y / 2.0f;
  }

  le_render_manager.window_camera.zoom = scale;
  le_render_manager.window_camera.offset.x = new_offset_x;
  le_render_manager.window_camera.offset.y = new_offset_y;
}

void le_render_manager_set_window_size(Vector2 window_size) {
  SetWindowSize(window_size.x, window_size.y);
}

void le_render_manager_set_active_context(le_render_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_render_manager.count <= context_addr.system_index,
                  "ui_system", "ui_manager_set_active_context");
  LE_BOUNDS_CHECK(le_render_manager.systems[context_addr.system_index].count <=
                      context_addr.context_index,
                  "ui_context", "ui_manager_set_active_context");
#endif // LE_DEBUG
  le_render_manager.active_context = context_addr;
}

void le_render_manager_zero_init() {
  le_render_manager = (le_render_system_list){
      .capacity = 0,
      .count = 0,
      .systems = 0,
  };
}
le_render_system_addr le_render_system_create() {
  size_t new_system_index;
  int created = 0;
  if (!le_render_manager.systems) {
    le_render_manager.systems =
        (le_render_system *)le_malloc(sizeof(le_render_system) * 1);
    le_render_system_zero_init(&le_render_manager.systems[0]);
    le_render_manager.capacity = 1;
    le_render_manager.count = 1;
    new_system_index = 0;
    created = 1;
  }

  if (!created) {
    for (size_t i = 0; i < le_render_manager.count; i++) {
      if (le_render_manager.systems[i].flag_deleted) {
        le_render_system_zero_init(&le_render_manager.systems[i]);
        new_system_index = i;
        created = 1;
        break;
      }
    }
  }

  if (!created) {
    if (le_render_manager.capacity <= le_render_manager.count) {
      size_t new_capacity = le_render_manager.capacity * 2;
      le_render_manager.systems = (le_render_system *)le_realloc(
          le_render_manager.systems, sizeof(le_render_system) * new_capacity);
      le_render_manager.capacity = new_capacity;
    }
    new_system_index = le_render_manager.count;
    le_render_manager.count++;
  }

  le_render_system *system = &le_render_manager.systems[new_system_index];
  le_render_system_zero_init(system);
  /*  system->camera3d = (Camera3D){.fovy = 60,
                                  .position = (Vector3){-1, 1, -1},
                                  .projection = CAMERA_PERSPECTIVE,
                                  .target = (Vector3){0, 0, 0},
                                  .up = (Vector3){0, 1, 0}};
  */
  return new_system_index;
}

void le_render_system_remove(le_render_system_addr system_index) {
#ifdef LE_DEBUG
  if (le_render_manager.count <= system_index) {
    le_error_out_of_bounds("render system");
    return;
  }
#endif
  le_render_system *render_system = &le_render_manager.systems[system_index];
  le_render_system_reset(render_system);
  render_system->flag_deleted = 1;
}

void le_render_system_reset(le_render_system *render_system) {
  if (!render_system) {
    le_error_not_found("render system");
    return;
  }

  if (!render_system->render_context) {
    return;
  }

  for (size_t i = 0; i < render_system->count; i++) {
    le_render_context_reset(&render_system->render_context[i]);
  }

  free(render_system->render_context);
  render_system->render_context = NULL;
  render_system->count = 0;
  render_system->capacity = 0;
}

void le_render_system_zero_init(le_render_system *render_system) {
  *render_system = (le_render_system){
      .count = 0,
      .capacity = 0,
      .flag_deleted = 0,
      .render_context = NULL,
  };
}

le_render_context_addr
le_render_context_create(le_render_system_addr system_addr,
                         le_render_context_type type) {
  le_render_context_addr addr = {.system_index = system_addr};
  int context_created = 0;

  if (le_render_manager.count <= system_addr) {
    le_error_not_found("render system");
    le_error_critical("render context create");
  }

  le_render_system *render_system = &le_render_manager.systems[system_addr];

  if (!render_system->render_context) {
    render_system->render_context =
        (le_render_context *)le_malloc(sizeof(le_render_context) * 1);
    render_system->capacity = 1;
    render_system->count = 1;
    addr.context_index = 0;
    context_created = 1;
  }

  if (!context_created) {
    for (size_t i = 0; i < render_system->count; i++) {
      if (render_system->render_context[i].flag_deleted) {
        addr.context_index = i;
        context_created = 1;
        break;
      }
    }
  }

  if (!context_created) {
    if (render_system->capacity <= render_system->count) {
      size_t new_capacity = render_system->capacity * 2;
      render_system->render_context = (le_render_context *)le_realloc(
          render_system->render_context,
          sizeof(le_render_context) * new_capacity);
      render_system->capacity = new_capacity;
    }
    addr.context_index = render_system->count;
    render_system->count++;
    context_created = 1;
  }

  le_render_context *new_context =
      &render_system->render_context[addr.context_index];
  le_render_context_zero_init(new_context);

  new_context->type = type;
  return addr;
}

le_render_context *le_render_context_get(le_render_context_addr context_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_render_manager.count <= context_addr.system_index,
                  "render_system", "render_context_get");
  LE_BOUNDS_CHECK(le_render_manager.systems[context_addr.system_index].count <=
                      context_addr.context_index,
                  "render_context", "render_context_get");
#endif // LE_DEBUG
  return &le_render_manager.systems[context_addr.system_index]
              .render_context[context_addr.context_index];
}

void le_render_context_init_batches(le_render_context_addr context_addr) {
  le_render_context *context = le_render_context_get(context_addr);
  switch (context->type) {
  case LE_RENDER_CONTEXT_ALL_LINE2D:
    context->line_renderer = le_line_renderer_init(0);
    TraceLog(LOG_DEBUG, "line batch initialized, context_index = %zu",
             context_addr.context_index);
    break;
  case LE_RENDER_CONTEXT_ALL_RECTANGLE_V:
    context->rect_renderer = le_rect_renderer_init(0);
    TraceLog(LOG_DEBUG, "rect batch initialized, context_index = %zu",
             context_addr.context_index);
  default:
    break;
  }
}
void le_render_context_make_active(le_render_context_addr context_addr) {
  le_render_context *context = le_render_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted render context active");
  }
  context->flag_render = 1;
}

void le_render_context_make_deactive(le_render_context_addr context_addr) {
  le_render_context *context = le_render_context_get(context_addr);
  if (context->flag_deleted) {
    le_error_critical("cant make deleted render context deactive");
  }
  context->flag_render = 0;
}

void le_render_context_remove(le_render_context_addr context_addr) {
#ifdef LE_DEBUG
  if (le_render_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("render system");
    return;
  }

  if (le_render_manager.systems[context_addr.system_index].count <=
      context_addr.context_index) {
    le_error_out_of_bounds("render context");
    abort();
    return;
  }
#endif
  le_render_context *render_context =
      &le_render_manager.systems[context_addr.system_index]
           .render_context[context_addr.context_index];
  le_render_context_reset(render_context);
  render_context->flag_deleted = 1;
}

void le_render_context_clear(le_render_context_addr context_addr) {
#ifdef LE_DEBUG
  if (le_render_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("render system");
    return;
  }

  if (le_render_manager.systems[context_addr.system_index].count <=
      context_addr.context_index) {
    le_error_out_of_bounds("render context");
    return;
  }
#endif
  le_render_context *render_context =
      &le_render_manager.systems[context_addr.system_index]
           .render_context[context_addr.context_index];

  le_render_context_reset(render_context);
}

void le_render_context_reset(le_render_context *context) {
  if (!context) {
    le_error_not_found("render context");
    return;
  }
  /*
    if (context->transform_renderable_index) {
      free(context->transform_renderable_index);
      context->transform_renderable_index = NULL;
    }

    if (context->transforms) {
      free(context->transforms);
      context->transforms = NULL;
    }
    context->transforms_capacity = 0;
   */
  if (context->type == LE_RENDER_CONTEXT_ALL_LINE2D) {
    if (context->line_renderer.flag_shader_exist) {
      UnloadShader(context->line_renderer.shader);
      context->line_renderer.flag_shader_exist = 0;
    }
    if (context->line_renderer.vertices) {
      free(context->line_renderer.vertices);
      context->line_renderer.vertices = NULL;
    }
  }
  if (context->type == LE_RENDER_CONTEXT_ALL_RECTANGLE_V) {
    if (context->rect_renderer.flag_shader_exist) {
      UnloadShader(context->rect_renderer.shader);
      context->rect_renderer.flag_shader_exist = 0;
    }
    if(context->rect_renderer.vertices) {
      free(context->rect_renderer.vertices);
      context->rect_renderer.vertices = NULL;
    }
  }
  if (context->renderables) {
    free(context->renderables);
    context->renderables = NULL;
  }
  context->capacity = 0;
  context->count = 0;
  //  context->count_alive = 0;
}

void le_render_context_zero_init(le_render_context *context) {
  *context = (le_render_context){
      .count = 0,
      //                                 .count_alive = 0,
      .capacity = 0,
      .flag_deleted = 0,
      .flag_render = 0,
      .flag_use_camera2d = 0,
      .renderables = NULL,
      //                                 .transforms_capacity = 0,
      //                                 .transform_renderable_index = NULL,
      //                                 .transforms = NULL
  };
}

void le_renderable_reserve(le_render_context_addr context_addr, size_t count) {
#ifdef LE_DEBUG
  if (le_render_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("render system");
    le_error_critical("renderable create");
  }

  if (le_render_manager.systems[context_addr.system_index].count <=
      context_addr.context_index) {
    le_error_out_of_bounds("render context");
    le_error_critical("renderable create");
  }
#endif
  le_render_context *context =
      &le_render_manager.systems[context_addr.system_index]
           .render_context[context_addr.context_index];

  if (context->capacity < count) {
    if (context->renderables) {
      context->renderables = (le_renderable *)le_realloc(
          context->renderables, count * sizeof(le_renderable));
    } else {
      context->renderables =
          (le_renderable *)le_malloc(count * sizeof(le_renderable));
    }
    context->capacity = count;
  }
}

le_renderable_addr le_renderable_create(le_render_context_addr context_addr) {
  le_renderable_addr renderable_addr = {
      .system_index = context_addr.system_index,
      .context_index = context_addr.context_index,
  };
  int created = 0;
#ifdef LE_DEBUG
  if (le_render_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("render system");
    le_error_critical("renderable create");
  }

  if (le_render_manager.systems[context_addr.system_index].count <=
      context_addr.context_index) {
    le_error_out_of_bounds("render context");
    le_error_critical("renderable create");
  }
#endif
  le_render_context *context =
      &le_render_manager.systems[context_addr.system_index]
           .render_context[context_addr.context_index];

  if (!context->renderables) {
    context->renderables =
        (le_renderable *)le_malloc(sizeof(le_renderable) * 1);
    context->capacity = 1;
    context->count = 1;
    renderable_addr.renderable_index = 0;
    created = 1;
  }

  if (!created) {
    for (size_t i = 0; i < context->count; i++) {
      if (context->renderables[i].flag_deleted) {
        le_renderable_zero_init(&context->renderables[i]);
        renderable_addr.renderable_index = i;
        created = 1;
        break;
      }
    }
  }

  if (!created) {
    if (context->capacity <= context->count) {
      size_t new_capacity = context->capacity * 2;
      context->renderables = (le_renderable *)le_realloc(
          context->renderables, sizeof(le_renderable) * new_capacity);
      context->capacity = new_capacity;
    }
    renderable_addr.renderable_index = context->count;
    context->count++;
  }

  le_renderable *renderable =
      &context->renderables[renderable_addr.renderable_index];
  le_renderable_zero_init(renderable);

  /*
    if (context->transforms_capacity <= context->count_alive) {
    if (context->transforms_capacity == 0) {
      context->transforms = (Matrix *)le_malloc(sizeof(Matrix) * 1);
      context->transform_renderable_index =
          (size_t *)le_malloc(sizeof(size_t) * 1);
      context->transforms_capacity = 1;
    } else {
      size_t new_transform_capacity = context->transforms_capacity * 2;
      context->transforms = (Matrix *)le_realloc(
          context->transforms, sizeof(Matrix) * new_transform_capacity);
      context->transform_renderable_index =
          (size_t *)le_realloc(context->transform_renderable_index,
                               sizeof(size_t) * new_transform_capacity);
      context->transforms_capacity = new_transform_capacity;
    }
  }
  renderable->transform_addr = (le_renderable_transform_addr){
      .context_addr = context_addr,
      .transform_index = context->count_alive,
  };
  context->transform_renderable_index[context->count_alive] =
      renderable_addr.renderable_index;
  context->transforms[context->count_alive] = MatrixIdentity();
  context->count_alive++;
  */
  return renderable_addr;
}

le_renderable_addr *
le_renderable_create_bulk(le_render_context_addr context_addr, size_t count) {
  le_renderable_addr renderable_addr = {
      .system_index = context_addr.system_index,
      .context_index = context_addr.context_index,
  };
#ifdef LE_DEBUG
  if (le_render_manager.count <= context_addr.system_index) {
    le_error_out_of_bounds("render system");
    le_error_critical("renderable create");
  }

  if (le_render_manager.systems[context_addr.system_index].count <=
      context_addr.context_index) {
    le_error_out_of_bounds("render context");
    le_error_critical("renderable create");
  }
#endif

  le_renderable_reserve(context_addr, count);
  le_renderable_addr *renderable_addrs =
      (le_renderable_addr *)le_malloc(count * sizeof(le_renderable_addr));
  le_render_context *context =
      &le_render_manager.systems[context_addr.system_index]
           .render_context[context_addr.context_index];

  size_t previous_renderable_index = 0;
  for (size_t i = 0; i < count; i++) {
    int renderable_created = 0;

    if (!context->renderables) {
      context->renderables =
          (le_renderable *)le_malloc(sizeof(le_renderable) * 1);
      context->capacity = 1;
      context->count = 0;
      renderable_addr.renderable_index = 0;
      renderable_created = 1;
    }

    if (!renderable_created) {
      for (size_t i = previous_renderable_index + 1; i < context->count; i++) {
        if (context->renderables[i].flag_deleted) {
          le_renderable_zero_init(&context->renderables[i]);
          renderable_addr.renderable_index = i;
        }
      }
    }

    if (!renderable_created) {
      if (context->capacity <= context->count) {
        size_t new_capacity = context->capacity * 2;
        context->renderables = (le_renderable *)le_realloc(
            context->renderables, sizeof(le_renderable) * new_capacity);
        context->capacity = new_capacity;
      }
    }

    if (!renderable_created) {
      renderable_addr.renderable_index = context->count;
    }
    context->count++;

    le_renderable *renderable =
        &context->renderables[renderable_addr.renderable_index];
    le_renderable_zero_init(renderable);
    /*
        if (context->transforms_capacity <= context->count_alive) {
          if (context->transforms_capacity == 0) {
            context->transforms = (Matrix *)le_malloc(sizeof(Matrix) * 1);
            context->transform_renderable_index =
                (size_t *)le_malloc(sizeof(size_t) * 1);
            context->transforms_capacity = 1;
          } else {
            size_t new_transform_capacity = context->transforms_capacity * 2;
            context->transforms = (Matrix *)le_realloc(
                context->transforms, sizeof(Matrix) * new_transform_capacity);
            context->transform_renderable_index =
                (size_t *)le_realloc(context->transform_renderable_index,
                                     sizeof(size_t) * new_transform_capacity);
            context->transforms_capacity = new_transform_capacity;
          }
        }
        renderable->transform_addr = (le_renderable_transform_addr){
            .context_addr = context_addr,
            .transform_index = context->count_alive,
        };
        context->transform_renderable_index[context->count_alive] =
            renderable_addr.renderable_index;
        context->transforms[context->count_alive] = MatrixIdentity();
        context->count_alive++;
        */
    renderable_addrs[i] = renderable_addr;
    previous_renderable_index = renderable_addr.renderable_index;
  }
  return renderable_addrs;
}

le_renderable_addr le_renderable_create_active_context() {
  return le_renderable_create(le_render_manager.active_context);
}

le_renderable *le_renderable_get(le_renderable_addr addr) {
  return &le_render_manager.systems[addr.system_index]
              .render_context[addr.context_index]
              .renderables[addr.renderable_index];
}

void le_renderable_remove(le_renderable_addr renderable_addr) {
  le_renderable *renderable =
      &le_render_manager.systems[renderable_addr.system_index]
           .render_context[renderable_addr.context_index]
           .renderables[renderable_addr.renderable_index];

  switch (renderable->type) {
  case LE_RENDERABLE_BUTTON:
    le_renderable_button_reset(&renderable->button);
    break;
  case LE_RENDERABLE_TEXT:
    le_renderable_text_reset(&renderable->text);
    break;
  case LE_RENDERABLE_UNDEFINED:
  case LE_RENDERABLE_RECTANGLE_V:
    //  case LE_RENDERABLE_MESH_NODE:
  case LE_RENDERABLE_LINE2D:
  default:
    break;
  }
  /*
    le_render_context *context =
        le_render_context_get(renderable->transform_addr.context_addr);
    context->transforms[renderable->transform_addr.transform_index] =
        context->transforms[context->count_alive - 1];
    le_renderable *renderable_transform_move =
        le_renderable_get((le_renderable_addr){
            .system_index = renderable_addr.system_index,
            .context_index = renderable_addr.context_index,
            .renderable_index =
                context->transform_renderable_index[context->count_alive - 1]});
    renderable_transform_move->transform_addr.transform_index =
        renderable->transform_addr.transform_index;
    context->count_alive--;
  */
  renderable->flag_deleted = 1;
}

void le_renderable_zero_init(le_renderable *renderable) {
  *renderable = (le_renderable){
      .flag_deleted = 0,
      .type = LE_RENDERABLE_UNDEFINED,
  };
}
// }

void le_renderable_text_reset(le_renderable_text *text) {
  if (text->text) {
    free(text->text);
  }
}

Vector2 le_renderable_ui_get_position(le_renderable_addr renderable_addr) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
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
#ifdef LE_DEBUG
    le_error_critical("Unhandled type for renderable_set_position");
#endif
    break;
  }
  return (Vector2){0, 0};
}

void le_renderable_ui_set_position(le_renderable_addr renderable_addr,
                                   Vector2 position) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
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
#ifdef LE_DEBUG
    le_error_critical("Unhandled type for renderable_set_position");
#endif
    break;
  }
}

void le_renderable_ui_move(le_renderable_addr renderable_addr,
                           Vector2 displacement) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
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
#ifdef LE_DEBUG
    le_error_critical("Unhandled type for renderable_move");
#endif
    break;
  }
}
void le_renderable_ui_set_size(le_renderable_addr renderable_addr,
                               Vector2 size) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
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
#ifdef LE_DEBUG
    le_error_critical("Unhandled type for renderable_set_size");
#endif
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

void le_renderable_rectangle_v_set_size(__attribute__((unused))
                                        le_renderable_rectangle_v *rectangle_v,
                                        __attribute__((unused)) Vector2 size) {
  le_error_critical(
      "le_renderable_rectangle_v_set_size did not implemented yet");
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
  le_error_critical("le_renderable_text_set_size did not implemented yet");
}

void le_renderable_button_initialize(le_renderable_button *button) {
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_COLOR) {
    le_renderable_button_render_type_color *color_data =
        (le_renderable_button_render_type_color *)button->render_data;
    color_data->color_current = color_data->color_default;
    button->state = LE_RENDERABLE_BUTTON_STATE_DEFAULT;

    Vector2 text_size =
      MeasureTextEx(color_data->font ? *color_data->font : GetFontDefault(), color_data->text, color_data->font_size,
                      color_data->font_spacing);
    color_data->text_relative_position.x = (button->size.x - text_size.x) / 2;
    color_data->text_relative_position.y = (button->size.y - text_size.y) / 2;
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
        free(color_data->text);
        color_data->text = NULL;
      }
      free(button->render_data);
      button->render_data = NULL;
    }
  }
  if (button->render_type == LE_RENDERABLE_BUTTON_RENDER_TYPE_TEXTURE) {
    if (button->render_data) {
      free(button->render_data);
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
}

/*
void le_renderable_mesh_tree_set_position(le_renderable_addr mesh_node_addr,
                                          Vector3 position,
                                          le_animation *owner_animation) {
  le_renderable *renderable = le_renderable_get(mesh_node_addr);
  le_render_context *context = le_render_context_get(
      (le_render_context_addr){.system_index = mesh_node_addr.system_index,
                               .context_index = mesh_node_addr.context_index});
  le_renderable_mesh_node *node =
      (le_renderable_mesh_node *)&renderable->mesh_node;
  Vector3 move = (Vector3){
      position.x - node->pivot.x,
      position.y - node->pivot.y,
      position.z - node->pivot.z,
  };

  node->pivot.x = position.x;
  node->pivot.y = position.y;
  node->pivot.z = position.z;

  Matrix *transform =
      &context->transforms[renderable->transform_addr.transform_index];
  Matrix translate_matrix = MatrixTranslate(move.x, move.y, move.z);
  *transform = MatrixMultiply(*transform, translate_matrix);

  for (size_t i = 0; i < renderable->mesh_node.animation_count; i++) {
    le_animation *animation =
        le_animation_get(renderable->mesh_node.animations[i]);
    if (animation == owner_animation)
      continue;
    if (animation->type == LE_ANIMATION_MESH_MOVE) {
      // animation->mesh_move.final_position =
      // Vector3Transform(animation->mesh_move.final_position,
      // translate_matrix);
    }
  }
  for (size_t i = 0; i < node->next_nodes.next_mesh_count; i++) {
    le_renderable *next_node_renderable =
        le_renderable_get(node->next_nodes.next_mesh[i]);
    le_renderable_mesh_node *next_node =
        (le_renderable_mesh_node *)&next_node_renderable->mesh_node;
    le_renderable_mesh_tree_set_position(next_node->renderable_addr,
                                         (Vector3){
                                             move.x + next_node->pivot.x,
                                             move.y + next_node->pivot.y,
                                             move.z + next_node->pivot.z,
                                         },
                                         NULL);
  }
}

void le_renderable_mesh_tree_move(le_renderable_addr mesh_node_addr,
                                  Vector3 move, le_animation *owner_animation) {
  le_renderable *renderable = le_renderable_get(mesh_node_addr);
  le_render_context *context = le_render_context_get(
      (le_render_context_addr){.system_index = mesh_node_addr.system_index,
                               .context_index = mesh_node_addr.context_index});

  le_renderable_mesh_node *node =
      (le_renderable_mesh_node *)&renderable->mesh_node;
  Vector3 move_scaled = (Vector3){
      move.x / node->scale.x, move.y / node->scale.y, move.z / node->scale.z};

  Matrix *transform =
      &context->transforms[renderable->transform_addr.transform_index];
  transform->m12 += move_scaled.x;
  transform->m13 += move_scaled.y;
  transform->m14 += move_scaled.z;

  node->position.x += move_scaled.x;
  node->position.y += move_scaled.y;
  node->position.z += move_scaled.z;

  for (size_t i = 0; i < renderable->mesh_node.animation_count; i++) {
    le_animation *animation =
        le_animation_get(renderable->mesh_node.animations[i]);
    if (animation == owner_animation)
      continue;
    if (animation->type == LE_ANIMATION_MESH_MOVE) {
      animation->mesh_move.final_position.x += move_scaled.x;
      animation->mesh_move.final_position.y += move_scaled.y;
      animation->mesh_move.final_position.z += move_scaled.z;
    }
    // TODO : CONSIDER ROTATION TOO
  }

  for (size_t i = 0; i < node->next_nodes.next_mesh_count; i++) {
    le_renderable_mesh_tree_move(node->next_nodes.next_mesh[i], move, NULL);
  }
}
*/
/*
void le_renderable_mesh_tree_move(le_renderable_addr mesh_node_addr, Vector3
move, le_animation *owner_animation) { le_renderable *renderable =
le_renderable_get(mesh_node_addr); le_render_context *context =
le_render_context_get((le_render_context_addr) { .system_index =
mesh_node_addr.system_index, .context_index = mesh_node_addr.context_index
    });
  le_renderable_mesh_node *node =
(le_renderable_mesh_node*)&renderable->mesh_node; Vector3 move_scaled =
(Vector3) { move.x / node->scale.x, move.y / node->scale.y, move.z /
node->scale.z }; Matrix *transform =
&context->transforms[renderable->transform_addr.transform_index]; Matrix
translate_matrix = MatrixTranslate(move_scaled.x, move_scaled.y, move_scaled.z);

  for (size_t i = 0; i < renderable->mesh_node.animation_count; i ++) {
    le_animation *animation =
le_animation_get(renderable->mesh_node.animations[i]); if (animation ==
owner_animation) continue; animation->mesh_move.final_position =
Vector3Transform(animation->mesh_move.final_position, translate_matrix);
  }

  *transform = MatrixMultiply(*transform, translate_matrix);
  node->pivot = Vector3Transform(node->pivot_initial, *transform);
  for (size_t i = 0; i < node->next_nodes.next_mesh_count; i ++) {
    le_renderable_mesh_tree_move(node->next_nodes.next_mesh[i], move, NULL);
  }
}
*/
/*
void le_renderable_mesh_tree_rotate(le_renderable_addr mesh_node_addr,
                                    Vector2 rotation,
                                    le_animation *owner_animation) {
  le_renderable *renderable = le_renderable_get(mesh_node_addr);
  le_render_context *context = le_render_context_get(
      (le_render_context_addr){.system_index = mesh_node_addr.system_index,
                               .context_index = mesh_node_addr.context_index});
  le_renderable_mesh_node *node =
      (le_renderable_mesh_node *)&renderable->mesh_node;
  node->rotation.x += rotation.x;
  node->rotation.y += rotation.y;
  Matrix *transform =
      &context->transforms[renderable->transform_addr.transform_index];
  *transform = MatrixTranslate(-node->pivot.x, -node->pivot.y, -node->pivot.z);
  *transform = RotatePitch(*transform, node->rotation.x);
  *transform = RotateYaw(*transform, node->rotation.y);
  *transform = MatrixMultiply(
      *transform, MatrixTranslate(node->position.x + node->pivot.x,
                                  node->position.y + node->pivot.y,
                                  node->position.z + node->pivot.z));

  for (size_t i = 0; i < renderable->mesh_node.animation_count; i++) {
    le_animation *animation =
        le_animation_get(renderable->mesh_node.animations[i]);
    if (animation == owner_animation)
      continue;
    if (animation->type == LE_ANIMATION_MESH_MOVE) {
      continue; // TODO : HANDLE MULTIPLE ANIMATIONS
    }
  }

  for (size_t i = 0; i < node->next_nodes.next_mesh_count; i++) {
    le_renderable_mesh_tree_rotate(node->next_nodes.next_mesh[i], rotation,
                                   NULL);
  }
}

void le_renderable_mesh_tree_scale(le_renderable_addr mesh_node_addr,
                                   Vector3 pivot, float scale) {
  le_renderable *renderable = le_renderable_get(mesh_node_addr);
  le_render_context *context = le_render_context_get(
      (le_render_context_addr){.system_index = mesh_node_addr.system_index,
                               .context_index = mesh_node_addr.context_index});

  le_renderable_mesh_node *node =
      (le_renderable_mesh_node *)&renderable->mesh_node;
  node->scale = (Vector3){node->scale.x * scale, node->scale.y * scale,
                          node->scale.z * scale};
  Matrix *transform =
      &context->transforms[renderable->transform_addr.transform_index];

  *transform = MatrixMultiply(
      MatrixMultiply(
          MatrixMultiply(*transform,
                         MatrixTranslate(-pivot.x, -pivot.y, -pivot.z)),
          MatrixScale(scale, scale, scale)),
      MatrixTranslate(pivot.x, pivot.y, pivot.z));
  node->pivot = Vector3Transform(pivot, *transform);
  for (size_t i = 0; i < node->next_nodes.next_mesh_count; i++) {
    le_renderable_mesh_tree_scale(node->next_nodes.next_mesh[i], pivot, scale);
  }
}
*/
void le_renderable_button_change_state(
    le_renderable_addr renderable_addr,
    le_renderable_button_state button_state) {
  le_renderable *renderable = le_renderable_get(renderable_addr);
  le_renderable_button *button = (le_renderable_button *)&renderable->button;
  if (button->state == button_state)
    return;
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

void le_render_system_render(le_render_system_addr system_addr) {
#ifdef LE_DEBUG
  LE_BOUNDS_CHECK(le_render_manager.count <= system_addr, "render_system",
                  "render_system_render");
#endif // LE_DEBUG

  le_render_system *system = &le_render_manager.systems[system_addr];
  /*
    BeginMode3D(system->camera3d);
  for (size_t i = 0; i < system->count; i++) {
    le_render_context *context = &system->render_context[i];
    if (!context->flag_deleted && context->flag_render) {
      if (context->type != LE_RENDER_CONTEXT_3D_MESH)
        continue;
      le_render_context_render(context);
    }
  }
  EndMode3D();
*/
  rlDisableDepthTest();
  rlDisableDepthMask();
  rlDisableBackfaceCulling();

  for (size_t i = 0; i < system->count; i++) {
    le_render_context *context = &system->render_context[i];
    if (!context->flag_deleted && context->flag_render) {
      if (context->type == LE_RENDER_CONTEXT_TYPE_UNDEFINED)
        continue;
      if (context->flag_use_camera2d) {
        BeginMode2D(system->camera2d);
      } else {
        BeginMode2D(le_render_manager.window_camera);
      }
      le_render_context_render(context);
      EndMode2D();
    }
  }
}

void le_render_context_render(le_render_context *context) {
  if (context->type == LE_RENDER_CONTEXT_2D) {
    for (size_t i = 0; i < context->count; i++) {
      if (context->renderables[i].flag_deleted)
        continue;
      le_renderable *renderable = &context->renderables[i];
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
        le_render_text(&renderable->text);
        break;
      case LE_RENDERABLE_TEXT_EX:
        le_render_text_ex(&renderable->text_ex);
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
        le_error_critical("unhandled 2D renderable type");
        break;
      }
    }
  } else if (context->type == LE_RENDER_CONTEXT_ALL_LINE2D) {
    le_line_renderer_draw(&context->line_renderer, context->renderables,
                          context->count);
  } else if (context->type == LE_RENDER_CONTEXT_ALL_RECTANGLE_V) {
    le_rect_renderer_draw(&context->rect_renderer, context->renderables,
                          context->count);
  } else {
    for (size_t i = 0; i < context->count; i++) {
      if (context->renderables[i].flag_deleted)
        continue;
      le_renderable *renderable = &context->renderables[i];
      switch (renderable->type) {
      default:
        le_error_critical("unhandled renderable type");
        break;
      }
    }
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
/*
void le_render_mesh_context(le_render_context *context) {
  DrawMeshInstanced(context->mesh, context->material, context->transforms,
                    context->count_alive);
  // TODO : JUST FOR TEST!!
  for (size_t i = 0; i < context->count; i++) {
    le_renderable *renderable = &context->renderables[i];
    if (renderable->flag_deleted)
      continue;
    DrawSphere(renderable->mesh_node.position, 0.25f, RED);
    DrawSphere(
        Vector3Add(renderable->mesh_node.position, renderable->mesh_node.pivot),
        0.25f, GREEN);
  }
}
*/
