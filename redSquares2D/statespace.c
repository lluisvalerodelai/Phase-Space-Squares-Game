#include "statespace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

StateSpace* statespace_create(int width, int height, float pixel_size,
                             Vector2 fixed_pos, Vector2 fixed_vel, Vector2 variable_vel,
                             float target_speed, float boundary_width, float boundary_height) {
    StateSpace* space = malloc(sizeof(StateSpace));
    if (!space) return NULL;

    space->width = width;
    space->height = height;
    space->pixel_size = pixel_size;
    space->fixed_pos = fixed_pos;
    space->target_speed = target_speed;
    space->boundary_width = boundary_width;
    space->boundary_height = boundary_height;
    // Set minimum separation based on square size - just barely non-overlapping
    float square_size = square_get_size_from_health(MAX_HEALTH, boundary_width, boundary_height);
    space->min_separation = square_size * 1.01f;  // Just 1% gap to avoid overlap
    space->completed_simulations = 0;
    space->total_simulations = width * height;

    // Normalize velocities to target speed
    space->fixed_vel = fixed_vel;
    space->variable_vel = variable_vel;
    statespace_normalize_velocity(&space->fixed_vel, target_speed);
    statespace_normalize_velocity(&space->variable_vel, target_speed);

    // Allocate results grid
    space->results = calloc(width * height, sizeof(SimulationResult));
    if (!space->results) {
        free(space);
        return NULL;
    }

    printf("Created state space: %dx%d grid, %.1f pixel size\n", width, height, pixel_size);
    printf("Fixed position: (%.1f, %.1f), speed: %.1f\n",
           fixed_pos.x, fixed_pos.y, target_speed);
    printf("Boundary: %.1fx%.1f, no timeout (run to completion)\n",
           boundary_width, boundary_height);

    return space;
}

void statespace_destroy(StateSpace* space) {
    if (space) {
        free(space->results);
        free(space);
    }
}

void statespace_run_analysis(StateSpace* space, void (*progress_callback)(int completed, int total)) {
    if (!space) return;

    printf("Starting state space analysis...\n");
    space->completed_simulations = 0;

    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            Vector2 variable_pos = statespace_grid_to_world(space, x, y);

            // Run single simulation
            SimulationResult result = statespace_run_single_simulation(space, variable_pos);

            // Store result
            int index = y * space->width + x;
            space->results[index] = result;
            space->completed_simulations++;

            // Progress callback - show every simulation for small grids
            if (progress_callback && (space->completed_simulations % (space->total_simulations < 50 ? 1 : 100) == 0 ||
                                    space->completed_simulations == space->total_simulations)) {
                progress_callback(space->completed_simulations, space->total_simulations);
            }
        }
    }

    printf("Analysis completed!\n");
    statespace_print_statistics(space);
}

SimulationResult statespace_run_single_simulation(StateSpace* space, Vector2 variable_pos) {
    SimulationResult result = {0};
    result.position = variable_pos;

    // Check if position is valid (not too close to fixed square)
    if (!statespace_is_valid_position(space, variable_pos)) {
        result.valid = false;
        result.winner = 0;
        return result;
    }

    result.valid = true;

    // Create temporary game state for simulation
    GameState temp_state;
    temp_state.boundary_width = space->boundary_width;
    temp_state.boundary_height = space->boundary_height;
    temp_state.target_speed = space->target_speed;
    temp_state.constant_speed_mode = true;
    temp_state.paused = false;
    temp_state.game_over = false;
    temp_state.simulation_speed = 1.0f;
    temp_state.total_collisions = 0;
    temp_state.elapsed_time = 0.0f;

    // Initialize squares
    square_init(&temp_state.square1, space->fixed_pos, space->fixed_vel, RED_VERTICAL, space->boundary_width, space->boundary_height);
    square_init(&temp_state.square2, variable_pos, space->variable_vel, RED_HORIZONTAL, space->boundary_width, space->boundary_height);

    // Enforce constant speed from the start
    square_enforce_constant_speed(&temp_state.square1, space->target_speed);
    square_enforce_constant_speed(&temp_state.square2, space->target_speed);

    // Run simulation until completion (one square dies) with safety limit
    float dt = 1.0f / 120.0f;  // High precision timestep
    int max_iterations = 600000;  // 5000 seconds max at 120fps
    int iteration_count = 0;

    while (!temp_state.game_over && iteration_count < max_iterations) {
        game_state_update(&temp_state, dt);
        iteration_count++;
    }

    // If we hit the safety limit, treat as a draw
    if (iteration_count >= max_iterations) {
        result.winner = 0;  // Draw due to safety timeout
        result.duration = temp_state.elapsed_time;
        result.collisions = temp_state.total_collisions;
        return result;
    }

    // Determine winner (simulation always runs to completion)
    result.duration = temp_state.elapsed_time;
    result.collisions = temp_state.total_collisions;

    if (!temp_state.square1.alive && !temp_state.square2.alive) {
        result.winner = 0;  // Draw (both died simultaneously)
    } else if (!temp_state.square1.alive) {
        result.winner = 2;  // Square 2 wins
    } else if (!temp_state.square2.alive) {
        result.winner = 1;  // Square 1 wins
    } else {
        // This should not happen since game_over means someone died
        result.winner = 0;  // Fallback to draw
    }

    return result;
}

