#ifndef SIMULATION_H
#define SIMULATION_H

#include "square.h"

typedef struct {
    Vector2 square1_pos;
    Vector2 square1_vel;
    Vector2 square2_pos;
    Vector2 square2_vel;
    char name[64];
} StartingScenario;

typedef struct {
    int total_runs;
    int square1_wins;
    int square2_wins;
    int draws;
    float avg_simulation_time;
    float avg_collisions;
} StudyResults;

void simulation_load_scenarios();
int simulation_get_scenario_count();
StartingScenario* simulation_get_scenario(int index);
void simulation_apply_scenario(GameState* state, int scenario_index);
void simulation_create_custom_scenario(Vector2 pos1, Vector2 vel1, Vector2 pos2, Vector2 vel2);
void simulation_run_study(int scenario_index, int runs, StudyResults* results);
void simulation_save_results(StudyResults* results, const char* filename);

#endif