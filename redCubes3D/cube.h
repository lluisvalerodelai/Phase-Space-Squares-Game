#ifndef CUBE_H
#define CUBE_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_HEALTH 20
#define MIN_SIZE 0.2f
#define MAX_SIZE 1.0f
#define BOUNDARY_SIZE 10.0f

typedef enum {
    RED_VERTICAL,   // Red on left/right sides (X faces)
    RED_HORIZONTAL  // Red on front/back sides (Z faces) 
} RedSideType;

typedef struct {
    Vector3 position;
    Vector3 velocity;
    float size;
    int health;
    RedSideType red_sides;
    bool alive;
    int collision_count;
} Cube;

typedef struct {
    Cube cube1;
    Cube cube2;
    bool paused;
    bool game_over;
    float simulation_speed;
    int total_collisions;
    float elapsed_time;
} GameState;

void cube_init(Cube* cube, Vector3 pos, Vector3 vel, RedSideType red_type);
void cube_update(Cube* cube, float dt);
void cube_handle_boundary_collision(Cube* cube);
bool cube_check_collision(Cube* a, Cube* b);
void cube_handle_cube_collision(Cube* a, Cube* b);
void cube_take_damage(Cube* cube, int damage);
float cube_get_size_from_health(int health);

void game_state_init(GameState* state);
void game_state_update(GameState* state, float dt);
void game_state_reset(GameState* state);

#endif