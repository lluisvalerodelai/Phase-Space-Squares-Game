#include "oscillator.h"
#include <stdio.h>
#include <string.h>

// Default simulation parameters
static const SimParams DEFAULT_PARAMS = {
    .L = 10.0,          // Line length
    .k_wall = 5.0,      // Wall stiffness
    .k_int = 20.0,      // Interaction stiffness
    .d_base = 0.5,      // Base radius
    .hp_max = 100.0,    // Max health
    .alpha = 2.0,       // Damage rate
    .m = 1.0,           // Mass
    .dt = 0.001,        // Time step
    .k_damage = 10.0,   // Sigmoid steepness for territorial damage (higher = more step-like)
    .h_start_ratio = 0.75, // H starts at 75% along line (in H territory)
    .v_start_ratio = 0.25, // V starts at 25% along line (in V territory)
    .h_start_vel = -1.0,   // H initial velocity towards center
    .v_start_vel = 1.0     // V initial velocity towards center
};

double calculate_wall_force(double x, double L, double k_wall) {
    return -k_wall * (x - L/2.0);
}

double calculate_interaction_force(const Particle* p1, const Particle* p2, double k_int) {
    double dx = p1->x - p2->x;
    double distance = fabs(dx);
    double combined_radius = p1->radius + p2->radius;

    if (distance < combined_radius) {
        return -k_int * dx;
    }
    return 0.0;
}

bool particles_interacting(const Particle* p1, const Particle* p2) {
    double distance = fabs(p1->x - p2->x);
    return distance < (p1->radius + p2->radius);
}

double sigmoid(double z, double k) {
    return 1.0 / (1.0 + exp(-k * z));
}

void calculate_damage_rates(const Particle* h, const Particle* v, double force_magnitude,
                           double alpha, double L, double k_damage,
                           double* damage_rate_h, double* damage_rate_v) {
    double midpoint = (h->x + v->x) / 2.0;
    double territory_diff = midpoint - L/2.0;  // Positive when in H territory, negative when in V territory

    // Calculate sigmoid weights for damage distribution
    double sigma_h = sigmoid(-territory_diff, k_damage);  // H takes damage when in V territory
    double sigma_v = sigmoid(territory_diff, k_damage);   // V takes damage when in H territory

    double base_damage = alpha * fabs(force_magnitude);
    *damage_rate_h = base_damage * sigma_h;
    *damage_rate_v = base_damage * sigma_v;
}

bool collision_in_h_territory(const Particle* h, const Particle* v, double L) {
    double midpoint = (h->x + v->x) / 2.0;
    return midpoint >= L/2.0;
}

void update_particle_radius(Particle* p, double d_base, double hp_max) {
    p->radius = d_base * (p->hp / hp_max);
}

void update_physics(GameState* state) {
    Particle* h = &state->H;
    Particle* v = &state->V;
    SimParams* p = &state->params;

    // Update radii based on current health
    update_particle_radius(h, p->d_base, p->hp_max);
    update_particle_radius(v, p->d_base, p->hp_max);

    // Calculate forces
    double wall_force_h = calculate_wall_force(h->x, p->L, p->k_wall);
    double wall_force_v = calculate_wall_force(v->x, p->L, p->k_wall);

    double interaction_force = calculate_interaction_force(h, v, p->k_int);

    // Total forces
    double total_force_h = wall_force_h + interaction_force;
    double total_force_v = wall_force_v - interaction_force;

    // Update velocities (F = ma, so a = F/m)
    h->v += (total_force_h / p->m) * p->dt;
    v->v += (total_force_v / p->m) * p->dt;

    // Update positions
    h->x += h->v * p->dt;
    v->x += v->v * p->dt;

    // Ensure particles stay within bounds [0, L]
    if (h->x < 0) {
        h->x = 0;
        h->v = fabs(h->v); // Bounce off left wall
    }
    if (h->x > p->L) {
        h->x = p->L;
        h->v = -fabs(h->v); // Bounce off right wall
    }
    if (v->x < 0) {
        v->x = 0;
        v->v = fabs(v->v); // Bounce off left wall
    }
    if (v->x > p->L) {
        v->x = p->L;
        v->v = -fabs(v->v); // Bounce off right wall
    }
}

void update_damage(GameState* state) {
    Particle* h = &state->H;
    Particle* v = &state->V;
    SimParams* p = &state->params;

    if (particles_interacting(h, v)) {
        double interaction_force = calculate_interaction_force(h, v, p->k_int);
        double damage_rate_h, damage_rate_v;

        // Calculate continuous damage rates using sigmoid function
        calculate_damage_rates(h, v, interaction_force, p->alpha, p->L, p->k_damage,
                             &damage_rate_h, &damage_rate_v);

        // Apply damage
        h->hp -= damage_rate_h * p->dt;
        v->hp -= damage_rate_v * p->dt;

        // Ensure health doesn't go below 0
        if (h->hp < 0) h->hp = 0;
        if (v->hp < 0) v->hp = 0;
    }
}

void check_game_over(GameState* state) {
    if (state->H.hp <= 0) {
        state->game_over = true;
        state->winner = 2; // V wins
        state->running = false;
        state->sim_state = SIM_STATE_GAME_OVER;
    } else if (state->V.hp <= 0) {
        state->game_over = true;
        state->winner = 1; // H wins
        state->running = false;
        state->sim_state = SIM_STATE_GAME_OVER;
    }
}

void step_simulation(GameState* state) {
    if (state->sim_state != SIM_STATE_RUNNING) {
        return;
    }

    update_physics(state);
    update_damage(state);
    check_game_over(state);

    state->time += state->params.dt;
}

void setup_particles_from_params(GameState* state) {
    // Initialize particles using relative positions
    state->H.x = state->params.L * state->params.h_start_ratio;
    state->H.v = state->params.h_start_vel;
    state->H.hp = state->params.hp_max;

    state->V.x = state->params.L * state->params.v_start_ratio;
    state->V.v = state->params.v_start_vel;
    state->V.hp = state->params.hp_max;

    // Update initial radii
    update_particle_radius(&state->H, state->params.d_base, state->params.hp_max);
    update_particle_radius(&state->V, state->params.d_base, state->params.hp_max);
}

void init_game_state(GameState* state) {
    // Copy default parameters
    state->params = DEFAULT_PARAMS;

    // Setup particles based on parameters
    setup_particles_from_params(state);

    // Initialize game state - start in setup mode
    state->time = 0.0;
    state->running = false;  // Keep for legacy compatibility
    state->game_over = false;
    state->winner = 0;
    state->sim_state = SIM_STATE_SETUP;  // Start in setup mode
}

void start_simulation(GameState* state) {
    // Reset time and setup particles with current parameters
    state->time = 0.0;
    setup_particles_from_params(state);

    // Start the simulation
    state->running = true;
    state->game_over = false;
    state->winner = 0;
    state->sim_state = SIM_STATE_RUNNING;
}

void reset_game_state(GameState* state) {
    if (state->sim_state == SIM_STATE_SETUP) {
        // If we're in setup mode, just reset the particles preview
        setup_particles_from_params(state);
    } else {
        // If simulation has started, reset to setup mode
        state->time = 0.0;
        setup_particles_from_params(state);
        state->running = false;
        state->game_over = false;
        state->winner = 0;
        state->sim_state = SIM_STATE_SETUP;
    }
}