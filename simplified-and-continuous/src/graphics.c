#include "graphics.h"
#include "ui.h"
#include "analysis.h"
#include <stdio.h>

void init_graphics(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "1D Territorial Damage Oscillator");
    SetTargetFPS(60);
}

void cleanup_graphics(void) {
    CloseWindow();
}

float world_to_screen_x(double world_x, const RenderParams* render) {
    return render->line_start_x + (float)(world_x * render->pixels_per_unit);
}

RenderParams calculate_render_params(double world_length) {
    RenderParams render;
    render.line_start_x = LINE_MARGIN;
    render.line_end_x = SCREEN_WIDTH - LINE_MARGIN;
    render.line_length_pixels = render.line_end_x - render.line_start_x;
    render.pixels_per_unit = render.line_length_pixels / (float)world_length;
    return render;
}

void draw_background(void) {
    ClearBackground(RAYWHITE);
}

void draw_territories(const RenderParams* render) {
    float midpoint = render->line_start_x + render->line_length_pixels / 2.0f;

    // V territory (left) - light blue
    DrawRectangle((int)render->line_start_x, LINE_Y - 50,
                  (int)(render->line_length_pixels / 2.0f), 100,
                  (Color){173, 216, 230, 100});

    // H territory (right) - light red
    DrawRectangle((int)midpoint, LINE_Y - 50,
                  (int)(render->line_length_pixels / 2.0f), 100,
                  (Color){255, 182, 193, 100});

    // Territory boundary
    DrawLine((int)midpoint, LINE_Y - 60, (int)midpoint, LINE_Y + 60, BLACK);

    // Main line
    DrawLine((int)render->line_start_x, LINE_Y, (int)render->line_end_x, LINE_Y, BLACK);

    // Territory labels
    DrawText("V Territory", (int)render->line_start_x + 10, LINE_Y - 80, 20, BLUE);
    DrawText("H Territory", (int)midpoint + 10, LINE_Y - 80, 20, RED);
}

void draw_particle(const Particle* p, Color color, const RenderParams* render) {
    float screen_x = world_to_screen_x(p->x, render);
    float radius_pixels = (float)(p->radius * render->pixels_per_unit);

    // Set minimum visual radius for visibility, while keeping interaction radius accurate
    float min_visual_radius = 8.0f; // Minimum 8 pixels radius for visibility
    float visual_radius = fmaxf(radius_pixels, min_visual_radius);

    // Draw particle as a circle with minimum visual size
    DrawCircle((int)screen_x, LINE_Y, visual_radius, color);

    // Draw a smaller inner circle showing the actual interaction radius if different
    if (visual_radius > radius_pixels + 1.0f) {
        DrawCircleLines((int)screen_x, LINE_Y, radius_pixels, color);
    }

    // Draw velocity vector (scaled for visibility)
    float vel_scale = 20.0f;
    float vel_end_x = screen_x + (float)(p->v * vel_scale);
    DrawLine((int)screen_x, LINE_Y, (int)vel_end_x, LINE_Y, color);

    // Draw an arrow head
    if (p->v != 0) {
        float arrow_size = 5.0f;
        float sign = (p->v > 0) ? 1.0f : -1.0f;
        DrawLine((int)vel_end_x, LINE_Y,
                 (int)(vel_end_x - sign * arrow_size), LINE_Y - 3, color);
        DrawLine((int)vel_end_x, LINE_Y,
                 (int)(vel_end_x - sign * arrow_size), LINE_Y + 3, color);
    }
}

void draw_health_bars(const GameState* state) {
    int bar_width = 200;
    int bar_height = 20;
    int bar_y = 50;

    // Particle H health bar (top right)
    int h_bar_x = SCREEN_WIDTH - bar_width - 20;
    float h_health_ratio = (float)(state->H.hp / state->params.hp_max);

    DrawRectangle(h_bar_x, bar_y, bar_width, bar_height, LIGHTGRAY);
    DrawRectangle(h_bar_x, bar_y, (int)(bar_width * h_health_ratio), bar_height, RED);
    DrawRectangleLines(h_bar_x, bar_y, bar_width, bar_height, BLACK);

    char h_text[64];
    sprintf(h_text, "H: %.1f%%", (state->H.hp / state->params.hp_max) * 100.0);
    DrawText(h_text, h_bar_x, bar_y - 25, 16, RED);

    // Particle V health bar (top left)
    int v_bar_x = 20;
    float v_health_ratio = (float)(state->V.hp / state->params.hp_max);

    DrawRectangle(v_bar_x, bar_y, bar_width, bar_height, LIGHTGRAY);
    DrawRectangle(v_bar_x, bar_y, (int)(bar_width * v_health_ratio), bar_height, BLUE);
    DrawRectangleLines(v_bar_x, bar_y, bar_width, bar_height, BLACK);

    char v_text[64];
    sprintf(v_text, "V: %.1f%%", (state->V.hp / state->params.hp_max) * 100.0);
    DrawText(v_text, v_bar_x, bar_y - 25, 16, BLUE);
}

