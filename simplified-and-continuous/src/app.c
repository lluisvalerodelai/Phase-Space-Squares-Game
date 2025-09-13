#include "app.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void init_app_state(AppState* app_state, GameState* game_state) {
    app_state->speed_multiplier = 1.0f;
    app_state->ui_mode = APP_MODE_NORMAL;
    app_state->recording_trajectory = false;
    app_state->show_help = false;
    app_state->status_message[0] = '\0';
    app_state->status_message_time = 0.0;
    app_state->show_hp_graph = false;

    // Initialize slider panel and HP graph
    init_slider_panel(&app_state->slider_panel, game_state);
    init_hp_graph(&app_state->hp_graph, 50); // Sample every 50 steps
    update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
    init_export_dialog(&app_state->export_dialog);
}

void update_app_state(AppState* app_state, double dt) {
    // Fade out status messages
    if (app_state->status_message_time > 0) {
        app_state->status_message_time -= dt;
        if (app_state->status_message_time <= 0) {
            app_state->status_message[0] = '\0';
        }
    }

    // Update export dialog
    update_export_dialog(&app_state->export_dialog, &app_state->hp_graph);
}

void handle_input(GameState* game_state, AppState* app_state, TrajectoryRecorder* recorder, SimulationStats* stats) {
    // Toggle pause/resume or start simulation
    if (IsKeyPressed(KEY_SPACE)) {
        if (game_state->sim_state == SIM_STATE_SETUP) {
            // Start simulation from setup mode
            start_simulation(game_state);
            reset_hp_graph(&app_state->hp_graph);
            update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
            show_status_message(app_state, "Simulation started!", 2.0);
        } else if (game_state->sim_state == SIM_STATE_RUNNING) {
            // Pause simulation
            game_state->running = false;
            game_state->sim_state = SIM_STATE_PAUSED;
            show_status_message(app_state, "Simulation paused", 2.0);
        } else if (game_state->sim_state == SIM_STATE_PAUSED) {
            // Resume simulation
            game_state->running = true;
            game_state->sim_state = SIM_STATE_RUNNING;
            show_status_message(app_state, "Simulation resumed", 2.0);
        }
    }

    // Reset simulation
    if (IsKeyPressed(KEY_R)) {
        reset_game_state(game_state);
        reset_hp_graph(&app_state->hp_graph);
        show_status_message(app_state, "Simulation reset", 2.0);
    }

    // Speed controls
    if (IsKeyPressed(KEY_KP_ADD) || IsKeyPressed(KEY_EQUAL)) {
        app_state->speed_multiplier *= 10.0f;
        if (app_state->speed_multiplier > 100.0f) {
            app_state->speed_multiplier = 100.0f;
        }
        char msg[64];
        snprintf(msg, sizeof(msg), "Speed: %.1fx", app_state->speed_multiplier);
        show_status_message(app_state, msg, 2.0);
    }

    if (IsKeyPressed(KEY_KP_SUBTRACT) || IsKeyPressed(KEY_MINUS)) {
        app_state->speed_multiplier *= 0.1f;
        if (app_state->speed_multiplier < 0.01f) {
            app_state->speed_multiplier = 0.01f;
        }
        char msg[64];
        snprintf(msg, sizeof(msg), "Speed: %.1fx", app_state->speed_multiplier);
        show_status_message(app_state, msg, 2.0);
    }

    // Reset speed to normal
    if (IsKeyPressed(KEY_ZERO)) {
        app_state->speed_multiplier = 1.0f;
        show_status_message(app_state, "Speed reset to 1x", 2.0);
    }

    // Toggle help
    if (IsKeyPressed(KEY_H)) {
        app_state->show_help = !app_state->show_help;
    }

    // UI Mode switching
    if (IsKeyPressed(KEY_TAB)) {
        app_state->ui_mode = (app_state->ui_mode + 1) % 3;
        switch (app_state->ui_mode) {
            case APP_MODE_NORMAL:
                show_status_message(app_state, "Normal mode", 2.0);
                break;
            case APP_MODE_PARAMETER_EDIT:
                show_status_message(app_state, "Parameter edit mode", 2.0);
                break;
            case APP_MODE_STATISTICS:
                show_status_message(app_state, "Statistics mode", 2.0);
                break;
        }
    }

    // Recording controls
    if (IsKeyPressed(KEY_F1)) {
        if (!app_state->recording_trajectory) {
            time_t now = time(NULL);
            char filename[256];
            strftime(filename, sizeof(filename), "trajectory_%Y%m%d_%H%M%S.csv", localtime(&now));
            start_recording(recorder, filename);
            app_state->recording_trajectory = true;
            char msg[256];
            snprintf(msg, sizeof(msg), "Started recording to %s", filename);
            show_status_message(app_state, msg, 3.0);
        } else {
            stop_recording(recorder);
            app_state->recording_trajectory = false;
            show_status_message(app_state, "Stopped recording", 2.0);
        }
    }

    // Export controls
    if (IsKeyPressed(KEY_F2)) {
        time_t now = time(NULL);
        char filename[256];
        strftime(filename, sizeof(filename), "report_%Y%m%d_%H%M%S.txt", localtime(&now));
        export_final_report(game_state, stats, filename);
        char msg[256];
        snprintf(msg, sizeof(msg), "Exported report to %s", filename);
        show_status_message(app_state, msg, 3.0);
    }

    // Preset controls
    if (IsKeyPressed(KEY_F5)) {
        apply_preset_default(game_state);
        reset_game_state(game_state);
        update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
        show_status_message(app_state, "Applied default preset", 2.0);
    }
    if (IsKeyPressed(KEY_F6)) {
        apply_preset_high_energy(game_state);
        reset_game_state(game_state);
        update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
        show_status_message(app_state, "Applied high energy preset", 2.0);
    }
    if (IsKeyPressed(KEY_F7)) {
        apply_preset_low_damping(game_state);
        reset_game_state(game_state);
        update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
        show_status_message(app_state, "Applied low damping preset", 2.0);
    }

    // Toggle HP graph display
    if (IsKeyPressed(KEY_G)) {
        app_state->show_hp_graph = !app_state->show_hp_graph;
        show_status_message(app_state, app_state->show_hp_graph ? "HP Graph ON" : "HP Graph OFF", 2.0);
    }

    // Handle slider interactions
    Vector2 mouse_pos = GetMousePosition();
    bool mouse_pressed = IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    if (update_slider_panel(&app_state->slider_panel, mouse_pos, mouse_pressed)) {
        // Parameters changed, update HP graph scale if max_hp changed
        update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
        // Update particle positions in setup mode
        if (game_state->sim_state == SIM_STATE_SETUP) {
            setup_particles_from_params(game_state);
        }
    }

    // Handle slider panel buttons
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        // Reset button
        Rectangle reset_btn = {830, 480, 60, 30};
        if (CheckCollisionPointRec(mouse_pos, reset_btn)) {
            apply_preset_default(game_state);
            init_slider_panel(&app_state->slider_panel, game_state);
            update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
            reset_parameters_changed_flag(&app_state->slider_panel);
            // Reset to setup mode
            game_state->sim_state = SIM_STATE_SETUP;
            setup_particles_from_params(game_state);
            show_status_message(app_state, "Parameters reset to defaults", 2.0);
        }

        // Apply button (restart simulation with new parameters)
        if (app_state->slider_panel.parameters_changed) {
            Rectangle apply_btn = {900, 480, 60, 30};
            if (CheckCollisionPointRec(mouse_pos, apply_btn)) {
                reset_game_state(game_state);
                reset_hp_graph(&app_state->hp_graph);
                update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
                reset_parameters_changed_flag(&app_state->slider_panel);
                show_status_message(app_state, "Applied new parameters", 2.0);
            }
        }

        // Start simulation button (only shown in setup mode)
        if (game_state->sim_state == SIM_STATE_SETUP) {
            Rectangle start_btn = {970, 480, 80, 30};
            if (CheckCollisionPointRec(mouse_pos, start_btn)) {
                start_simulation(game_state);
                reset_hp_graph(&app_state->hp_graph);
                update_hp_graph_scale(&app_state->hp_graph, game_state->params.hp_max);
                show_status_message(app_state, "Simulation started!", 2.0);
            }
        }
    }

    // Check for game over and show export dialog
    static bool was_game_over = false;
    if (game_state->game_over && !was_game_over) {
        // Game just ended, show export dialog
        time_t now = time(NULL);
        char filename[256];
        strftime(filename, sizeof(filename), "hp_graph_%Y%m%d_%H%M%S", localtime(&now));
        show_export_dialog(&app_state->export_dialog, filename);
        was_game_over = true;
    }
    if (!game_state->game_over) {
        was_game_over = false;
    }
}

