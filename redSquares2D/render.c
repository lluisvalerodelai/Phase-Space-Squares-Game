#include "render.h"
#include <stdio.h>

void render_init(RenderContext* ctx) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Red Squares 2D Collision Simulation");
    SetTargetFPS(60);
    
    ctx->font = GetFontDefault();
}

void render_cleanup(RenderContext* ctx) {
    CloseWindow();
}

void render_frame(RenderContext* ctx, GameState* state) {
    BeginDrawing();
    ClearBackground(BLACK);
    
    // Render game area
    render_boundary(state);
    render_square(&state->square1);
    render_square(&state->square2);
    
    // Render UI
    render_ui(state, ctx->font);
    render_stats(state, ctx->font);
    render_controls(state, ctx->font);
    
    EndDrawing();
}

void render_square(Square* square) {
    if (!square->alive && square->size <= MIN_SIZE) return;
    
    float half_size = square->size * 0.5f;
    Rectangle rect = {
        square->position.x - half_size,
        square->position.y - half_size,
        square->size,
        square->size
    };
    
    // Draw main square body
    DrawRectangleRec(rect, LIGHTGRAY);
    DrawRectangleLinesEx(rect, 2.0f, WHITE);
    
    // Draw red sides based on type
    if (square->red_sides == RED_VERTICAL) {
        // Left side (red)
        DrawRectangle(rect.x, rect.y, 4, rect.height, RED);
        // Right side (red)
        DrawRectangle(rect.x + rect.width - 4, rect.y, 4, rect.height, RED);
    } else { // RED_HORIZONTAL
        // Top side (red)
        DrawRectangle(rect.x, rect.y, rect.width, 4, RED);
        // Bottom side (red)
        DrawRectangle(rect.x, rect.y + rect.height - 4, rect.width, 4, RED);
    }
    
    // Draw health indicator in center
    char health_text[8];
    snprintf(health_text, sizeof(health_text), "%d", square->health);
    Vector2 text_size = MeasureTextEx(GetFontDefault(), health_text, 12, 1);
    DrawText(health_text, 
             square->position.x - text_size.x * 0.5f,
             square->position.y - text_size.y * 0.5f,
             12, DARKGRAY);
}

void render_boundary(GameState* state) {
    float width = state->boundary_width;
    float height = state->boundary_height;
    
    // Draw game boundary
    DrawRectangleLinesEx((Rectangle){0, 0, width, height}, 3.0f, WHITE);
    
    // Add some visual flair - corner marks
    float corner_size = 20.0f;
    DrawRectangle(0, 0, corner_size, corner_size, DARKGRAY);
    DrawRectangle(width - corner_size, 0, corner_size, corner_size, DARKGRAY);
    DrawRectangle(0, height - corner_size, corner_size, corner_size, DARKGRAY);
    DrawRectangle(width - corner_size, height - corner_size, corner_size, corner_size, DARKGRAY);
}

void render_ui(GameState* state, Font font) {
    int x_offset = state->boundary_width + 20;
    int y_offset = 20;
    
    Color square1_color = state->square1.alive ? GREEN : RED;
    Color square2_color = state->square2.alive ? GREEN : RED;
    
    DrawText("SQUARE STATUS", x_offset, y_offset, 18, YELLOW);
    y_offset += 30;
    
    DrawText(TextFormat("Square 1 (Red Vertical): %d HP", state->square1.health), 
             x_offset, y_offset, 16, square1_color);
    y_offset += 20;
    DrawText(TextFormat("Pos: (%.0f, %.0f)", 
             state->square1.position.x, state->square1.position.y), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
    y_offset += 18;
    DrawText(TextFormat("Vel: (%.0f, %.0f)", 
             state->square1.velocity.x, state->square1.velocity.y), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
    y_offset += 18;
    DrawText(TextFormat("Size: %.1f", state->square1.size), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
    y_offset += 30;
    
    DrawText(TextFormat("Square 2 (Red Horizontal): %d HP", state->square2.health), 
             x_offset, y_offset, 16, square2_color);
    y_offset += 20;
    DrawText(TextFormat("Pos: (%.0f, %.0f)", 
             state->square2.position.x, state->square2.position.y), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
    y_offset += 18;
    DrawText(TextFormat("Vel: (%.0f, %.0f)", 
             state->square2.velocity.x, state->square2.velocity.y), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
    y_offset += 18;
    DrawText(TextFormat("Size: %.1f", state->square2.size), 
             x_offset + 10, y_offset, 14, LIGHTGRAY);
}

void render_stats(GameState* state, Font font) {
    int x_offset = state->boundary_width + 20;
    int y_offset = 280;
    
    DrawText("SIMULATION STATS", x_offset, y_offset, 18, YELLOW);
    y_offset += 30;
    
    DrawText(TextFormat("Time: %.1fs", state->elapsed_time), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("Speed: %.1fx", state->simulation_speed), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("Boundary: %.0fx%.0f", state->boundary_width, state->boundary_height), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("Total Collisions: %d", state->total_collisions), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("S1 Collisions: %d", state->square1.collision_count), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("S2 Collisions: %d", state->square2.collision_count), x_offset, y_offset, 16, WHITE);
    y_offset += 30;
    
    if (state->paused) {
        DrawText("PAUSED", x_offset, y_offset, 20, YELLOW);
    } else if (state->game_over) {
        DrawText("GAME OVER", x_offset, y_offset, 20, RED);
        y_offset += 25;
        if (!state->square1.alive && !state->square2.alive) {
            DrawText("DRAW!", x_offset, y_offset, 16, ORANGE);
        } else if (!state->square1.alive) {
            DrawText("Square 2 Wins!", x_offset, y_offset, 16, GREEN);
        } else {
            DrawText("Square 1 Wins!", x_offset, y_offset, 16, GREEN);
        }
    }
}

void render_controls(GameState* state, Font font) {
    int y_offset = SCREEN_HEIGHT - 160;
    int x_offset = state->boundary_width + 20;
    
    DrawText("CONTROLS:", x_offset, y_offset, 16, YELLOW);
    y_offset += 22;
    DrawText("SPACE - Pause/Resume", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("R - Reset Simulation", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("UP/DOWN - Speed", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("LEFT/RIGHT - Width", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("W/S - Height", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("1-6 - Scenarios", x_offset, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("Ctrl+S - Study Mode", x_offset, y_offset, 14, WHITE);
}
