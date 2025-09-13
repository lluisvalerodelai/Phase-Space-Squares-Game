#include "square.h"
#include <math.h>
#include <stdio.h>

// Fast inverse square root approximation (Quake algorithm)
static float fast_inv_sqrt(float x) {
    float xhalf = 0.5f * x;
    union {
        float x;
        int i;
    } u;
    u.x = x;
    u.i = 0x5f3759df - (u.i >> 1);  // Magic number
    x = u.x * (1.5f - xhalf * u.x * u.x);  // Newton iteration
    return x;
}

void square_init(Square* square, Vector2 pos, Vector2 vel, RedSideType red_type, float boundary_width, float boundary_height) {
    square->position = pos;
    square->velocity = vel;
    square->health = MAX_HEALTH;
    square->size = square_get_size_from_health(MAX_HEALTH, boundary_width, boundary_height);
    square->red_sides = red_type;
    square->alive = true;
    square->collision_count = 0;
}

void square_update(Square* square, float dt, float boundary_width, float boundary_height, float target_speed, bool constant_speed_mode) {
    if (!square->alive) return;

		// update speed according to dt, which determines simulation speed, but actual velocity always stays constant
    square->position.x += square->velocity.x * dt;
    square->position.y += square->velocity.y * dt;
    
    square_handle_boundary_collision(square, boundary_width, boundary_height);
    
    // Enforce constant speed if enabled
    if (constant_speed_mode) {
        square_enforce_constant_speed(square, target_speed);
    }
}

void square_handle_boundary_collision(Square* square, float boundary_width, float boundary_height) {
    float half_size = square->size * 0.5f;
    
    // Left and right boundaries
    if (square->position.x - half_size <= 0 || square->position.x + half_size >= boundary_width) {
        square->velocity.x = -square->velocity.x;
        square->position.x = (square->position.x < boundary_width * 0.5f) ? 
                            half_size : boundary_width - half_size;
    }
    
    // Top and bottom boundaries
    if (square->position.y - half_size <= 0 || square->position.y + half_size >= boundary_height) {
        square->velocity.y = -square->velocity.y;
        square->position.y = (square->position.y < boundary_height * 0.5f) ? 
                            half_size : boundary_height - half_size;
    }
}

bool square_check_collision(Square* a, Square* b) {
    if (!a->alive || !b->alive) return false;
    
    float half_a = a->size * 0.5f;
    float half_b = b->size * 0.5f;
    
    return (fabsf(a->position.x - b->position.x) < half_a + half_b &&
            fabsf(a->position.y - b->position.y) < half_a + half_b);
}

void square_handle_square_collision(Square* a, Square* b, float target_speed, bool constant_speed_mode, float boundary_width, float boundary_height) {
    if (!square_check_collision(a, b)) return;
    
    if (constant_speed_mode) {
        // Reflect velocities while preserving speed
        Vector2 collision_normal = {
            b->position.x - a->position.x,
            b->position.y - a->position.y
        };
        collision_normal = vector2_normalize(collision_normal);
        
        // Reflect velocity A off the collision normal
        float dot_a = a->velocity.x * collision_normal.x + a->velocity.y * collision_normal.y;
        a->velocity.x = a->velocity.x - 2.0f * dot_a * collision_normal.x;
        a->velocity.y = a->velocity.y - 2.0f * dot_a * collision_normal.y;
        
        // Reflect velocity B off the collision normal (opposite direction)
        float dot_b = b->velocity.x * (-collision_normal.x) + b->velocity.y * (-collision_normal.y);
        b->velocity.x = b->velocity.x - 2.0f * dot_b * (-collision_normal.x);
        b->velocity.y = b->velocity.y - 2.0f * dot_b * (-collision_normal.y);
        
        // Enforce constant speed after reflection
        square_enforce_constant_speed(a, target_speed);
        square_enforce_constant_speed(b, target_speed);
    } else {
        // Original velocity exchange behavior
        Vector2 temp_vel = a->velocity;
        a->velocity = b->velocity;
        b->velocity = temp_vel;
    }
    
    // Separate overlapping squares
    Vector2 separation = {
        b->position.x - a->position.x,
        b->position.y - a->position.y
    };
    
    float distance_squared = vector2_magnitude_squared(separation);
    
    if (distance_squared > 0.0001f) {
        float inv_distance = fast_inv_sqrt(distance_squared);
        separation.x *= inv_distance;
        separation.y *= inv_distance;
        
        float distance = sqrtf(distance_squared);
        float overlap = (a->size + b->size) * 0.5f - distance;
        if (overlap > 0) {
            float push = overlap * 0.5f;
            a->position.x -= separation.x * push;
            a->position.y -= separation.y * push;
            b->position.x += separation.x * push;
            b->position.y += separation.y * push;
        }
    }
    
    // Determine damage based on collision direction and red sides
    Vector2 rel_vel = {
        a->velocity.x - b->velocity.x,
        a->velocity.y - b->velocity.y
    };
    
    bool a_deals_damage = false;
    bool b_deals_damage = false;
    
    // Square A damage logic
    if (a->red_sides == RED_VERTICAL && fabsf(rel_vel.x) > fabsf(rel_vel.y)) {
        a_deals_damage = true; // Collision is primarily horizontal, red vertical sides hit
    } else if (a->red_sides == RED_HORIZONTAL && fabsf(rel_vel.y) > fabsf(rel_vel.x)) {
        a_deals_damage = true; // Collision is primarily vertical, red horizontal sides hit
    }
    
    // Square B damage logic
    if (b->red_sides == RED_VERTICAL && fabsf(rel_vel.x) > fabsf(rel_vel.y)) {
        b_deals_damage = true;
    } else if (b->red_sides == RED_HORIZONTAL && fabsf(rel_vel.y) > fabsf(rel_vel.x)) {
        b_deals_damage = true;
    }
    
    if (a_deals_damage) {
        square_take_damage(b, 1, boundary_width, boundary_height);
    }
    if (b_deals_damage) {
        square_take_damage(a, 1, boundary_width, boundary_height);
    }
    
    a->collision_count++;
    b->collision_count++;
}