SimulationResult* statespace_get_result(StateSpace* space, int x, int y) {
    if (!space || x < 0 || x >= space->width || y < 0 || y >= space->height) {
        return NULL;
    }
    return &space->results[y * space->width + x];
}

bool statespace_is_valid_position(StateSpace* space, Vector2 pos) {
    // Check boundary constraints using new dynamic square size
    float square_size = square_get_size_from_health(MAX_HEALTH, space->boundary_width, space->boundary_height);
    float half_square = square_size * 0.5f;
    if (pos.x - half_square < 0 || pos.x + half_square > space->boundary_width ||
        pos.y - half_square < 0 || pos.y + half_square > space->boundary_height) {
        return false;
    }

    // Check minimum separation from fixed square (optimized: use squared distance)
    float dx = pos.x - space->fixed_pos.x;
    float dy = pos.y - space->fixed_pos.y;
    float distance_squared = dx * dx + dy * dy;
    float min_sep_squared = space->min_separation * space->min_separation;

    return distance_squared >= min_sep_squared;
}

Vector2 statespace_grid_to_world(StateSpace* space, int x, int y) {
    return (Vector2){
        x * space->pixel_size + space->pixel_size * 0.5f,
        y * space->pixel_size + space->pixel_size * 0.5f
    };
}

void statespace_normalize_velocity(Vector2* vel, float target_speed) {
    float mag_squared = vel->x * vel->x + vel->y * vel->y;
    if (mag_squared > 0.0001f) {
        // Use fast inverse square root for normalization
        union { float x; int i; } u;
        u.x = mag_squared;
        u.i = 0x5f3759df - (u.i >> 1);
        float inv_mag = u.x * (1.5f - 0.5f * mag_squared * u.x * u.x);

        vel->x = vel->x * inv_mag * target_speed;
        vel->y = vel->y * inv_mag * target_speed;
    } else {
        // Default to rightward movement if zero velocity
        vel->x = target_speed;
        vel->y = 0.0f;
    }
}

float statespace_get_progress_percent(StateSpace* space) {
    if (!space || space->total_simulations == 0) return 0.0f;
    return (float)space->completed_simulations / space->total_simulations * 100.0f;
}

void statespace_print_statistics(StateSpace* space) {
    if (!space) return;

    int total_valid = 0;
    int square1_wins = 0;
    int square2_wins = 0;
    int draws = 0;
    float total_duration = 0.0f;
    int total_collisions = 0;

    for (int i = 0; i < space->total_simulations; i++) {
        SimulationResult* result = &space->results[i];
        if (result->valid) {
            total_valid++;
            total_duration += result->duration;
            total_collisions += result->collisions;

            switch (result->winner) {
                case 1: square1_wins++; break;
                case 2: square2_wins++; break;
                default: draws++; break;
            }
        }
    }

    printf("\n=== STATE SPACE ANALYSIS RESULTS ===\n");
    printf("Total simulations: %d\n", space->total_simulations);
    printf("Valid positions: %d (%.1f%%)\n", total_valid,
           (float)total_valid / space->total_simulations * 100.0f);

    if (total_valid > 0) {
        printf("Square 1 (RED_VERTICAL) wins: %d (%.1f%%)\n", square1_wins,
               (float)square1_wins / total_valid * 100.0f);
        printf("Square 2 (RED_HORIZONTAL) wins: %d (%.1f%%)\n", square2_wins,
               (float)square2_wins / total_valid * 100.0f);
        printf("Draws: %d (%.1f%%)\n", draws, (float)draws / total_valid * 100.0f);
        printf("Average duration: %.2f seconds\n", total_duration / total_valid);
        printf("Average collisions: %.1f\n", (float)total_collisions / total_valid);
    }
    printf("=====================================\n\n");
}

void statespace_save_data(StateSpace* space, const char* filename) {
    if (!space) return;

    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Failed to save data to %s\n", filename);
        return;
    }

    fprintf(file, "# State Space Analysis Data\n");
    fprintf(file, "# Grid: %dx%d, Pixel Size: %.2f\n", space->width, space->height, space->pixel_size);
    fprintf(file, "# Fixed Position: %.2f,%.2f, Speed: %.2f\n",
            space->fixed_pos.x, space->fixed_pos.y, space->target_speed);
    fprintf(file, "# Columns: x, y, world_x, world_y, winner, collisions, duration, valid\n");

    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            SimulationResult* result = statespace_get_result(space, x, y);
            if (result) {
                fprintf(file, "%d,%d,%.2f,%.2f,%d,%d,%.3f,%d\n",
                        x, y, result->position.x, result->position.y,
                        result->winner, result->collisions, result->duration,
                        result->valid ? 1 : 0);
            }
        }
    }

    fclose(file);
    printf("Data saved to %s\n", filename);
}