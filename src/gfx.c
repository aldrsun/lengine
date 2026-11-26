#include "gfx.h"

#include <math.h>
#include <stdbool.h>

#include <raylib.h>
#include <rlgl.h>

enum {
  KIND_DISC = 1,
  KIND_GLOW,
  KIND_BOX,
  KIND_BOX_RING,
  KIND_BOX_SHADOW,
  KIND_RECT,
  KIND_STAR,
};

// clang-format off
static const char *SHAPE_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "out vec2 fragTexCoord;\n"
    "out vec4 fragColor;\n"
    "flat out int fragKind;\n"
    "flat out float fragParam;\n"
    "void main()\n"
    "{\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragColor = vertexColor;\n"
    "    float z = vertexPosition.z;\n"
    "    if (z < 0.5) {\n"                        /* raylib vertex */
    "        fragKind = 0;\n"
    "        fragParam = 0.0;\n"
    "        gl_Position = mvp*vec4(vertexPosition, 1.0);\n"
    "    } else {\n"                              /* one of our shapes. decode z */
    "        float kind = floor(z + 0.25);\n"
    "        float y = clamp(2.0*(z - kind), 0.0, 0.9999);\n"
    "        fragKind = int(kind);\n"
    "        fragParam = y/(1.0 - y);\n"
    "        gl_Position = mvp*vec4(vertexPosition.xy, 0.0, 1.0);\n"
    "        gl_Position.z = 0.0;\n"
    "    }\n"
    "}\n";

static const char *SHAPE_FS =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "flat in int fragKind;\n"
    "flat in float fragParam;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "out vec4 finalColor;\n"
    "\n"
    "float Coverage(float d) { return clamp(0.5 - d/max(fwidth(d), 1e-6), 0.0, 1.0); }\n"
    "\n"
    "float BoxDistance(vec2 e) { return length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - 1.0; }\n"
    "\n"
    "float StarDistance(vec2 p, float rf)\n"
    "{\n"
    "    const vec2 k1 = vec2(0.809016994375, -0.587785252292);\n"
    "    const vec2 k2 = vec2(-k1.x, k1.y);\n"
    "    p.x = abs(p.x);\n"
    "    p -= 2.0*max(dot(k1, p), 0.0)*k1;\n"
    "    p -= 2.0*max(dot(k2, p), 0.0)*k2;\n"
    "    p.x = abs(p.x);\n"
    "    p.y -= 1.0;\n"
    "    vec2 ba = rf*vec2(-k1.y, k1.x) - vec2(0.0, 1.0);\n"
    "    float h = clamp(dot(p, ba)/dot(ba, ba), 0.0, 1.0);\n"
    "    return length(p - ba*h)*sign(p.y*ba.x - p.x*ba.y);\n"
    "}\n"
    "\n"
    "void main()\n"
    "{\n"
    "    if (fragKind == 0) {\n"                  /* raylib's default shader */
    "        finalColor = texture(texture0, fragTexCoord)*colDiffuse*fragColor;\n"
    "        return;\n"
    "    }\n"
    "    vec2 p = fragTexCoord;\n"
    "    float k = fragParam;\n"
    "    float a;\n"
    "    if (fragKind == 1) {\n"                  // disc / ring
    "        float r = length(p);\n"
    "        a = Coverage(r - 1.0);\n"
    "        if (k > 0.0) a *= 1.0 - Coverage(r - k);\n"
    "    } else if (fragKind == 2) {\n"           // glow
    "        float t = length(p);\n"
    "        a = t < 0.35 ? mix(1.0, 0.32, t/0.35) : mix(0.32, 0.0, min((t - 0.35)/0.65, 1.0));\n"
    "    } else if (fragKind == 6) {\n"          // rectangle
    "        a = Coverage(abs(p.x) - 1.0)*Coverage(abs(p.y) - 1.0);\n"
    "    } else if (fragKind == 7) {\n"          // star
    "        a = Coverage(StarDistance(p, k));\n"
    "    } else {\n"                            // rounded boxes
    "        float d = BoxDistance(p);\n"
    "        if (fragKind == 3)      a = Coverage(d);\n"                                  // fill
    "        else if (fragKind == 4) a = Coverage(d)*(1.0 - Coverage(d + k));\n"
    "        else                    a = d < 0.0 ? mix(1.0, 0.4, clamp(1.0 + d/k, 0.0, 1.0))\n"
    "                                            : mix(0.4, 0.0, clamp(d/k, 0.0, 1.0));\n"
    "    }\n"
    "    if (a*fragColor.a < 0.002) discard;\n"   // nothing to blend
    "    finalColor = vec4(fragColor.rgb, fragColor.a*a)*colDiffuse;\n"
    "}\n";
