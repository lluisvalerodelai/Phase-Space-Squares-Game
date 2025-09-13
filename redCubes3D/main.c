#include "raylib.h"
#include "cube.h"
#include "render.h"
#include "simulation.h"
#include <stdio.h>

int main(void) {
    RenderContext render_ctx;
    GameState game_state;
    
    render_init(&render_ctx);
    game_state_init(&game_state);
    simulation_load_scenarios();
    
    printf("Red Cubes Collision Simulation Started\n");
    printf("Controls:\n");
    printf("  SPACE - Pause/Resume\n");
    printf("  R - Reset simulation\n");
    printf("  UP/DOWN - Adjust simulation speed\n");
    printf("  1-5 - Load different starting scenarios\n");
    printf("  ESC - Exit\n\n");
    
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        if (IsKeyPressed(KEY_SPACE)) {
            game_state.paused = !game_state.paused;
            printf("Simulation %s\n", game_state.paused ? "paused" : "resumed");
        }
        
        if (IsKeyPressed(KEY_R)) {
            game_state_reset(&game_state);
            printf("Simulation reset\n");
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
        
        for (int i = 1; i <= 5; i++) {
            if (IsKeyPressed(KEY_ONE + i - 1)) {
                if (i <= simulation_get_scenario_count()) {
                    simulation_apply_scenario(&game_state, i - 1);
                    StartingScenario* scenario = simulation_get_scenario(i - 1);
                    printf("Loaded scenario %d: %s\n", i, scenario->name);
                } else {
                    printf("Scenario %d not available\n", i);
                }
            }
        }
        
        if (IsKeyPressed(KEY_S) && IsKeyDown(KEY_LEFT_CONTROL)) {
            StudyResults results;
            printf("Running study on current scenario (100 runs)...\n");
            simulation_run_study(0, 100, &results);
            printf("Study completed:\n");
            printf("  Total runs: %d\n", results.total_runs);
            printf("  Cube 1 wins: %d (%.1f%%)\n", results.cube1_wins, 
                   (float)results.cube1_wins / results.total_runs * 100);
            printf("  Cube 2 wins: %d (%.1f%%)\n", results.cube2_wins,
                   (float)results.cube2_wins / results.total_runs * 100);
            printf("  Draws: %d (%.1f%%)\n", results.draws,
                   (float)results.draws / results.total_runs * 100);
            printf("  Avg simulation time: %.2fs\n", results.avg_simulation_time);
            printf("  Avg collisions: %.1f\n", results.avg_collisions);
        }
        
        game_state_update(&game_state, dt);
        render_frame(&render_ctx, &game_state);
    }
    
    render_cleanup(&render_ctx);
    printf("Simulation ended\n");
    
    return 0;
}