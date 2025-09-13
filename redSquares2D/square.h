#ifndef SQUARE_H
#define SQUARE_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_HEALTH 20
#define MIN_SIZE 10.0f
#define MAX_SIZE 50.0f
#define DEFAULT_BOUNDARY_WIDTH 400.0f
#define DEFAULT_BOUNDARY_HEIGHT 300.0f
#define MIN_BOUNDARY_WIDTH 200.0f
#define MIN_BOUNDARY_HEIGHT 200.0f
#define MAX_BOUNDARY_WIDTH 1400.0f
#define MAX_BOUNDARY_HEIGHT 1000.0f

typedef enum {
    RED_VERTICAL,   // Red on left/right sides
    RED_HORIZONTAL  // Red on top/bottom sides
} RedSideType;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    float size;
    int health;
    RedSideType red_sides;
    bool alive;
    int collision_count;
} Square;

typedef struct {
    Square square1;
    Square square2;
    bool paused;
    bool game_over;
    float simulation_speed;
    int total_collisions;
    float elapsed_time;
    float boundary_width;
    float boundary_height;
    float target_speed;
    bool constant_speed_mode;
} GameState;

void square_init(Square* square, Vector2 pos, Vector2 vel, RedSideType red_type, float boundary_width, float boundary_height);
void square_update(Square* square, float dt, float boundary_width, float boundary_height, float target_speed, bool constant_speed_mode);
void square_handle_boundary_collision(Square* square, float boundary_width, float boundary_height);
bool square_check_collision(Square* a, Square* b);
void square_handle_square_collision(Square* a, Square* b, float target_speed, bool constant_speed_mode, float boundary_width, float boundary_height);
void square_take_damage(Square* square, int damage, float boundary_width, float boundary_height);
float square_get_size_from_health(int health, float boundary_width, float boundary_height);
void square_enforce_constant_speed(Square* square, float target_speed);
Vector2 vector2_normalize(Vector2 v);
Vector2 vector2_normalize_fast(Vector2 v);
float vector2_magnitude(Vector2 v);
float vector2_magnitude_squared(Vector2 v);

void game_state_init(GameState* state);
void game_state_update(GameState* state, float dt);
void game_state_reset(GameState* state);

#endif