void draw_info_panel(const GameState* state, float speed_multiplier) {
    int panel_x = 20;
    int panel_y = 100;
    int line_height = 20;

    char info[256];

    // Time
    sprintf(info, "Time: %.2f", state->time);
    DrawText(info, panel_x, panel_y, 16, BLACK);

    // Positions
    sprintf(info, "H pos: %.3f, V pos: %.3f", state->H.x, state->V.x);
    DrawText(info, panel_x, panel_y + line_height, 16, BLACK);

    // Velocities
    sprintf(info, "H vel: %.3f, V vel: %.3f", state->H.v, state->V.v);
    DrawText(info, panel_x, panel_y + 2 * line_height, 16, BLACK);

    // Radii
    sprintf(info, "H radius: %.3f, V radius: %.3f", state->H.radius, state->V.radius);
    DrawText(info, panel_x, panel_y + 3 * line_height, 16, BLACK);

    // Speed multiplier
    sprintf(info, "Speed: %.1fx", speed_multiplier);
    DrawText(info, panel_x, panel_y + 4 * line_height, 16, DARKGREEN);

    // Game state
    if (state->game_over) {
        if (state->winner == 1) {
            DrawText("GAME OVER - H WINS!", panel_x, panel_y + 5 * line_height, 20, RED);
        } else if (state->winner == 2) {
            DrawText("GAME OVER - V WINS!", panel_x, panel_y + 5 * line_height, 20, BLUE);
        }
    } else if (!state->running) {
        DrawText("PAUSED", panel_x, panel_y + 5 * line_height, 20, ORANGE);
    }

    // Interaction status
    if (particles_interacting(&state->H, &state->V)) {
        bool in_h_territory = collision_in_h_territory(&state->H, &state->V, state->params.L);
        if (in_h_territory) {
            DrawText("COLLISION IN H TERRITORY - H DEALS DAMAGE!",
                     panel_x, panel_y + 6 * line_height, 16, RED);
        } else {
            DrawText("COLLISION IN V TERRITORY - V DEALS DAMAGE!",
                     panel_x, panel_y + 6 * line_height, 16, BLUE);
        }
    }
}

void draw_controls_help(void) {
    int help_x = SCREEN_WIDTH - 320;
    int help_y = SCREEN_HEIGHT - 240;
    int line_height = 18;

    DrawText("Controls:", help_x, help_y, 16, BLACK);
    DrawText("SPACE - Pause/Resume", help_x, help_y + line_height, 13, DARKGRAY);
    DrawText("R - Reset simulation", help_x, help_y + 2 * line_height, 13, DARKGRAY);
    DrawText("TAB - Switch UI mode", help_x, help_y + 3 * line_height, 13, DARKGRAY);
    DrawText("G - Toggle HP Graph", help_x, help_y + 4 * line_height, 13, DARKGRAY);
    DrawText("F1 - Record trajectory", help_x, help_y + 5 * line_height, 13, DARKGRAY);
    DrawText("F2 - Export report", help_x, help_y + 6 * line_height, 13, DARKGRAY);
    DrawText("F5/F6/F7 - Presets", help_x, help_y + 7 * line_height, 13, DARKGRAY);
    DrawText("Use sliders to adjust params", help_x, help_y + 8 * line_height, 13, DARKBLUE);
    DrawText("ESC - Exit", help_x, help_y + 10 * line_height, 14, DARKGRAY);
}

void render_frame(const GameState* state, float speed_multiplier) {
    BeginDrawing();

    draw_background();

    RenderParams render = calculate_render_params(state->params.L);

    draw_territories(&render);
    draw_particle(&state->H, RED, &render);
    draw_particle(&state->V, BLUE, &render);
    draw_health_bars(state);
    draw_info_panel(state, speed_multiplier);
    draw_controls_help();

    EndDrawing();
}
