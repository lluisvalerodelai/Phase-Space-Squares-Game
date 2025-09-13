#ifndef SIMULATION_H
#define SIMULATION_H

#include "cube.h"

typedef struct {
    Vector3 cube1_pos;
    Vector3 cube1_vel;
    Vector3 cube2_pos;
    Vector3 cube2_vel;
    char name[64];
} StartingScenario;

typedef struct {
    int total_runs;
    int cube1_wins;
    int cube2_wins;
    int draws;
    float avg_simulation_time;
    float avg_collisions;
} StudyResults;

void simulation_load_scenarios();
int simulation_get_scenario_count();
StartingScenario* simulation_get_scenario(int index);
void simulation_apply_scenario(GameState* state, int scenario_index);
void simulation_create_custom_scenario(Vector3 pos1, Vector3 vel1, Vector3 pos2, Vector3 vel2);
void simulation_run_study(int scenario_index, int runs, StudyResults* results);
void simulation_save_results(StudyResults* results, const char* filename);

#endif