#ifndef RENDER_H
#define RENDER_H

#include "raylib.h"
#include "square.h"

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700

typedef struct {
    Font font;
} RenderContext;

void render_init(RenderContext* ctx);
void render_cleanup(RenderContext* ctx);
void render_frame(RenderContext* ctx, GameState* state);
void render_square(Square* square);
void render_boundary(GameState* state);
void render_ui(GameState* state, Font font);
void render_stats(GameState* state, Font font);
void render_controls(GameState* state, Font font);

#endif