void render_app_frame(const GameState* state, const AppState* app_state, const SimulationStats* stats) {
    BeginDrawing();

    draw_background();

    RenderParams render = calculate_render_params(state->params.L);

    draw_territories(&render);
    draw_particle(&state->H, RED, &render);
    draw_particle(&state->V, BLUE, &render);
    draw_health_bars(state);

    // Always draw parameter sliders (integrated into main window)
    draw_slider_panel(&app_state->slider_panel);

    // Draw start button if in setup mode
    draw_start_button(state->sim_state == SIM_STATE_SETUP);

    // Draw HP graph if enabled
    if (app_state->show_hp_graph) {
        Rectangle graph_bounds = {50, 500, 760, 250};
        draw_hp_graph(&app_state->hp_graph, graph_bounds);
    }

    // Draw UI based on current mode
    switch (app_state->ui_mode) {
        case APP_MODE_NORMAL:
            draw_info_panel(state, app_state->speed_multiplier);
            draw_controls_help();
            break;
        case APP_MODE_PARAMETER_EDIT:
            draw_extended_info_panel(state, stats, app_state->speed_multiplier);
            DrawText("Use sliders to adjust parameters ->", 400, 300, 16, PURPLE);
            DrawText("Click Apply to restart with new params", 400, 320, 16, DARKPURPLE);
            break;
        case APP_MODE_STATISTICS:
            draw_extended_info_panel(state, stats, app_state->speed_multiplier);
            draw_statistics_panel(stats, state);
            break;
    }

    draw_app_status_message(app_state);

    // Recording indicator
    if (app_state->recording_trajectory) {
        DrawCircle(SCREEN_WIDTH - 30, 30, 8, RED);
        DrawText("REC", SCREEN_WIDTH - 50, 50, 12, RED);
    }

    // UI mode indicator
    const char* mode_text = "";
    Color mode_color = BLACK;
    switch (app_state->ui_mode) {
        case APP_MODE_NORMAL:
            mode_text = "NORMAL";
            mode_color = DARKGREEN;
            break;
        case APP_MODE_PARAMETER_EDIT:
            mode_text = "EDIT";
            mode_color = ORANGE;
            break;
        case APP_MODE_STATISTICS:
            mode_text = "STATS";
            mode_color = BLUE;
            break;
    }
    DrawText(mode_text, SCREEN_WIDTH - 100, SCREEN_HEIGHT - 30, 16, mode_color);

    // Simulation state indicator
    const char* sim_state_text = "";
    Color sim_state_color = BLACK;
    switch (state->sim_state) {
        case SIM_STATE_SETUP:
            sim_state_text = "SETUP - Press SPACE or START button";
            sim_state_color = ORANGE;
            break;
        case SIM_STATE_RUNNING:
            sim_state_text = "RUNNING";
            sim_state_color = GREEN;
            break;
        case SIM_STATE_PAUSED:
            sim_state_text = "PAUSED";
            sim_state_color = YELLOW;
            break;
        case SIM_STATE_GAME_OVER:
            sim_state_text = "GAME OVER";
            sim_state_color = RED;
            break;
    }
    DrawText(sim_state_text, 20, SCREEN_HEIGHT - 60, 16, sim_state_color);

    // Draw export dialog (overlays everything else)
    draw_export_dialog(&app_state->export_dialog);

    EndDrawing();
}

void show_status_message(AppState* app_state, const char* message, double duration) {
    strncpy(app_state->status_message, message, sizeof(app_state->status_message) - 1);
    app_state->status_message[sizeof(app_state->status_message) - 1] = '\0';
    app_state->status_message_time = duration;
}

void draw_app_status_message(const AppState* app_state) {
    if (app_state->status_message[0] != '\0' && app_state->status_message_time > 0) {
        int msg_x = SCREEN_WIDTH / 2 - 150;
        int msg_y = SCREEN_HEIGHT - 100;

        // Background
        DrawRectangle(msg_x - 10, msg_y - 5, 300, 30, (Color){255, 255, 0, 200});
        DrawRectangleLines(msg_x - 10, msg_y - 5, 300, 30, ORANGE);

        // Message
        DrawText(app_state->status_message, msg_x, msg_y, 16, BLACK);
    }
}