// clang-format on

static Shader shape_shader;
static bool shader_ok;

void le_gfx_init(void) {
  shape_shader = LoadShaderFromMemory(SHAPE_VS, SHAPE_FS);
  shader_ok = shape_shader.id != 0 && shape_shader.id != rlGetShaderIdDefault();
  if (!shader_ok)
    TraceLog(LOG_ERROR,
             "GFX: shape shader failed to compile, shapes will look wrong");
}

void le_gfx_shutdown(void) {
  if (shader_ok)
    UnloadShader(shape_shader);
  shader_ok = false;
}

void le_gfx_begin_frame(void) {
  if (shader_ok)
    BeginShaderMode(shape_shader);
}
void le_gfx_end_frame(void) {
  if (shader_ok)
    EndShaderMode();
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

Color le_gfx_mix(Color a, Color b, float t) {
  t = clamp01(t);
  return (Color){(unsigned char)(a.r + (b.r - a.r) * t),
                 (unsigned char)(a.g + (b.g - a.g) * t),
                 (unsigned char)(a.b + (b.b - a.b) * t),
                 (unsigned char)(a.a + (b.a - a.a) * t)};
}

Color le_gfx_fade(Color c, float alpha) {
  c.a = (unsigned char)(c.a * clamp01(alpha));
  return c;
}

static float encode_param(int kind, float x) {
  if (x < 0)
    x = 0;
  return (float)kind + 0.5f * x / (1.0f + x);
}

static float pixel_size(void) {
  Matrix m = rlGetMatrixModelview(), t = rlGetMatrixTransform();
  float s = sqrtf(m.m0 * m.m0 + m.m1 * m.m1) * sqrtf(t.m0 * t.m0 + t.m1 * t.m1);
  return s > 1e-6f ? 1.0f / s : 1.0f;
}

static void vert(float x, float y, float u, float v, float z, Color c) {
  rlColor4ub(c.r, c.g, c.b, c.a);
  rlTexCoord2f(u, v);
  rlVertex3f(x, y, z);
}

static void box_shape(Rectangle r, float radius, float margin, int kind,
                      float param, Color top, Color bottom) {
  float hw = r.width * 0.5f, hh = r.height * 0.5f;
  if (hw <= 0 || hh <= 0)
    return;
  float px = pixel_size();
  float small = fminf(hw, hh);
  float rad = fminf(fmaxf(radius, 0), small);
  if (rad < 0.5f * px)
    rad = fminf(0.5f * px, small);
  float m = margin + px; // extra room for soft edges
  float cx = r.x + hw, cy = r.y + hh;

  float e_out = (m + rad) / rad;
  float ex = -(hw - rad) / rad,
        ey = -(hh - rad) / rad;
  float xs[3] = {cx - hw - m, cx, cx + hw + m};
  float ys[3] = {cy - hh - m, cy, cy + hh + m};
  Color cs[3];
  for (int j = 0; j < 3; j++)
    cs[j] = le_gfx_mix(top, bottom, (ys[j] - r.y) / r.height);
  float z = encode_param(kind, param / rad);

  rlBegin(RL_QUADS);
  for (int j = 0; j < 2; j++) {
    float v0 = j == 0 ? e_out : ey, v1 = j == 0 ? ey : e_out;
    for (int i = 0; i < 2; i++) {
      float u0 = i == 0 ? e_out : ex, u1 = i == 0 ? ex : e_out;
      vert(xs[i], ys[j], u0, v0, z, cs[j]);
      vert(xs[i], ys[j + 1], u0, v1, z, cs[j + 1]);
      vert(xs[i + 1], ys[j + 1], u1, v1, z, cs[j + 1]);
      vert(xs[i + 1], ys[j], u1, v0, z, cs[j]);
    }
  }
  rlEnd();
}

void le_gfx_round_rect(Rectangle r, float radius, Color top, Color bottom) {
  box_shape(r, radius, 0, KIND_BOX, 0, top, bottom);
}

void le_gfx_round_rect_lines(Rectangle r, float radius, float thick, Color c) {
  if (thick <= 0)
    return;
  box_shape(r, radius, 0, KIND_BOX_RING, thick, c, c);
}

void le_gfx_shadow(Rectangle r, float radius, float blur, Color c) {
  float h = fmaxf(blur * 0.5f, 0.01f);
  box_shape(r, radius, h, KIND_BOX_SHADOW, h, c, c);
}

static void disc_shape(Vector2 c, float rx, float ry, int kind, float param,
                       bool aa_margin, Color col) {
  if (rx <= 0 || ry <= 0 || col.a == 0)
    return;
  float px = aa_margin ? pixel_size() : 0;
  float mx = rx + px, my = ry + px;
  float ux = mx / rx, uy = my / ry;
  float z = encode_param(kind, param);
  rlBegin(RL_QUADS);
  vert(c.x - mx, c.y - my, -ux, -uy, z, col);
  vert(c.x - mx, c.y + my, -ux, uy, z, col);
  vert(c.x + mx, c.y + my, ux, uy, z, col);
  vert(c.x + mx, c.y - my, ux, -uy, z, col);
  rlEnd();
}

void le_gfx_circle(Vector2 centre, float radius, Color c) {
  disc_shape(centre, radius, radius, KIND_DISC, 0, true, c);
}
void le_gfx_ellipse(Vector2 centre, float rx, float ry, Color c) {
  disc_shape(centre, rx, ry, KIND_DISC, 0, true, c);
}

void le_gfx_ring(Vector2 centre, float inner, float outer, Color c) {
  if (inner > outer) {
    float t = inner;
    inner = outer;
    outer = t;
  }
  disc_shape(centre, outer, outer, KIND_DISC,
             outer > 0 ? fmaxf(inner, 0) / outer : 0, true, c);
}

void le_gfx_glow(Vector2 centre, float radius, Color inner) {
  disc_shape(centre, radius, radius, KIND_GLOW, 0, false, inner);
}

static void begin_plain(void) {
  rlSetTexture(
      rlGetTextureIdDefault()); /* white 1x1: texture * colour = colour */
  rlBegin(RL_QUADS);
  rlTexCoord2f(0, 0);
}

static void end_plain(void) {
  rlEnd();
  rlSetTexture(0);
}

void le_gfx_line(Vector2 a, Vector2 b, float thick, Color c) {
  float dx = b.x - a.x, dy = b.y - a.y, len = sqrtf(dx * dx + dy * dy);
  if (len <= 0 || thick <= 0 || c.a == 0)
    return;
  float k = thick * 0.5f / len, nx = -dy * k, ny = dx * k;
  begin_plain();
  rlColor4ub(c.r, c.g, c.b, c.a);
  rlVertex2f(a.x + nx, a.y + ny);
  rlVertex2f(a.x - nx, a.y - ny);
  rlVertex2f(b.x - nx, b.y - ny);
  rlVertex2f(b.x + nx, b.y + ny);
  end_plain();
}

void le_gfx_quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color ca, Color cb,
                 Color cc, Color cd) {
  begin_plain();
  rlColor4ub(ca.r, ca.g, ca.b, ca.a);
  rlVertex2f(a.x, a.y);
  rlColor4ub(cb.r, cb.g, cb.b, cb.a);
  rlVertex2f(b.x, b.y);
  rlColor4ub(cc.r, cc.g, cc.b, cc.a);
  rlVertex2f(c.x, c.y);
  rlColor4ub(cd.r, cd.g, cd.b, cd.a);
  rlVertex2f(d.x, d.y);
  end_plain();
}

