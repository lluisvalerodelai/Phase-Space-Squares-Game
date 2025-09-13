#include "simulation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static StartingScenario scenarios[10];
static int scenario_count = 0;

void simulation_load_scenarios() {
    scenario_count = 0;
    
    scenarios[scenario_count++] = (StartingScenario){
        .cube1_pos = {-3.0f, 0.0f, 0.0f},
        .cube1_vel = {4.0f, 2.0f, 1.0f},
        .cube2_pos = {3.0f, 0.0f, 0.0f},
        .cube2_vel = {-3.0f, 1.5f, -2.0f},
        .name = "Head-on Collision"
    };
    
    scenarios[scenario_count++] = (StartingScenario){
        .cube1_pos = {-2.0f, -2.0f, 0.0f},
        .cube1_vel = {2.5f, 3.0f, 1.5f},
        .cube2_pos = {2.0f, 2.0f, 0.0f},
        .cube2_vel = {-2.0f, -2.5f, -1.0f},
        .name = "Diagonal Chase"
    };
    
    scenarios[scenario_count++] = (StartingScenario){
        .cube1_pos = {0.0f, -3.0f, -3.0f},
        .cube1_vel = {3.0f, 2.0f, 3.0f},
        .cube2_pos = {0.0f, 3.0f, 3.0f},
        .cube2_vel = {-1.5f, -3.0f, -2.5f},
        .name = "Vertical Split"
    };
    
    scenarios[scenario_count++] = (StartingScenario){
        .cube1_pos = {-4.0f, -1.0f, 2.0f},
        .cube1_vel = {5.0f, 0.5f, -1.0f},
        .cube2_pos = {4.0f, 1.0f, -2.0f},
        .cube2_vel = {-3.5f, -0.5f, 2.5f},
        .name = "Glancing Blow"
    };
    
    scenarios[scenario_count++] = (StartingScenario){
        .cube1_pos = {-1.0f, -1.0f, -1.0f},
        .cube1_vel = {1.0f, 1.0f, 1.0f},
        .cube2_pos = {1.0f, 1.0f, 1.0f},
        .cube2_vel = {-1.0f, -1.0f, -1.0f},
        .name = "Slow Symmetric"
    };
    
    printf("Loaded %d starting scenarios\n", scenario_count);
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
    
    cube_init(&state->cube1, scenario->cube1_pos, scenario->cube1_vel, RED_VERTICAL);
    cube_init(&state->cube2, scenario->cube2_pos, scenario->cube2_vel, RED_HORIZONTAL);
    
    state->paused = false;
    state->game_over = false;
    state->simulation_speed = 1.0f;
    state->total_collisions = 0;
    state->elapsed_time = 0.0f;
}

void simulation_create_custom_scenario(Vector3 pos1, Vector3 vel1, Vector3 pos2, Vector3 vel2) {
    if (scenario_count >= 10) {
        printf("Maximum scenarios reached\n");
        return;
    }
    
    scenarios[scenario_count] = (StartingScenario){
        .cube1_pos = pos1,
        .cube1_vel = vel1,
        .cube2_pos = pos2,
        .cube2_vel = vel2
    };
    snprintf(scenarios[scenario_count].name, sizeof(scenarios[scenario_count].name), 
             "Custom %d", scenario_count + 1);
    scenario_count++;
    
    printf("Created custom scenario: %s\n", scenarios[scenario_count-1].name);
}

void simulation_run_study(int scenario_index, int runs, StudyResults* results) {
    if (scenario_index < 0 || scenario_index >= scenario_count || !results) return;
    
    memset(results, 0, sizeof(StudyResults));
    results->total_runs = runs;
    
    GameState temp_state;
    
    for (int run = 0; run < runs; run++) {
        simulation_apply_scenario(&temp_state, scenario_index);
        
        float max_time = 60.0f;
        float dt = 1.0f / 60.0f;
        int collision_count = 0;
        
        while (!temp_state.game_over && temp_state.elapsed_time < max_time) {
            int prev_collisions = temp_state.total_collisions;
            game_state_update(&temp_state, dt);
            
            if (temp_state.total_collisions > prev_collisions) {
                collision_count = temp_state.total_collisions;
            }
        }
        
        results->avg_simulation_time += temp_state.elapsed_time;
        results->avg_collisions += collision_count;
        
        if (!temp_state.cube1.alive && !temp_state.cube2.alive) {
            results->draws++;
        } else if (!temp_state.cube1.alive) {
            results->cube2_wins++;
        } else if (!temp_state.cube2.alive) {
            results->cube1_wins++;
        } else {
            results->draws++;
        }
    }
    
    results->avg_simulation_time /= runs;
    results->avg_collisions /= runs;
}

void simulation_save_results(StudyResults* results, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Failed to save results to %s\n", filename);
        return;
    }
    
    fprintf(file, "Red Cubes Simulation Study Results\n");
    fprintf(file, "==================================\n\n");
    fprintf(file, "Total runs: %d\n", results->total_runs);
    fprintf(file, "Cube 1 wins: %d (%.2f%%)\n", results->cube1_wins, 
            (float)results->cube1_wins / results->total_runs * 100);
    fprintf(file, "Cube 2 wins: %d (%.2f%%)\n", results->cube2_wins,
            (float)results->cube2_wins / results->total_runs * 100);
    fprintf(file, "Draws: %d (%.2f%%)\n", results->draws,
            (float)results->draws / results->total_runs * 100);
    fprintf(file, "Average simulation time: %.3f seconds\n", results->avg_simulation_time);
    fprintf(file, "Average collisions per simulation: %.2f\n", results->avg_collisions);
    
    fclose(file);
    printf("Results saved to %s\n", filename);
}