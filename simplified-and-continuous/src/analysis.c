#include "analysis.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

void init_trajectory_recorder(TrajectoryRecorder* recorder, int sample_interval) {
    recorder->points = malloc(MAX_TRAJECTORY_POINTS * sizeof(TrajectoryPoint));
    recorder->count = 0;
    recorder->capacity = MAX_TRAJECTORY_POINTS;
    recorder->file = NULL;
    recorder->recording = false;
    recorder->sample_interval = sample_interval;
    recorder->step_counter = 0;
    memset(recorder->filename, 0, sizeof(recorder->filename));
}

void start_recording(TrajectoryRecorder* recorder, const char* filename) {
    if (recorder->recording) {
        stop_recording(recorder);
    }

    strncpy(recorder->filename, filename, sizeof(recorder->filename) - 1);
    recorder->file = fopen(filename, "w");

    if (recorder->file) {
        // Write CSV header
        fprintf(recorder->file, "time,h_x,h_v,h_hp,h_radius,v_x,v_v,v_hp,v_radius,collision,h_territory_damage\n");
        recorder->recording = true;
        recorder->count = 0;
        recorder->step_counter = 0;
        printf("Started recording trajectory to %s\n", filename);
    } else {
        printf("Error: Could not open file %s for recording\n", filename);
    }
}

void stop_recording(TrajectoryRecorder* recorder) {
    if (recorder->recording && recorder->file) {
        fclose(recorder->file);
        recorder->file = NULL;
        recorder->recording = false;
        printf("Stopped recording. Saved %d points to %s\n", recorder->count, recorder->filename);
    }
}

void record_point(TrajectoryRecorder* recorder, const GameState* state) {
    if (!recorder->recording || !recorder->file) {
        return;
    }

    recorder->step_counter++;

    // Only record every sample_interval steps to reduce file size
    if (recorder->step_counter % recorder->sample_interval != 0) {
        return;
    }

    if (recorder->count >= recorder->capacity) {
        printf("Warning: Trajectory recorder buffer full, stopping recording\n");
        stop_recording(recorder);
        return;
    }

    TrajectoryPoint* point = &recorder->points[recorder->count];

    point->time = state->time;
    point->h_x = state->H.x;
    point->h_v = state->H.v;
    point->h_hp = state->H.hp;
    point->h_radius = state->H.radius;
    point->v_x = state->V.x;
    point->v_v = state->V.v;
    point->v_hp = state->V.hp;
    point->v_radius = state->V.radius;
    point->collision = particles_interacting(&state->H, &state->V);
    point->h_territory_damage = point->collision && collision_in_h_territory(&state->H, &state->V, state->params.L);

    // Write to file immediately
    fprintf(recorder->file, "%.6f,%.6f,%.6f,%.3f,%.6f,%.6f,%.6f,%.3f,%.6f,%d,%d\n",
            point->time, point->h_x, point->h_v, point->h_hp, point->h_radius,
            point->v_x, point->v_v, point->v_hp, point->v_radius,
            point->collision ? 1 : 0, point->h_territory_damage ? 1 : 0);

    recorder->count++;
}

void cleanup_trajectory_recorder(TrajectoryRecorder* recorder) {
    if (recorder->recording) {
        stop_recording(recorder);
    }
    if (recorder->points) {
        free(recorder->points);
        recorder->points = NULL;
    }
}

void export_parameters_json(const GameState* state, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Error: Could not open %s for parameter export\n", filename);
        return;
    }

    fprintf(file, "{\n");
    fprintf(file, "  \"parameters\": {\n");
    fprintf(file, "    \"L\": %.6f,\n", state->params.L);
    fprintf(file, "    \"k_wall\": %.6f,\n", state->params.k_wall);
    fprintf(file, "    \"k_int\": %.6f,\n", state->params.k_int);
    fprintf(file, "    \"d_base\": %.6f,\n", state->params.d_base);
    fprintf(file, "    \"hp_max\": %.6f,\n", state->params.hp_max);
    fprintf(file, "    \"alpha\": %.6f,\n", state->params.alpha);
    fprintf(file, "    \"m\": %.6f,\n", state->params.m);
    fprintf(file, "    \"dt\": %.8f\n", state->params.dt);
    fprintf(file, "  },\n");
    fprintf(file, "  \"initial_conditions\": {\n");
    fprintf(file, "    \"H\": {\n");
    fprintf(file, "      \"x\": %.6f,\n", state->params.L * 0.75);
    fprintf(file, "      \"v\": -1.0,\n");
    fprintf(file, "      \"hp\": %.6f\n", state->params.hp_max);
    fprintf(file, "    },\n");
    fprintf(file, "    \"V\": {\n");
    fprintf(file, "      \"x\": %.6f,\n", state->params.L * 0.25);
    fprintf(file, "      \"v\": 1.0,\n");
    fprintf(file, "      \"hp\": %.6f\n", state->params.hp_max);
    fprintf(file, "    }\n");
    fprintf(file, "  }\n");
    fprintf(file, "}\n");

    fclose(file);
    printf("Exported parameters to %s\n", filename);
}

