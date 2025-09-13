#ifndef UI_H
#define UI_H

#include "oscillator.h"
#include "analysis.h"
#include "raylib.h"

typedef enum {
    UI_MODE_NORMAL,
    UI_MODE_PARAMETER_EDIT,
    UI_MODE_PHASE_PORTRAIT,
    UI_MODE_STATISTICS
} UIMode;

typedef enum {
    PARAM_L,
    PARAM_K_WALL,
    PARAM_K_INT,
    PARAM_D_BASE,
    PARAM_HP_MAX,
    PARAM_ALPHA,
    PARAM_M,
    PARAM_DT,
    PARAM_COUNT
} ParameterID;

typedef struct {
    UIMode mode;
    ParameterID selected_param;
    bool show_help;
    bool recording_trajectory;
    char status_message[256];
    double status_message_time;
} UIState;

typedef struct {
    const char* name;
    double* value_ptr;
    double min_value;
    double max_value;
    double step_size;
    const char* description;
} ParameterInfo;

// UI state management
void init_ui_state(UIState* ui_state);
void update_ui_state(UIState* ui_state, double dt);

// Parameter editing
void setup_parameter_info(ParameterInfo params[], GameState* game_state);
void handle_parameter_input(UIState* ui_state, GameState* game_state, ParameterInfo params[]);
void adjust_parameter(ParameterInfo* param, double multiplier);

// UI rendering
void draw_parameter_editor(const UIState* ui_state, const ParameterInfo params[]);
void draw_statistics_panel(const SimulationStats* stats, const GameState* state);
void draw_extended_info_panel(const GameState* state, const SimulationStats* stats, float speed_multiplier);
void draw_status_message(const UIState* ui_state);

// Mode switching
void switch_ui_mode(UIState* ui_state, UIMode new_mode);

// Presets
void apply_preset_default(GameState* state);
void apply_preset_high_energy(GameState* state);
void apply_preset_low_damping(GameState* state);
void apply_preset_asymmetric(GameState* state);

#endif // UI_H