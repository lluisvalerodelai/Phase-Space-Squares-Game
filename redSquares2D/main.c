#include "raylib.h"
#include "square.h"
#include "render.h"
#include "simulation.h"
#include <stdio.h>
#include <time.h>

int main(void) {
    RenderContext render_ctx;
    GameState game_state;
    
    render_init(&render_ctx);
    game_state_init(&game_state);
    simulation_load_scenarios();
    
    printf("Red Squares 2D Collision Simulation Started\n");
    printf("Recreating the Reddit DVD screensaver animation!\n\n");
    printf("Controls:\n");
    printf("  SPACE - Pause/Resume\n");
    printf("  R - Reset simulation\n");
    printf("  UP/DOWN - Adjust simulation speed (0.25x - 5.0x)\n");
    printf("  LEFT/RIGHT - Adjust boundary width (200-1400)\n");
    printf("  W/S - Adjust boundary height (200-1000)\n");
    printf("  1-6 - Load different starting scenarios\n");
    printf("  Ctrl+S - Run statistical study (100 iterations)\n");
    printf("  ESC - Exit\n\n");
    
    printf("Square 1: Red vertical sides (left/right edges deal damage)\n");
    printf("Square 2: Red horizontal sides (top/bottom edges deal damage)\n\n");
    
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        // Input handling
        if (IsKeyPressed(KEY_SPACE)) {
            game_state.paused = !game_state.paused;
            printf("Simulation %s\n", game_state.paused ? "paused" : "resumed");
        }
        
        if (IsKeyPressed(KEY_R)) {
            game_state_reset(&game_state);
            printf("Simulation reset to default scenario\n");
        }
        
        if (IsKeyPressed(KEY_UP)) {
            game_state.simulation_speed += 0.25f;
            if (game_state.simulation_speed > 5.0f) game_state.simulation_speed = 5.0f;
            printf("Simulation speed: %.2fx\n", game_state.simulation_speed);
        }
        
        if (IsKeyPressed(KEY_DOWN)) {
            game_state.simulation_speed -= 0.25f;
            if (game_state.simulation_speed < 0.25f) game_state.simulation_speed = 0.25f;
            printf("Simulation speed: %.2fx\n", game_state.simulation_speed);
        }
        
        // Boundary size controls
        if (IsKeyPressed(KEY_LEFT)) {
            game_state.boundary_width -= 50.0f;
            if (game_state.boundary_width < MIN_BOUNDARY_WIDTH) game_state.boundary_width = MIN_BOUNDARY_WIDTH;
            printf("Boundary width: %.0f\n", game_state.boundary_width);
        }
        
        if (IsKeyPressed(KEY_RIGHT)) {
            game_state.boundary_width += 50.0f;
            if (game_state.boundary_width > MAX_BOUNDARY_WIDTH) game_state.boundary_width = MAX_BOUNDARY_WIDTH;
            printf("Boundary width: %.0f\n", game_state.boundary_width);
        }
        
        if (IsKeyPressed(KEY_W)) {
            game_state.boundary_height -= 50.0f;
            if (game_state.boundary_height < MIN_BOUNDARY_HEIGHT) game_state.boundary_height = MIN_BOUNDARY_HEIGHT;
            printf("Boundary height: %.0f\n", game_state.boundary_height);
        }
        
        if (IsKeyPressed(KEY_S) && !IsKeyDown(KEY_LEFT_CONTROL)) {
            game_state.boundary_height += 50.0f;
            if (game_state.boundary_height > MAX_BOUNDARY_HEIGHT) game_state.boundary_height = MAX_BOUNDARY_HEIGHT;
            printf("Boundary height: %.0f\n", game_state.boundary_height);
        }
        
        // Scenario selection
        for (int i = 1; i <= 6; i++) {
            if (IsKeyPressed(KEY_ONE + i - 1)) {
                if (i <= simulation_get_scenario_count()) {
                    simulation_apply_scenario(&game_state, i - 1);
                    StartingScenario* scenario = simulation_get_scenario(i - 1);
                    printf("Loaded scenario %d: %s\n", i, scenario->name);
                    printf("  Square 1: pos(%.0f,%.0f) vel(%.0f,%.0f)\n", 
                           scenario->square1_pos.x, scenario->square1_pos.y,
                           scenario->square1_vel.x, scenario->square1_vel.y);
                    printf("  Square 2: pos(%.0f,%.0f) vel(%.0f,%.0f)\n",
                           scenario->square2_pos.x, scenario->square2_pos.y,
                           scenario->square2_vel.x, scenario->square2_vel.y);
                } else {
                    printf("Scenario %d not available (max: %d)\n", i, simulation_get_scenario_count());
                }
            }
        }
        
        // Statistical study
        if (IsKeyPressed(KEY_S) && IsKeyDown(KEY_LEFT_CONTROL)) {
            StudyResults results;
            printf("\n--- STARTING STATISTICAL STUDY ---\n");
            simulation_run_study(0, 100, &results); // Use first scenario for study
            
            printf("\n=== STUDY RESULTS ===\n");
            printf("Total runs: %d\n", results.total_runs);
            printf("Square 1 (Red Vertical) wins: %d (%.1f%%)\n", results.square1_wins, 
                   (float)results.square1_wins / results.total_runs * 100);
            printf("Square 2 (Red Horizontal) wins: %d (%.1f%%)\n", results.square2_wins,
                   (float)results.square2_wins / results.total_runs * 100);
            printf("Draws: %d (%.1f%%)\n", results.draws,
                   (float)results.draws / results.total_runs * 100);
            printf("Average simulation time: %.2fs\n", results.avg_simulation_time);
            printf("Average collisions per simulation: %.1f\n", results.avg_collisions);
            printf("===================\n\n");
            
            // Save results to file
            char filename[64];
            time_t now = time(NULL);
            struct tm* t = localtime(&now);
            snprintf(filename, sizeof(filename), "study_results_%04d%02d%02d_%02d%02d%02d.txt",
                     t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                     t->tm_hour, t->tm_min, t->tm_sec);
            simulation_save_results(&results, filename);
        }
        
        // Update game state
        game_state_update(&game_state, dt);
        
        // Render frame
        render_frame(&render_ctx, &game_state);
    }
    
    render_cleanup(&render_ctx);
    printf("Red Squares 2D simulation ended\n");
    
    return 0;
}
