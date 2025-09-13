#include "simulation.h"
#include "square.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static StartingScenario scenarios[10];
static int scenario_count = 0;

void simulation_load_scenarios() {
    scenario_count = 0;
    
    // Scenario 1: Head-on collision
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH * 3.0f / 16.0f, DEFAULT_BOUNDARY_HEIGHT / 2.0f},
        .square1_vel = {200.0f, 50.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH * 13.0f / 16.0f, DEFAULT_BOUNDARY_HEIGHT / 2.0f},
        .square2_vel = {-180.0f, -30.0f},
        .name = "Head-on Collision"
    };
    
    // Scenario 2: Diagonal chase
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH / 8.0f, DEFAULT_BOUNDARY_HEIGHT / 6.0f},
        .square1_vel = {160.0f, 140.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH * 7.0f / 8.0f, DEFAULT_BOUNDARY_HEIGHT * 5.0f / 6.0f},
        .square2_vel = {-120.0f, -160.0f},
        .name = "Diagonal Chase"
    };
    
    // Scenario 3: Vertical bounce
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH / 2.0f, DEFAULT_BOUNDARY_HEIGHT / 6.0f},
        .square1_vel = {80.0f, 180.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH / 2.0f, DEFAULT_BOUNDARY_HEIGHT * 5.0f / 6.0f},
        .square2_vel = {-60.0f, -200.0f},
        .name = "Vertical Bounce"
    };
    
    // Scenario 4: Glancing blow
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH / 4.0f, DEFAULT_BOUNDARY_HEIGHT / 3.0f},
        .square1_vel = {250.0f, 30.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH * 3.0f / 4.0f, DEFAULT_BOUNDARY_HEIGHT * 7.0f / 15.0f},
        .square2_vel = {-180.0f, 20.0f},
        .name = "Glancing Blow"
    };
    
    // Scenario 5: Slow symmetric
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH * 3.0f / 8.0f, DEFAULT_BOUNDARY_HEIGHT * 5.0f / 12.0f},
        .square1_vel = {80.0f, 80.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH * 5.0f / 8.0f, DEFAULT_BOUNDARY_HEIGHT * 7.0f / 12.0f},
        .square2_vel = {-80.0f, -80.0f},
        .name = "Slow Symmetric"
    };
    
    // Scenario 6: DVD Corner Challenge
    scenarios[scenario_count++] = (StartingScenario){
        .square1_pos = {DEFAULT_BOUNDARY_WIDTH / 16.0f, DEFAULT_BOUNDARY_HEIGHT / 12.0f},
        .square1_vel = {170.0f, 130.0f},
        .square2_pos = {DEFAULT_BOUNDARY_WIDTH * 15.0f / 16.0f, DEFAULT_BOUNDARY_HEIGHT * 11.0f / 12.0f},
        .square2_vel = {-150.0f, -110.0f},
        .name = "Corner Challenge"
    };

    printf("Loaded %d 2D starting scenarios\n", scenario_count);
}

int simulation_get_scenario_count() {
    return scenario_count;
}

StartingScenario* simulation_get_scenario(int index) {
    if (index < 0 || index >= scenario_count) return NULL;
    return &scenarios[index];
}

void simulation_apply_scenario(GameState* state, int scenario_index) {
    if (scenario_index < 0 || scenario_index >= scenario_count) return;
    
    StartingScenario* scenario = &scenarios[scenario_index];
    
    square_init(&state->square1, scenario->square1_pos, scenario->square1_vel, RED_VERTICAL, state->boundary_width, state->boundary_height);
    square_init(&state->square2, scenario->square2_pos, scenario->square2_vel, RED_HORIZONTAL, state->boundary_width, state->boundary_height);
    
    state->paused = true;
    state->game_over = false;
    state->simulation_speed = 1.0f;
    state->total_collisions = 0;
    state->elapsed_time = 0.0f;
}

