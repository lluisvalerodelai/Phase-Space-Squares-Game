#include "ui.h"
#include "graphics.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

void init_ui_state(UIState* ui_state) {
    ui_state->mode = UI_MODE_NORMAL;
    ui_state->selected_param = PARAM_L;
    ui_state->show_help = false;
    ui_state->recording_trajectory = false;
    ui_state->status_message[0] = '\0';
    ui_state->status_message_time = 0.0;
}

void update_ui_state(UIState* ui_state, double dt) {
    // Fade out status messages
    if (ui_state->status_message_time > 0) {
        ui_state->status_message_time -= dt;
        if (ui_state->status_message_time <= 0) {
            ui_state->status_message[0] = '\0';
        }
    }
}

void setup_parameter_info(ParameterInfo params[], GameState* game_state) {
    params[PARAM_L] = (ParameterInfo){
        "Line Length (L)", &game_state->params.L, 1.0, 50.0, 0.5,
        "Length of the oscillation domain"
    };
    params[PARAM_K_WALL] = (ParameterInfo){
        "Wall Stiffness (k_wall)", &game_state->params.k_wall, 0.1, 50.0, 0.5,
        "Restoring force strength from walls"
    };
    params[PARAM_K_INT] = (ParameterInfo){
        "Interaction Stiffness (k_int)", &game_state->params.k_int, 1.0, 100.0, 1.0,
        "Repulsion force between particles"
    };
    params[PARAM_D_BASE] = (ParameterInfo){
        "Base Radius (d_base)", &game_state->params.d_base, 0.1, 2.0, 0.05,
        "Base interaction radius at full health"
    };
    params[PARAM_HP_MAX] = (ParameterInfo){
        "Max Health (hp_max)", &game_state->params.hp_max, 10.0, 500.0, 10.0,
        "Maximum health points"
    };
    params[PARAM_ALPHA] = (ParameterInfo){
        "Damage Rate (alpha)", &game_state->params.alpha, 0.1, 20.0, 0.2,
        "Damage dealing rate coefficient"
    };
    params[PARAM_M] = (ParameterInfo){
        "Mass (m)", &game_state->params.m, 0.1, 10.0, 0.1,
        "Particle mass"
    };
    params[PARAM_DT] = (ParameterInfo){
        "Time Step (dt)", &game_state->params.dt, 0.0001, 0.01, 0.0001,
        "Numerical integration step size"
    };
}

void handle_parameter_input(UIState* ui_state, GameState* game_state, ParameterInfo params[]) {
    // Navigate parameters
    if (IsKeyPressed(KEY_UP)) {
        ui_state->selected_param = (ui_state->selected_param - 1 + PARAM_COUNT) % PARAM_COUNT;
    }
    if (IsKeyPressed(KEY_DOWN)) {
        ui_state->selected_param = (ui_state->selected_param + 1) % PARAM_COUNT;
    }

    // Adjust selected parameter
    ParameterInfo* current_param = &params[ui_state->selected_param];

    if (IsKeyPressed(KEY_LEFT) || IsKeyDown(KEY_LEFT)) {
        adjust_parameter(current_param, -1.0);
        reset_game_state(game_state); // Apply changes
        snprintf(ui_state->status_message, sizeof(ui_state->status_message),
                "Decreased %s to %.3f", current_param->name, *current_param->value_ptr);
        ui_state->status_message_time = 2.0;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyDown(KEY_RIGHT)) {
        adjust_parameter(current_param, 1.0);
        reset_game_state(game_state); // Apply changes
        snprintf(ui_state->status_message, sizeof(ui_state->status_message),
                "Increased %s to %.3f", current_param->name, *current_param->value_ptr);
        ui_state->status_message_time = 2.0;
    }

    // Fine adjustment with shift
    if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) {
        if (IsKeyPressed(KEY_LEFT)) {
            adjust_parameter(current_param, -0.1);
            reset_game_state(game_state);
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            adjust_parameter(current_param, 0.1);
            reset_game_state(game_state);
        }
    }
}

void adjust_parameter(ParameterInfo* param, double multiplier) {
    double new_value = *param->value_ptr + param->step_size * multiplier;

    // Clamp to valid range
    if (new_value < param->min_value) {
        new_value = param->min_value;
    }
    if (new_value > param->max_value) {
        new_value = param->max_value;
    }

    *param->value_ptr = new_value;
}