/* ------------------------------------------------------------------------
 * Shapes that antialias themselves even without MSAA (e.g. inside a render
 * texture): a line and a star, each one quad.
 *
 * le_gfx_line (above) is cheaper for long chains of segments: its butt ends
 * meet without overlapping. le_gfx_line_aa's ends are softened too, so where
 * two segments meet end to end the joint gets slightly lighter.
 * --------------------------------------------------------------------- */

/* A quad centred on c, half size (hx, hy) along the unit axis (ux, uy) and
 * its normal; uv runs from -su..su and -sv..sv across it. */
static void oriented_quad(Vector2 c, float ux, float uy, float hx, float hy,
                          float su, float sv, float z, Color col) {
  float ax = ux * hx, ay = uy * hx;  /* along  */
  float bx = -uy * hy, by = ux * hy; /* across */
  rlBegin(RL_QUADS);
  vert(c.x - ax - bx, c.y - ay - by, -su, -sv, z, col);
  vert(c.x - ax + bx, c.y - ay + by, -su, sv, z, col);
  vert(c.x + ax + bx, c.y + ay + by, su, sv, z, col);
  vert(c.x + ax - bx, c.y + ay - by, su, -sv, z, col);
  rlEnd();
}

void le_gfx_line_aa(Vector2 a, Vector2 b, float thick, Color c) {
  float dx = b.x - a.x, dy = b.y - a.y, len = sqrtf(dx * dx + dy * dy);
  if (len <= 0 || thick <= 0 || c.a == 0)
    return;
  float px = pixel_size();
  float hl = len * 0.5f, hw = thick * 0.5f; /* half length, half width */
  Vector2 mid = {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f};
  oriented_quad(mid, dx / len, dy / len, hl + px, hw + px, (hl + px) / hl,
                (hw + px) / hw, encode_param(KIND_RECT, 0), c);
}

