#ifndef RENDER_H
#define RENDER_H

#include "raylib.h"
#include "cube.h"

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800

typedef struct {
    Camera3D camera;
    Font font;
} RenderContext;

void render_init(RenderContext* ctx);
void render_cleanup(RenderContext* ctx);
void render_frame(RenderContext* ctx, GameState* state);
void render_cube(Cube* cube);
void render_boundary();
void render_ui(GameState* state, Font font);
void render_stats(GameState* state, Font font);
void render_controls(Font font);
Color get_cube_face_color(RedSideType red_type, int face_index);

#endif