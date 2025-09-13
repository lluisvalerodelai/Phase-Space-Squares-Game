#ifndef ANALYSIS_H
#define ANALYSIS_H

#include "oscillator.h"
#include <stdio.h>

#define MAX_TRAJECTORY_POINTS 100000

typedef struct {
    double time;
    double h_x, h_v, h_hp, h_radius;
    double v_x, v_v, v_hp, v_radius;
    bool collision;
    bool h_territory_damage;
} TrajectoryPoint;

typedef struct {
    TrajectoryPoint* points;
    int count;
    int capacity;
    FILE* file;
    char filename[256];
    bool recording;
    int sample_interval;  // Record every N steps to reduce data size
    int step_counter;
} TrajectoryRecorder;

typedef struct {
    double collision_time_total;
    double collision_time_h_territory;
    double collision_time_v_territory;
    int collision_count;
    double avg_collision_duration;
    double max_velocity_h;
    double max_velocity_v;
    double total_damage_h;
    double total_damage_v;
    double oscillation_period_estimate;
} SimulationStats;

// Trajectory recording
void init_trajectory_recorder(TrajectoryRecorder* recorder, int sample_interval);
void start_recording(TrajectoryRecorder* recorder, const char* filename);
void stop_recording(TrajectoryRecorder* recorder);
void record_point(TrajectoryRecorder* recorder, const GameState* state);
void cleanup_trajectory_recorder(TrajectoryRecorder* recorder);

// Data export
void export_trajectory_csv(const TrajectoryRecorder* recorder);
void export_parameters_json(const GameState* state, const char* filename);
void export_final_report(const GameState* state, const SimulationStats* stats, const char* filename);

// Statistics calculation
void init_simulation_stats(SimulationStats* stats);
void update_simulation_stats(SimulationStats* stats, const GameState* state);
void finalize_simulation_stats(SimulationStats* stats, double total_time);

// Analysis functions
double calculate_kinetic_energy(const GameState* state);
double calculate_total_energy_estimate(const GameState* state);
void detect_oscillation_period(const TrajectoryRecorder* recorder, double* period);

#endif // ANALYSIS_H