/* Five-pointed star, first tip at 'rotation' degrees from straight up. */
void le_gfx_star(Vector2 c, float radius, float rotation, Color col) {
  if (radius <= 0 || col.a == 0)
    return;
  float m = radius + pixel_size(), s = m / radius;
  float a = rotation * DEG2RAD;
  /* the quad's own x axis is (cos a, sin a); uv.y points up, so it's flipped */
  float ux = cosf(a), uy = sinf(a);
  float z = encode_param(KIND_STAR, 0.45f); /* notches at 45% of the radius */
  float bx = -uy * m, by = ux * m, ax = ux * m, ay = uy * m;
  rlBegin(RL_QUADS);
  vert(c.x - ax - bx, c.y - ay - by, -s, s, z, col);
  vert(c.x - ax + bx, c.y - ay + by, -s, -s, z, col);
  vert(c.x + ax + bx, c.y + ay + by, s, -s, z, col);
  vert(c.x + ax - bx, c.y + ay - by, s, s, z, col);
  rlEnd();
}

/* ------------------------------------------------------------------------
 * Blending into a layer
 *
 * A HUD cached in a transparent render texture is drawn over the game
 * later ("composited"). For that to look exactly like drawing straight to
 * the screen, the texture has to hold PREMULTIPLIED colour (rgb * alpha)
 * and the right coverage in its alpha channel:
 *
 *     normal:    rgb = src.rgb*src.a + dst.rgb*(1 - src.a)
 *                a   = src.a         + dst.a  *(1 - src.a)
 *     additive:  rgb = src.rgb*src.a + dst.rgb     (glows: add light...)
 *                a   = dst.a                       (...but cover nothing)
 *
 * and the texture is then drawn with BLEND_ALPHA_PREMULTIPLY. Plain
 * BLEND_ALPHA would store alpha squared and the layer would look washed
 * out where it's see-through.
 * --------------------------------------------------------------------- */
static bool in_layer;

static void layer_blend(bool additive) {
  if (additive)
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE, RL_ZERO, RL_ONE,
                              RL_FUNC_ADD, RL_FUNC_ADD);
  else
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE,
                              RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
  BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}

void le_gfx_begin_layer(void) {
  in_layer = true;
  layer_blend(false);
}
void le_gfx_end_layer(void) {
  in_layer = false;
  EndBlendMode();
}

void le_gfx_begin_additive(void) {
  if (in_layer)
    layer_blend(true);
  else
    BeginBlendMode(BLEND_ADDITIVE);
}

void le_gfx_end_additive(void) {
  if (in_layer)
    layer_blend(false);
  else
    EndBlendMode();
}
