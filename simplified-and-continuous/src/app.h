#ifndef APP_H
#define APP_H

#include "oscillator.h"
#include "analysis.h"
#include "graphics.h"
#include "slider.h"
#include "graph.h"
#include "raylib.h"
#include <stdbool.h>

typedef enum {
    APP_MODE_NORMAL,
    APP_MODE_PARAMETER_EDIT,
    APP_MODE_STATISTICS
} AppUIMode;

typedef struct {
    float speed_multiplier;
    AppUIMode ui_mode;
    bool recording_trajectory;
    bool show_help;
    char status_message[256];
    double status_message_time;
    SliderPanel slider_panel;
    HPGraph hp_graph;
    ExportDialog export_dialog;
    bool show_hp_graph;
} AppState;

// Application management
void init_app_state(AppState* app_state, GameState* game_state);
void update_app_state(AppState* app_state, double dt);

// Input handling
void handle_input(GameState* game_state, AppState* app_state, TrajectoryRecorder* recorder, SimulationStats* stats);

// Rendering
void render_app_frame(const GameState* state, const AppState* app_state, const SimulationStats* stats);

// Status messages
void show_status_message(AppState* app_state, const char* message, double duration);

// UI drawing functions
void draw_app_status_message(const AppState* app_state);

#endif // APP_H