void export_final_report(const GameState* state, const SimulationStats* stats, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Error: Could not open %s for final report\n", filename);
        return;
    }

    time_t now = time(NULL);
    fprintf(file, "1D Territorial Damage Oscillator - Simulation Report\n");
    fprintf(file, "Generated: %s", ctime(&now));
    fprintf(file, "================================================\n\n");

    fprintf(file, "FINAL STATE:\n");
    fprintf(file, "  Time: %.3f\n", state->time);
    fprintf(file, "  Winner: %s\n", state->winner == 1 ? "H" : (state->winner == 2 ? "V" : "None"));
    fprintf(file, "  H: pos=%.3f, vel=%.3f, hp=%.1f, radius=%.3f\n",
            state->H.x, state->H.v, state->H.hp, state->H.radius);
    fprintf(file, "  V: pos=%.3f, vel=%.3f, hp=%.1f, radius=%.3f\n\n",
            state->V.x, state->V.v, state->V.hp, state->V.radius);

    fprintf(file, "SIMULATION STATISTICS:\n");
    fprintf(file, "  Total collision time: %.3f (%.1f%%)\n",
            stats->collision_time_total, (stats->collision_time_total / state->time) * 100);
    fprintf(file, "  Collision time in H territory: %.3f\n", stats->collision_time_h_territory);
    fprintf(file, "  Collision time in V territory: %.3f\n", stats->collision_time_v_territory);
    fprintf(file, "  Total collisions: %d\n", stats->collision_count);
    fprintf(file, "  Average collision duration: %.6f\n", stats->avg_collision_duration);
    fprintf(file, "  Max velocity H: %.3f\n", stats->max_velocity_h);
    fprintf(file, "  Max velocity V: %.3f\n", stats->max_velocity_v);
    fprintf(file, "  Total damage dealt to H: %.1f\n", stats->total_damage_h);
    fprintf(file, "  Total damage dealt to V: %.1f\n", stats->total_damage_v);
    if (stats->oscillation_period_estimate > 0) {
        fprintf(file, "  Estimated oscillation period: %.3f\n", stats->oscillation_period_estimate);
    }

    fprintf(file, "\nPARAMETERS:\n");
    fprintf(file, "  L=%.1f, k_wall=%.1f, k_int=%.1f\n",
            state->params.L, state->params.k_wall, state->params.k_int);
    fprintf(file, "  d_base=%.3f, hp_max=%.1f, alpha=%.1f\n",
            state->params.d_base, state->params.hp_max, state->params.alpha);
    fprintf(file, "  m=%.1f, dt=%.6f\n", state->params.m, state->params.dt);

    fclose(file);
    printf("Exported final report to %s\n", filename);
}

void init_simulation_stats(SimulationStats* stats) {
    memset(stats, 0, sizeof(SimulationStats));
}

void update_simulation_stats(SimulationStats* stats, const GameState* state) {
    bool collision = particles_interacting(&state->H, &state->V);

    if (collision) {
        stats->collision_time_total += state->params.dt;

        if (collision_in_h_territory(&state->H, &state->V, state->params.L)) {
            stats->collision_time_h_territory += state->params.dt;
        } else {
            stats->collision_time_v_territory += state->params.dt;
        }
    }

    // Track maximum velocities
    double abs_vel_h = fabs(state->H.v);
    double abs_vel_v = fabs(state->V.v);

    if (abs_vel_h > stats->max_velocity_h) {
        stats->max_velocity_h = abs_vel_h;
    }
    if (abs_vel_v > stats->max_velocity_v) {
        stats->max_velocity_v = abs_vel_v;
    }

    // Track damage dealt (estimate based on health lost from max)
    static double prev_h_hp = 0, prev_v_hp = 0;
    static bool first_update = true;

    if (first_update) {
        prev_h_hp = state->H.hp;
        prev_v_hp = state->V.hp;
        first_update = false;
    } else {
        double h_damage = prev_h_hp - state->H.hp;
        double v_damage = prev_v_hp - state->V.hp;

        if (h_damage > 0) stats->total_damage_h += h_damage;
        if (v_damage > 0) stats->total_damage_v += v_damage;

        prev_h_hp = state->H.hp;
        prev_v_hp = state->V.hp;
    }
}

void finalize_simulation_stats(SimulationStats* stats, double total_time) {
    if (stats->collision_count > 0) {
        stats->avg_collision_duration = stats->collision_time_total / stats->collision_count;
    }
}

double calculate_kinetic_energy(const GameState* state) {
    double ke_h = 0.5 * state->params.m * state->H.v * state->H.v;
    double ke_v = 0.5 * state->params.m * state->V.v * state->V.v;
    return ke_h + ke_v;
}

double calculate_total_energy_estimate(const GameState* state) {
    double kinetic = calculate_kinetic_energy(state);

    // Potential energy from wall forces (harmonic oscillator approximation)
    double h_displacement = state->H.x - state->params.L/2.0;
    double v_displacement = state->V.x - state->params.L/2.0;
    double pe_wall = 0.5 * state->params.k_wall * (h_displacement*h_displacement + v_displacement*v_displacement);

    return kinetic + pe_wall;
}