void simulation_create_custom_scenario(Vector2 pos1, Vector2 vel1, Vector2 pos2, Vector2 vel2) {
    if (scenario_count >= 10) {
        printf("Maximum scenarios reached\n");
        return;
    }
    
    scenarios[scenario_count] = (StartingScenario){
        .square1_pos = pos1,
        .square1_vel = vel1,
        .square2_pos = pos2,
        .square2_vel = vel2
    };
    snprintf(scenarios[scenario_count].name, sizeof(scenarios[scenario_count].name), 
             "Custom 2D %d", scenario_count + 1);
    scenario_count++;
    
    printf("Created custom 2D scenario: %s\n", scenarios[scenario_count-1].name);
}

void simulation_run_study(int scenario_index, int runs, StudyResults* results) {
    if (scenario_index < 0 || scenario_index >= scenario_count || !results) return;
    
    memset(results, 0, sizeof(StudyResults));
    results->total_runs = runs;
    
    GameState temp_state;
    
    printf("Running %d-iteration study on scenario: %s\n", runs, scenarios[scenario_index].name);
    
    for (int run = 0; run < runs; run++) {
        simulation_apply_scenario(&temp_state, scenario_index);
        
        float max_time = 30.0f; // Shorter max time for 2D
        float dt = 1.0f / 60.0f;
        int collision_count = 0;
        
        while (!temp_state.game_over && temp_state.elapsed_time < max_time) {
            int prev_collisions = temp_state.total_collisions;
            game_state_update(&temp_state, dt);
            
            if (temp_state.total_collisions > prev_collisions) {
                collision_count = temp_state.total_collisions;
            }
            
            // Prevent infinite loops with position validation
            if (temp_state.square1.position.x < 0 || temp_state.square1.position.x > temp_state.boundary_width ||
                temp_state.square1.position.y < 0 || temp_state.square1.position.y > temp_state.boundary_height ||
                temp_state.square2.position.x < 0 || temp_state.square2.position.x > temp_state.boundary_width ||
                temp_state.square2.position.y < 0 || temp_state.square2.position.y > temp_state.boundary_height) {
                break;
            }
        }
        
        results->avg_simulation_time += temp_state.elapsed_time;
        results->avg_collisions += collision_count;
        
        if (!temp_state.square1.alive && !temp_state.square2.alive) {
            results->draws++;
        } else if (!temp_state.square1.alive) {
            results->square2_wins++;
        } else if (!temp_state.square2.alive) {
            results->square1_wins++;
        } else {
            // Timeout - determine winner by health
            if (temp_state.square1.health > temp_state.square2.health) {
                results->square1_wins++;
            } else if (temp_state.square2.health > temp_state.square1.health) {
                results->square2_wins++;
            } else {
                results->draws++;
            }
        }
        
        if ((run + 1) % 10 == 0) {
            printf("Completed %d/%d runs...\n", run + 1, runs);
        }
    }
    
    results->avg_simulation_time /= runs;
    results->avg_collisions /= runs;
    
    printf("Study completed!\n");
}

void simulation_save_results(StudyResults* results, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Failed to save results to %s\n", filename);
        return;
    }
    
    fprintf(file, "Red Squares 2D Simulation Study Results\n");
    fprintf(file, "======================================\n\n");
    fprintf(file, "Total runs: %d\n", results->total_runs);
    fprintf(file, "Square 1 (Red Vertical) wins: %d (%.2f%%)\n", results->square1_wins, 
            (float)results->square1_wins / results->total_runs * 100);
    fprintf(file, "Square 2 (Red Horizontal) wins: %d (%.2f%%)\n", results->square2_wins,
            (float)results->square2_wins / results->total_runs * 100);
    fprintf(file, "Draws: %d (%.2f%%)\n", results->draws,
            (float)results->draws / results->total_runs * 100);
    fprintf(file, "Average simulation time: %.3f seconds\n", results->avg_simulation_time);
    fprintf(file, "Average collisions per simulation: %.2f\n", results->avg_collisions);
    
    fclose(file);
    printf("Results saved to %s\n", filename);
}
