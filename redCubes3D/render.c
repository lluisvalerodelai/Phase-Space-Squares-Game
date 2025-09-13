#include "render.h"
#include <stdio.h>

void render_init(RenderContext* ctx) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Red Cubes Collision Simulation");
    SetTargetFPS(60);
    
    ctx->camera.position = (Vector3){ 12.0f, 8.0f, 12.0f };
    ctx->camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    ctx->camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    ctx->camera.fovy = 45.0f;
    ctx->camera.projection = CAMERA_PERSPECTIVE;
    
    ctx->font = GetFontDefault();
}

void render_cleanup(RenderContext* ctx) {
    CloseWindow();
}

void render_frame(RenderContext* ctx, GameState* state) {
    BeginDrawing();
    ClearBackground(BLACK);
    
    BeginMode3D(ctx->camera);
    
    render_boundary();
    render_cube(&state->cube1);
    render_cube(&state->cube2);
    
    EndMode3D();
    
    render_ui(state, ctx->font);
    render_stats(state, ctx->font);
    render_controls(ctx->font);
    
    EndDrawing();
}

void render_cube(Cube* cube) {
    if (!cube->alive && cube->size <= MIN_SIZE) return;
    
    Vector3 pos = cube->position;
    float size = cube->size;
    
    DrawCube(pos, size, size, size, WHITE);
    DrawCubeWires(pos, size, size, size, BLACK);
    
    float half = size * 0.5f;
    
    if (cube->red_sides == RED_VERTICAL) {
        DrawCube((Vector3){pos.x - half, pos.y, pos.z}, 0.02f, size, size, RED);
        DrawCube((Vector3){pos.x + half, pos.y, pos.z}, 0.02f, size, size, RED);
    } else {
        DrawCube((Vector3){pos.x, pos.y, pos.z - half}, size, size, 0.02f, RED);
        DrawCube((Vector3){pos.x, pos.y, pos.z + half}, size, size, 0.02f, RED);
    }
}

void render_boundary() {
    float boundary = BOUNDARY_SIZE * 0.5f;
    DrawCubeWires((Vector3){0, 0, 0}, BOUNDARY_SIZE, BOUNDARY_SIZE, BOUNDARY_SIZE, WHITE);
    
    DrawLine3D((Vector3){-boundary, -boundary, -boundary}, (Vector3){boundary, -boundary, -boundary}, GRAY);
    DrawLine3D((Vector3){-boundary, -boundary, boundary}, (Vector3){boundary, -boundary, boundary}, GRAY);
    DrawLine3D((Vector3){-boundary, boundary, -boundary}, (Vector3){boundary, boundary, -boundary}, GRAY);
    DrawLine3D((Vector3){-boundary, boundary, boundary}, (Vector3){boundary, boundary, boundary}, GRAY);
    
    DrawLine3D((Vector3){-boundary, -boundary, -boundary}, (Vector3){-boundary, boundary, -boundary}, GRAY);
    DrawLine3D((Vector3){boundary, -boundary, -boundary}, (Vector3){boundary, boundary, -boundary}, GRAY);
    DrawLine3D((Vector3){-boundary, -boundary, boundary}, (Vector3){-boundary, boundary, boundary}, GRAY);
    DrawLine3D((Vector3){boundary, -boundary, boundary}, (Vector3){boundary, boundary, boundary}, GRAY);
    
    DrawLine3D((Vector3){-boundary, -boundary, -boundary}, (Vector3){-boundary, -boundary, boundary}, GRAY);
    DrawLine3D((Vector3){boundary, -boundary, -boundary}, (Vector3){boundary, -boundary, boundary}, GRAY);
    DrawLine3D((Vector3){-boundary, boundary, -boundary}, (Vector3){-boundary, boundary, boundary}, GRAY);
    DrawLine3D((Vector3){boundary, boundary, -boundary}, (Vector3){boundary, boundary, boundary}, GRAY);
}

void render_ui(GameState* state, Font font) {
    int y_offset = 10;
    
    Color cube1_color = state->cube1.alive ? GREEN : RED;
    Color cube2_color = state->cube2.alive ? GREEN : RED;
    
    DrawText(TextFormat("Cube 1 (Red Vertical): %d HP", state->cube1.health), 10, y_offset, 20, cube1_color);
    y_offset += 25;
    DrawText(TextFormat("Position: (%.1f, %.1f, %.1f)", 
             state->cube1.position.x, state->cube1.position.y, state->cube1.position.z), 
             20, y_offset, 16, LIGHTGRAY);
    y_offset += 20;
    DrawText(TextFormat("Velocity: (%.1f, %.1f, %.1f)", 
             state->cube1.velocity.x, state->cube1.velocity.y, state->cube1.velocity.z), 
             20, y_offset, 16, LIGHTGRAY);
    y_offset += 30;
    
    DrawText(TextFormat("Cube 2 (Red Horizontal): %d HP", state->cube2.health), 10, y_offset, 20, cube2_color);
    y_offset += 25;
    DrawText(TextFormat("Position: (%.1f, %.1f, %.1f)", 
             state->cube2.position.x, state->cube2.position.y, state->cube2.position.z), 
             20, y_offset, 16, LIGHTGRAY);
    y_offset += 20;
    DrawText(TextFormat("Velocity: (%.1f, %.1f, %.1f)", 
             state->cube2.velocity.x, state->cube2.velocity.y, state->cube2.velocity.z), 
             20, y_offset, 16, LIGHTGRAY);
}

void render_stats(GameState* state, Font font) {
    int x_offset = SCREEN_WIDTH - 250;
    int y_offset = 10;
    
    DrawText("SIMULATION STATS", x_offset, y_offset, 20, YELLOW);
    y_offset += 30;
    
    DrawText(TextFormat("Time: %.1fs", state->elapsed_time), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("Speed: %.1fx", state->simulation_speed), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("Collisions: %d", state->total_collisions), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("C1 Collisions: %d", state->cube1.collision_count), x_offset, y_offset, 16, WHITE);
    y_offset += 20;
    
    DrawText(TextFormat("C2 Collisions: %d", state->cube2.collision_count), x_offset, y_offset, 16, WHITE);
    y_offset += 30;
    
    if (state->paused) {
        DrawText("PAUSED", x_offset, y_offset, 20, YELLOW);
    } else if (state->game_over) {
        DrawText("GAME OVER", x_offset, y_offset, 20, RED);
        y_offset += 25;
        if (!state->cube1.alive && !state->cube2.alive) {
            DrawText("DRAW", x_offset, y_offset, 16, ORANGE);
        } else if (!state->cube1.alive) {
            DrawText("Cube 2 Wins!", x_offset, y_offset, 16, GREEN);
        } else {
            DrawText("Cube 1 Wins!", x_offset, y_offset, 16, GREEN);
        }
    }
}

void render_controls(Font font) {
    int y_offset = SCREEN_HEIGHT - 120;
    
    DrawText("CONTROLS:", 10, y_offset, 16, YELLOW);
    y_offset += 20;
    DrawText("SPACE - Pause/Resume", 10, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("R - Reset Simulation", 10, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("UP/DOWN - Adjust Speed", 10, y_offset, 14, WHITE);
    y_offset += 18;
    DrawText("1-5 - Load Scenarios", 10, y_offset, 14, WHITE);
}

Color get_cube_face_color(RedSideType red_type, int face_index) {
    if (red_type == RED_VERTICAL && (face_index == 0 || face_index == 1)) {
        return RED;
    }
    if (red_type == RED_HORIZONTAL && (face_index == 4 || face_index == 5)) {
        return RED;
    }
    return WHITE;
}