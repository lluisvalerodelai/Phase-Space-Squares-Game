#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "oscillator.h"
#include "raylib.h"

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800
#define LINE_Y 400
#define LINE_MARGIN 100
#define PARTICLE_HEIGHT 30

typedef struct {
    float line_start_x;
    float line_end_x;
    float line_length_pixels;
    float pixels_per_unit;
} RenderParams;

// Initialization and cleanup
void init_graphics(void);
void cleanup_graphics(void);

// Coordinate conversion
float world_to_screen_x(double world_x, const RenderParams* render);
RenderParams calculate_render_params(double world_length);

// Drawing functions
void draw_background(void);
void draw_territories(const RenderParams* render);
void draw_particle(const Particle* p, Color color, const RenderParams* render);
void draw_health_bars(const GameState* state);
void draw_info_panel(const GameState* state, float speed_multiplier);
void draw_controls_help(void);

// Main render function
void render_frame(const GameState* state, float speed_multiplier);

#endif // GRAPHICS_H