void square_take_damage(Square* square, int damage, float boundary_width, float boundary_height) {
    square->health -= damage;
    if (square->health <= 0) {
        square->health = 0;
        square->alive = false;
    }
    square->size = square_get_size_from_health(square->health, boundary_width, boundary_height);
}

float square_get_size_from_health(int health, float boundary_width, float boundary_height) {
    if (health <= 0) return MIN_SIZE;
    
    // Calculate size as 35% of the smaller boundary dimension as originally requested
    float base_size = (boundary_width < boundary_height ? boundary_width : boundary_height) * 0.35f;
    
    // Scale from MIN_SIZE to base_size based on health
    float min_size = base_size * 0.2f;  // Minimum is 20% of base size when almost dead
    return min_size + (base_size - min_size) * ((float)health / MAX_HEALTH);
}

void game_state_init(GameState* state) {
    // Initialize boundary size
    state->boundary_width = DEFAULT_BOUNDARY_WIDTH;
    state->boundary_height = DEFAULT_BOUNDARY_HEIGHT;
    
    square_init(&state->square1, 
                (Vector2){state->boundary_width * 0.25f, state->boundary_height * 0.5f}, 
                (Vector2){130.0f, 120.0f}, 
                RED_VERTICAL, state->boundary_width, state->boundary_height);
    
    square_init(&state->square2, 
                (Vector2){state->boundary_width * 0.75f, state->boundary_height * 0.5f}, 
                (Vector2){-130.0f, -120.0f}, 
                RED_HORIZONTAL, state->boundary_width, state->boundary_height);
    
    // Initialize constant speed parameters
    state->target_speed = 200.0f;  // Default constant speed
    state->constant_speed_mode = false;  // Disabled by default
    
    // Normalize initial velocities to target speed if constant speed mode is enabled
    if (state->constant_speed_mode) {
        square_enforce_constant_speed(&state->square1, state->target_speed);
        square_enforce_constant_speed(&state->square2, state->target_speed);
    }
    
    state->paused = false;
    state->game_over = false;
    state->simulation_speed = 1.0f;
    state->total_collisions = 0;
    state->elapsed_time = 0.0f;
}

void game_state_update(GameState* state, float dt) {
    if (state->paused || state->game_over) return;
    
    float adjusted_dt = dt * state->simulation_speed;
    state->elapsed_time += adjusted_dt;
    
    square_update(&state->square1, adjusted_dt, state->boundary_width, state->boundary_height, state->target_speed, state->constant_speed_mode);
    square_update(&state->square2, adjusted_dt, state->boundary_width, state->boundary_height, state->target_speed, state->constant_speed_mode);
    
    if (square_check_collision(&state->square1, &state->square2)) {
        square_handle_square_collision(&state->square1, &state->square2, state->target_speed, state->constant_speed_mode, state->boundary_width, state->boundary_height);
        state->total_collisions++;
    }
    
    // Check game over conditions
    if (!state->square1.alive && !state->square2.alive) {
        state->game_over = true;
    } else if (!state->square1.alive || !state->square2.alive) {
        state->game_over = true;
    }
}

void game_state_reset(GameState* state) {
    game_state_init(state);
}

// Helper functions for constant speed enforcement
float vector2_magnitude(Vector2 v) {
    return sqrtf(v.x * v.x + v.y * v.y);
}

// Optimized: Returns squared magnitude to avoid sqrt when only comparing distances
float vector2_magnitude_squared(Vector2 v) {
    return v.x * v.x + v.y * v.y;
}

Vector2 vector2_normalize(Vector2 v) {
    float mag_squared = vector2_magnitude_squared(v);
    if (mag_squared > 0.0001f) {  // Avoid division by zero
        float inv_mag = fast_inv_sqrt(mag_squared);
        return (Vector2){v.x * inv_mag, v.y * inv_mag};
    }
    return (Vector2){1.0f, 0.0f};  // Default direction if zero vector
}

// Optimized: Fast normalization using inverse sqrt
Vector2 vector2_normalize_fast(Vector2 v) {
    float mag_squared = vector2_magnitude_squared(v);
    if (mag_squared > 0.0001f) {
        float inv_mag = fast_inv_sqrt(mag_squared);
        return (Vector2){v.x * inv_mag, v.y * inv_mag};
    }
    return (Vector2){1.0f, 0.0f};
}

void square_enforce_constant_speed(Square* square, float target_speed) {
    if (!square->alive) return;
    
    // Optimized: Use squared magnitude and fast inverse sqrt to avoid redundant calculations
    float mag_squared = vector2_magnitude_squared(square->velocity);
    if (mag_squared > 0.0001f) {  // Avoid division by zero
        float inv_mag = fast_inv_sqrt(mag_squared);
        square->velocity.x = square->velocity.x * inv_mag * target_speed;
        square->velocity.y = square->velocity.y * inv_mag * target_speed;
    }
}
