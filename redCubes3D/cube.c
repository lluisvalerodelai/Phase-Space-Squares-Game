#include "cube.h"
#include <math.h>
#include <stdio.h>

void cube_init(Cube* cube, Vector3 pos, Vector3 vel, RedSideType red_type) {
    cube->position = pos;
    cube->velocity = vel;
    cube->health = MAX_HEALTH;
    cube->size = MAX_SIZE;
    cube->red_sides = red_type;
    cube->alive = true;
    cube->collision_count = 0;
}

void cube_update(Cube* cube, float dt) {
    if (!cube->alive) return;
    
    cube->position.x += cube->velocity.x * dt;
    cube->position.y += cube->velocity.y * dt;
    cube->position.z += cube->velocity.z * dt;
    
    cube_handle_boundary_collision(cube);
}

void cube_handle_boundary_collision(Cube* cube) {
    float half_size = cube->size * 0.5f;
    float boundary = BOUNDARY_SIZE * 0.5f;
    
    if (cube->position.x - half_size <= -boundary || cube->position.x + half_size >= boundary) {
        cube->velocity.x = -cube->velocity.x;
        cube->position.x = (cube->position.x < 0) ? -boundary + half_size : boundary - half_size;
    }
    
    if (cube->position.y - half_size <= -boundary || cube->position.y + half_size >= boundary) {
        cube->velocity.y = -cube->velocity.y;
        cube->position.y = (cube->position.y < 0) ? -boundary + half_size : boundary - half_size;
    }
    
    if (cube->position.z - half_size <= -boundary || cube->position.z + half_size >= boundary) {
        cube->velocity.z = -cube->velocity.z;
        cube->position.z = (cube->position.z < 0) ? -boundary + half_size : boundary - half_size;
    }
}

bool cube_check_collision(Cube* a, Cube* b) {
    if (!a->alive || !b->alive) return false;
    
    float half_a = a->size * 0.5f;
    float half_b = b->size * 0.5f;
    
    return (fabsf(a->position.x - b->position.x) < half_a + half_b &&
            fabsf(a->position.y - b->position.y) < half_a + half_b &&
            fabsf(a->position.z - b->position.z) < half_a + half_b);
}

void cube_handle_cube_collision(Cube* a, Cube* b) {
    if (!cube_check_collision(a, b)) return;
    
    Vector3 temp_vel = a->velocity;
    a->velocity = b->velocity;
    b->velocity = temp_vel;
    
    Vector3 separation = {
        b->position.x - a->position.x,
        b->position.y - a->position.y,
        b->position.z - a->position.z
    };
    
    float distance = sqrtf(separation.x * separation.x + 
                          separation.y * separation.y + 
                          separation.z * separation.z);
    
    if (distance > 0) {
        separation.x /= distance;
        separation.y /= distance;
        separation.z /= distance;
        
        float overlap = (a->size + b->size) * 0.5f - distance;
        if (overlap > 0) {
            float push = overlap * 0.5f;
            a->position.x -= separation.x * push;
            a->position.y -= separation.y * push;
            a->position.z -= separation.z * push;
            b->position.x += separation.x * push;
            b->position.y += separation.y * push;
            b->position.z += separation.z * push;
        }
    }
    
    Vector3 rel_vel = {
        a->velocity.x - b->velocity.x,
        a->velocity.y - b->velocity.y,
        a->velocity.z - b->velocity.z
    };
    
    bool a_deals_damage = false;
    bool b_deals_damage = false;
    
    if (a->red_sides == RED_VERTICAL && fabsf(rel_vel.x) > fabsf(rel_vel.y) && fabsf(rel_vel.x) > fabsf(rel_vel.z)) {
        a_deals_damage = true;
    } else if (a->red_sides == RED_HORIZONTAL && fabsf(rel_vel.z) > fabsf(rel_vel.x) && fabsf(rel_vel.z) > fabsf(rel_vel.y)) {
        a_deals_damage = true;
    }
    
    if (b->red_sides == RED_VERTICAL && fabsf(rel_vel.x) > fabsf(rel_vel.y) && fabsf(rel_vel.x) > fabsf(rel_vel.z)) {
        b_deals_damage = true;
    } else if (b->red_sides == RED_HORIZONTAL && fabsf(rel_vel.z) > fabsf(rel_vel.x) && fabsf(rel_vel.z) > fabsf(rel_vel.y)) {
        b_deals_damage = true;
    }
    
    if (a_deals_damage) {
        cube_take_damage(b, 1);
    }
    if (b_deals_damage) {
        cube_take_damage(a, 1);
    }
    
    a->collision_count++;
    b->collision_count++;
}

void cube_take_damage(Cube* cube, int damage) {
    cube->health -= damage;
    if (cube->health <= 0) {
        cube->health = 0;
        cube->alive = false;
    }
    cube->size = cube_get_size_from_health(cube->health);
}

float cube_get_size_from_health(int health) {
    if (health <= 0) return MIN_SIZE;
    return MIN_SIZE + (MAX_SIZE - MIN_SIZE) * ((float)health / MAX_HEALTH);
}

void game_state_init(GameState* state) {
    cube_init(&state->cube1, (Vector3){-2.0f, 0.0f, 0.0f}, (Vector3){3.0f, 2.0f, 1.5f}, RED_VERTICAL);
    cube_init(&state->cube2, (Vector3){2.0f, 0.0f, 0.0f}, (Vector3){-2.5f, 1.5f, -2.0f}, RED_HORIZONTAL);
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
    
    cube_update(&state->cube1, adjusted_dt);
    cube_update(&state->cube2, adjusted_dt);
    
    if (cube_check_collision(&state->cube1, &state->cube2)) {
        cube_handle_cube_collision(&state->cube1, &state->cube2);
        state->total_collisions++;
    }
    
    if (!state->cube1.alive && !state->cube2.alive) {
        state->game_over = true;
    } else if (!state->cube1.alive || !state->cube2.alive) {
        state->game_over = true;
    }
}

void game_state_reset(GameState* state) {
    game_state_init(state);
}