void draw_parameter_editor(const UIState* ui_state, const ParameterInfo params[]) {
    int panel_x = SCREEN_WIDTH - 400;
    int panel_y = 50;
    int panel_width = 380;
    int panel_height = 400;

    // Background panel
    DrawRectangle(panel_x, panel_y, panel_width, panel_height, (Color){240, 240, 240, 230});
    DrawRectangleLines(panel_x, panel_y, panel_width, panel_height, BLACK);

    // Title
    DrawText("Parameter Editor", panel_x + 10, panel_y + 10, 18, BLACK);
    DrawText("Use UP/DOWN to select, LEFT/RIGHT to adjust", panel_x + 10, panel_y + 35, 12, DARKGRAY);

    // Parameter list
    int item_y = panel_y + 60;
    int line_height = 35;

    for (int i = 0; i < PARAM_COUNT; i++) {
        Color text_color = BLACK;
        Color bg_color = RAYWHITE;

        if (i == ui_state->selected_param) {
            bg_color = (Color){200, 200, 255, 180};
            text_color = DARKBLUE;
            DrawRectangle(panel_x + 5, item_y - 2, panel_width - 10, line_height - 5, bg_color);
        }

        // Parameter name and value
        char param_text[128];
        snprintf(param_text, sizeof(param_text), "%.10s: %.3f",
                params[i].name, *params[i].value_ptr);
        DrawText(param_text, panel_x + 10, item_y, 14, text_color);

        // Range info
        char range_text[64];
        snprintf(range_text, sizeof(range_text), "[%.1f - %.1f]",
                params[i].min_value, params[i].max_value);
        DrawText(range_text, panel_x + 10, item_y + 16, 10, GRAY);

        item_y += line_height;
    }

    // Selected parameter description
    if (ui_state->selected_param < PARAM_COUNT) {
        int desc_y = panel_y + panel_height - 60;
        DrawText("Description:", panel_x + 10, desc_y, 12, DARKGRAY);
        DrawText(params[ui_state->selected_param].description,
                panel_x + 10, desc_y + 15, 11, BLACK);
    }
}

void draw_statistics_panel(const SimulationStats* stats, const GameState* state) {
    int panel_x = 20;
    int panel_y = 200;
    int line_height = 18;
    int y = panel_y;

    DrawText("=== STATISTICS ===", panel_x, y, 16, DARKBLUE);
    y += 25;

    char stat_text[128];

    snprintf(stat_text, sizeof(stat_text), "Collision time: %.2fs (%.1f%%)",
            stats->collision_time_total, (stats->collision_time_total / state->time) * 100);
    DrawText(stat_text, panel_x, y, 12, BLACK);
    y += line_height;

    snprintf(stat_text, sizeof(stat_text), "H territory: %.2fs, V territory: %.2fs",
            stats->collision_time_h_territory, stats->collision_time_v_territory);
    DrawText(stat_text, panel_x, y, 12, BLACK);
    y += line_height;

    snprintf(stat_text, sizeof(stat_text), "Max velocities: H=%.2f, V=%.2f",
            stats->max_velocity_h, stats->max_velocity_v);
    DrawText(stat_text, panel_x, y, 12, BLACK);
    y += line_height;

    snprintf(stat_text, sizeof(stat_text), "Total damage: H=%.1f, V=%.1f",
            stats->total_damage_h, stats->total_damage_v);
    DrawText(stat_text, panel_x, y, 12, BLACK);
    y += line_height;

    double energy = calculate_kinetic_energy(state);
    snprintf(stat_text, sizeof(stat_text), "Kinetic energy: %.3f", energy);
    DrawText(stat_text, panel_x, y, 12, BLACK);
}

