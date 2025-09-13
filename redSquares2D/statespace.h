#ifndef STATESPACE_H
#define STATESPACE_H

#include "raylib.h"
#include "square.h"
#include <stdbool.h>

typedef struct {
    Vector2 position;
    int winner;        // 1 = square1 wins, 2 = square2 wins, 0 = draw
    int collisions;
    float duration;
    bool valid;        // false if position was too close to fixed square
} SimulationResult;

typedef struct {
    int width, height;         // Grid dimensions in pixels
    float pixel_size;          // Physical size per grid cell
    Vector2 fixed_pos;         // Fixed square position
    Vector2 fixed_vel;         // Fixed square velocity (normalized to target_speed)
    Vector2 variable_vel;      // Variable square velocity (normalized to target_speed)
    float target_speed;        // Constant speed for both squares
    float boundary_width;      // Simulation boundary
    float boundary_height;
    float min_separation;      // Minimum distance between squares at start
    SimulationResult* results; // Grid of results [width * height]
    int completed_simulations; // Progress tracking
    int total_simulations;
} StateSpace;

// Core state space functions
StateSpace* statespace_create(int width, int height, float pixel_size,
                             Vector2 fixed_pos, Vector2 fixed_vel, Vector2 variable_vel,
                             float target_speed, float boundary_width, float boundary_height);
void statespace_destroy(StateSpace* space);
void statespace_run_analysis(StateSpace* space, void (*progress_callback)(int completed, int total));
SimulationResult statespace_run_single_simulation(StateSpace* space, Vector2 variable_pos);
SimulationResult* statespace_get_result(StateSpace* space, int x, int y);

// Utility functions
bool statespace_is_valid_position(StateSpace* space, Vector2 pos);
Vector2 statespace_grid_to_world(StateSpace* space, int x, int y);
void statespace_normalize_velocity(Vector2* vel, float target_speed);

// Progress and statistics
float statespace_get_progress_percent(StateSpace* space);
void statespace_print_statistics(StateSpace* space);
void statespace_save_data(StateSpace* space, const char* filename);

#endif