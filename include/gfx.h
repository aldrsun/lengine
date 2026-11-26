#ifndef LE_GFX_H
#define LE_GFX_H

#include <raylib.h>

void le_gfx_init(void);
void le_gfx_shutdown(void);
void le_gfx_begin_frame(void);
void le_gfx_end_frame(void);

Color le_gfx_mix(Color a, Color b, float t);
Color le_gfx_fade(Color c, float alpha);

void le_gfx_round_rect(Rectangle r, float radius, Color top, Color bottom);
void le_gfx_round_rect_lines(Rectangle r, float radius, float thick, Color c);
void le_gfx_shadow(Rectangle r, float radius, float blur, Color c);

void le_gfx_circle(Vector2 centre, float radius, Color c);
void le_gfx_ellipse(Vector2 centre, float radius_x, float radius_y, Color c);
void le_gfx_ring(Vector2 centre, float inner_radius, float outer_radius,
                 Color c);
void le_gfx_glow(Vector2 centre, float radius, Color inner);

void le_gfx_star(Vector2 centre, float radius, float rotation, Color c);

void le_gfx_line_aa(Vector2 a, Vector2 b, float thick, Color c);
void le_gfx_line(Vector2 a, Vector2 b, float thick, Color c);
void le_gfx_quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color ca, Color cb,
                 Color cc, Color cd);

void le_gfx_begin_additive(void);
void le_gfx_end_additive(void);

void le_gfx_begin_layer(void);
void le_gfx_end_layer(void);

#endif // LE_GFX_H
