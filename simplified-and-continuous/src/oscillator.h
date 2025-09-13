#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <stdbool.h>
#include <math.h>

typedef struct {
    double x;          // Position
    double v;          // Velocity
    double hp;         // Health points
    double radius;     // Current interaction radius (health-dependent)
} Particle;

typedef struct {
    double L;              // Line segment length
    double k_wall;         // Wall force stiffness
    double k_int;          // Interaction force stiffness
    double d_base;         // Base interaction radius
    double hp_max;         // Maximum health points
    double alpha;          // Damage rate coefficient
    double m;              // Particle mass
    double dt;             // Time step for integration
    double k_damage;       // Sigmoid steepness parameter for territorial damage
    double h_start_ratio;  // H starting position as ratio of L (0.0 = left, 1.0 = right)
    double v_start_ratio;  // V starting position as ratio of L
    double h_start_vel;    // H starting velocity
    double v_start_vel;    // V starting velocity
} SimParams;

typedef enum {
    SIM_STATE_SETUP,       // Setting parameters before first run
    SIM_STATE_RUNNING,     // Simulation is running
    SIM_STATE_PAUSED,      // Simulation is paused
    SIM_STATE_GAME_OVER    // Game has ended
} SimulationState;

typedef struct {
    Particle H;            // Particle H (right territory advantage)
    Particle V;            // Particle V (left territory advantage)
    SimParams params;      // Simulation parameters
    double time;           // Current simulation time
    bool running;          // Is simulation running (legacy, kept for compatibility)
    bool game_over;        // Has game ended
    int winner;            // 0 = no winner, 1 = H wins, 2 = V wins
    SimulationState sim_state; // Current simulation state
} GameState;

// Physics functions
double calculate_wall_force(double x, double L, double k_wall);
double calculate_interaction_force(const Particle* p1, const Particle* p2, double k_int);
bool particles_interacting(const Particle* p1, const Particle* p2);
double sigmoid(double z, double k);
void calculate_damage_rates(const Particle* h, const Particle* v, double force_magnitude,
                           double alpha, double L, double k_damage,
                           double* damage_rate_h, double* damage_rate_v);
bool collision_in_h_territory(const Particle* h, const Particle* v, double L);

// Update functions
void update_particle_radius(Particle* p, double d_base, double hp_max);
void update_physics(GameState* state);
void update_damage(GameState* state);
void check_game_over(GameState* state);
void step_simulation(GameState* state);

// Initialization
void init_game_state(GameState* state);
void reset_game_state(GameState* state);
void start_simulation(GameState* state);
void setup_particles_from_params(GameState* state);

#endif // OSCILLATOR_H