void draw_extended_info_panel(const GameState* state, const SimulationStats* stats, float speed_multiplier) {
    int panel_x = 20;
    int panel_y = 100;
    int line_height = 20;

    char info[256];

    // Time and speed
    sprintf(info, "Time: %.2f | Speed: %.1fx", state->time, speed_multiplier);
    DrawText(info, panel_x, panel_y, 16, BLACK);

    // Positions and velocities
    sprintf(info, "H: x=%.3f v=%.3f hp=%.1f r=%.3f",
            state->H.x, state->H.v, state->H.hp, state->H.radius);
    DrawText(info, panel_x, panel_y + line_height, 16, RED);

    sprintf(info, "V: x=%.3f v=%.3f hp=%.1f r=%.3f",
            state->V.x, state->V.v, state->V.hp, state->V.radius);
    DrawText(info, panel_x, panel_y + 2 * line_height, 16, BLUE);

    // Game state
    if (state->game_over) {
        if (state->winner == 1) {
            DrawText("GAME OVER - H WINS!", panel_x, panel_y + 4 * line_height, 20, RED);
        } else if (state->winner == 2) {
            DrawText("GAME OVER - V WINS!", panel_x, panel_y + 4 * line_height, 20, BLUE);
        }
    } else if (!state->running) {
        DrawText("PAUSED", panel_x, panel_y + 4 * line_height, 20, ORANGE);
    }

    // Collision status
    if (particles_interacting(&state->H, &state->V)) {
        bool in_h_territory = collision_in_h_territory(&state->H, &state->V, state->params.L);
        if (in_h_territory) {
            DrawText("COLLISION IN H TERRITORY - H DEALS DAMAGE!",
                     panel_x, panel_y + 5 * line_height, 16, RED);
        } else {
            DrawText("COLLISION IN V TERRITORY - V DEALS DAMAGE!",
                     panel_x, panel_y + 5 * line_height, 16, BLUE);
        }
    }
}

void draw_status_message(const UIState* ui_state) {
    if (ui_state->status_message[0] != '\0' && ui_state->status_message_time > 0) {
        int msg_x = SCREEN_WIDTH / 2 - 150;
        int msg_y = SCREEN_HEIGHT - 100;

        // Background
        DrawRectangle(msg_x - 10, msg_y - 5, 300, 30, (Color){255, 255, 0, 200});
        DrawRectangleLines(msg_x - 10, msg_y - 5, 300, 30, ORANGE);

        // Message
        DrawText(ui_state->status_message, msg_x, msg_y, 16, BLACK);
    }
}

void switch_ui_mode(UIState* ui_state, UIMode new_mode) {
    ui_state->mode = new_mode;

    switch (new_mode) {
        case UI_MODE_NORMAL:
            strcpy(ui_state->status_message, "Normal mode");
            break;
        case UI_MODE_PARAMETER_EDIT:
            strcpy(ui_state->status_message, "Parameter edit mode - Use arrows to adjust");
            break;
        case UI_MODE_PHASE_PORTRAIT:
            strcpy(ui_state->status_message, "Phase portrait mode");
            break;
        case UI_MODE_STATISTICS:
            strcpy(ui_state->status_message, "Statistics mode");
            break;
    }
    ui_state->status_message_time = 3.0;
}

// Preset configurations
void apply_preset_default(GameState* state) {
    state->params.L = 10.0;
    state->params.k_wall = 5.0;
    state->params.k_int = 20.0;
    state->params.d_base = 0.5;
    state->params.hp_max = 100.0;
    state->params.alpha = 2.0;
    state->params.m = 1.0;
    state->params.dt = 0.001;
}

void apply_preset_high_energy(GameState* state) {
    state->params.L = 10.0;
    state->params.k_wall = 10.0;    // Higher wall forces
    state->params.k_int = 50.0;     // Stronger repulsion
    state->params.d_base = 0.3;     // Smaller radius
    state->params.hp_max = 200.0;   // More health
    state->params.alpha = 5.0;      // Higher damage
    state->params.m = 0.5;          // Lower mass (higher acceleration)
    state->params.dt = 0.0005;      // Smaller timestep for stability
}

void apply_preset_low_damping(GameState* state) {
    state->params.L = 15.0;         // Larger domain
    state->params.k_wall = 2.0;     // Weaker walls
    state->params.k_int = 10.0;     // Weaker interaction
    state->params.d_base = 0.8;     // Larger radius
    state->params.hp_max = 300.0;   // Much more health
    state->params.alpha = 0.5;      // Very low damage
    state->params.m = 2.0;          // Higher mass
    state->params.dt = 0.001;
}

void apply_preset_asymmetric(GameState* state) {
    // This creates different initial conditions for asymmetric behavior
    apply_preset_default(state);
    state->params.L = 12.0;         // Slightly larger
    state->params.alpha = 3.0;      // Higher damage rate
    // Could modify initial positions in main.c for true asymmetry
}