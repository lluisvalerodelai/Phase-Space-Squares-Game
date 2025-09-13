#include "oscillator.h"
#include "graphics.h"
#include "analysis.h"
#include "ui.h"
#include "app.h"
#include "raylib.h"
#include <stdio.h>
#include <time.h>


int main(void) {
    printf("Starting 1D Territorial Damage Oscillator\n");
    printf("========================================\n");

    // Initialize graphics
    init_graphics();

    // Initialize game state
    GameState game_state;
    init_game_state(&game_state);

    // Initialize app state
    AppState app_state;
    init_app_state(&app_state, &game_state);

    // Initialize trajectory recorder
    TrajectoryRecorder recorder;
    init_trajectory_recorder(&recorder, 10); // Sample every 10 steps

    // Initialize statistics
    SimulationStats stats;
    init_simulation_stats(&stats);

    printf("Initial conditions:\n");
    printf("  H: pos=%.3f, vel=%.3f, hp=%.1f\n",
           game_state.H.x, game_state.H.v, game_state.H.hp);
    printf("  V: pos=%.3f, vel=%.3f, hp=%.1f\n",
           game_state.V.x, game_state.V.v, game_state.V.hp);
    printf("  Parameters: L=%.1f, k_wall=%.1f, k_int=%.1f, dt=%.4f\n",
           game_state.params.L, game_state.params.k_wall,
           game_state.params.k_int, game_state.params.dt);

    // Main game loop
    while (!WindowShouldClose()) {
        handle_input(&game_state, &app_state, &recorder, &stats);
        update_app_state(&app_state, 1.0/60.0);

        // Update simulation multiple times per frame based on speed multiplier
        // Base steps per frame for real-time simulation (60 FPS * dt should be ~real time)
        int base_steps = (int)(1.0 / (60.0 * game_state.params.dt));  // ~17 steps for dt=0.001
        int steps_per_frame = (int)(base_steps * app_state.speed_multiplier);
        if (steps_per_frame < 1) steps_per_frame = 1;
        if (steps_per_frame > 10000) steps_per_frame = 10000; // Prevent excessive computation

        for (int i = 0; i < steps_per_frame; i++) {
            step_simulation(&game_state);
            update_simulation_stats(&stats, &game_state);
            record_point(&recorder, &game_state);
            record_hp_point(&app_state.hp_graph, &game_state);
            if (game_state.game_over) break;
        }

        // Render frame
        render_app_frame(&game_state, &app_state, &stats);

        // Print game over message once
        static bool game_over_printed = false;
        if (game_state.game_over && !game_over_printed) {
            printf("\n=== GAME OVER ===\n");
            printf("Winner: %s\n", (game_state.winner == 1) ? "H" : "V");
            printf("Final time: %.2f\n", game_state.time);
            printf("Final H: pos=%.3f, vel=%.3f, hp=%.1f\n",
                   game_state.H.x, game_state.H.v, game_state.H.hp);
            printf("Final V: pos=%.3f, vel=%.3f, hp=%.1f\n",
                   game_state.V.x, game_state.V.v, game_state.V.hp);
            game_over_printed = true;
        }

        // Reset the flag when game is reset
        if (!game_state.game_over) {
            game_over_printed = false;
        }
    }

    // Cleanup
    cleanup_trajectory_recorder(&recorder);
    cleanup_graphics();
    printf("Program terminated\n");
    return 0;
}