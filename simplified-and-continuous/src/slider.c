#include "slider.h"
#include "oscillator.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

void init_slider(Slider* slider, Rectangle bounds, float min_val, float max_val,
                double* value_ptr, const char* label, bool log_scale) {
    slider->bounds = bounds;
    slider->min_value = min_val;
    slider->max_value = max_val;
    slider->value_ptr = value_ptr;
    slider->label = label;
    slider->is_dragging = false;
    slider->log_scale = log_scale;

    // Initialize text input fields
    slider->text_input_bounds = (Rectangle){
        bounds.x + bounds.width + 80, bounds.y - 2, 80, bounds.height + 4
    };
    slider->text_input_active = false;
    slider->text_input_just_activated = false;

    update_text_input_buffer(slider);
}

bool update_slider(Slider* slider, Vector2 mouse_pos, bool mouse_pressed) {
    bool value_changed = false;

    // Check if mouse is over slider
    if (CheckCollisionPointRec(mouse_pos, slider->bounds)) {
        if (mouse_pressed) {
            slider->is_dragging = true;
        }
    }

    if (slider->is_dragging) {
        if (mouse_pressed) {
            // Calculate new value based on mouse position
            float relative_x = (mouse_pos.x - slider->bounds.x) / slider->bounds.width;
            relative_x = fmaxf(0.0f, fminf(1.0f, relative_x)); // Clamp to [0,1]

            float new_value;
            if (slider->log_scale) {
                // Logarithmic scale
                float log_min = logf(slider->min_value);
                float log_max = logf(slider->max_value);
                float log_value = log_min + relative_x * (log_max - log_min);
                new_value = expf(log_value);
            } else {
                // Linear scale
                new_value = slider->min_value + relative_x * (slider->max_value - slider->min_value);
            }

            if (fabs(new_value - *slider->value_ptr) > 1e-6) {
                *slider->value_ptr = new_value;
                value_changed = true;
            }
        } else {
            slider->is_dragging = false;
        }
    }

    return value_changed;
}

void draw_slider(const Slider* slider) {
    Color slider_color = slider->is_dragging ? ORANGE : LIGHTGRAY;
    Color handle_color = slider->is_dragging ? RED : DARKGRAY;

    // Draw slider track
    DrawRectangleRec(slider->bounds, slider_color);
    DrawRectangleLinesEx(slider->bounds, 2, GRAY);

    // Calculate handle position
    float relative_pos;
    if (slider->log_scale) {
        float log_min = logf(slider->min_value);
        float log_max = logf(slider->max_value);
        float log_current = logf((float)*slider->value_ptr);
        relative_pos = (log_current - log_min) / (log_max - log_min);
    } else {
        relative_pos = (float)((*slider->value_ptr - slider->min_value) / (slider->max_value - slider->min_value));
    }

    float handle_x = slider->bounds.x + relative_pos * slider->bounds.width;
    Rectangle handle = {
        handle_x - 8, slider->bounds.y - 4,
        16, slider->bounds.height + 8
    };

    // Draw handle
    DrawRectangleRec(handle, handle_color);
    DrawRectangleLinesEx(handle, 2, BLACK);

    // Draw label
    DrawText(slider->label, (int)slider->bounds.x, (int)slider->bounds.y - 20, 14, BLACK);

    // Draw text input box
    Color input_bg_color = slider->text_input_active ? (Color){255, 255, 200, 255} : WHITE;
    Color input_border_color = slider->text_input_active ? ORANGE : GRAY;

    DrawRectangleRec(slider->text_input_bounds, input_bg_color);
    DrawRectangleLinesEx(slider->text_input_bounds, 2, input_border_color);

    // Draw text input content
    Color text_color = slider->text_input_active ? DARKBLUE : BLACK;
    DrawText(slider->text_input_buffer,
             (int)slider->text_input_bounds.x + 4,
             (int)slider->text_input_bounds.y + 2,
             12, text_color);

    // Draw cursor if active
    if (slider->text_input_active) {
        int text_width = MeasureText(slider->text_input_buffer, 12);
        int cursor_x = (int)slider->text_input_bounds.x + 4 + text_width;
        int cursor_y = (int)slider->text_input_bounds.y + 2;

        // Blinking cursor effect
        if (((int)(GetTime() * 2)) % 2) {
            DrawLine(cursor_x, cursor_y, cursor_x, cursor_y + 12, DARKBLUE);
        }
    }
}

void init_slider_panel(SliderPanel* panel, GameState* game_state) {
    panel->slider_count = 0;
    panel->parameters_changed = false;

    float start_x = 850;
    float start_y = 60;
    float slider_width = 150;
    float slider_height = 18;
    float spacing = 35;

    // Line Length (L)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 0 * spacing, slider_width, slider_height},
               1.0f, 50.0f, &game_state->params.L, "Line Length", false);

    // Wall Stiffness (k_wall)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 1 * spacing, slider_width, slider_height},
               0.1f, 50.0f, &game_state->params.k_wall, "Wall Stiffness", false);

    // Interaction Stiffness (k_int)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 2 * spacing, slider_width, slider_height},
               1.0f, 100.0f, &game_state->params.k_int, "Interaction", false);

    // Base Radius (d_base)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 3 * spacing, slider_width, slider_height},
               0.05f, 2.0f, &game_state->params.d_base, "Base Radius", false);

    // Max Health (hp_max)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 4 * spacing, slider_width, slider_height},
               10.0f, 500.0f, &game_state->params.hp_max, "Max Health", false);

    // Damage Rate (alpha)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 5 * spacing, slider_width, slider_height},
               0.1f, 20.0f, &game_state->params.alpha, "Damage Rate", false);

    // Damage Steepness (k_damage)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 6 * spacing, slider_width, slider_height},
               0.1f, 50.0f, &game_state->params.k_damage, "Damage Steep.", false);

    // Mass (m)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 7 * spacing, slider_width, slider_height},
               0.1f, 10.0f, &game_state->params.m, "Mass", false);

    // Time Step (dt) - logarithmic scale
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 8 * spacing, slider_width, slider_height},
               0.0001f, 0.01f, &game_state->params.dt, "Time Step", true);

    // H Start Position (ratio of L)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 9 * spacing, slider_width, slider_height},
               0.0f, 1.0f, &game_state->params.h_start_ratio, "H Start Pos", false);

    // V Start Position (ratio of L)
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 10 * spacing, slider_width, slider_height},
               0.0f, 1.0f, &game_state->params.v_start_ratio, "V Start Pos", false);

    // H Start Velocity
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 11 * spacing, slider_width, slider_height},
               -5.0f, 5.0f, &game_state->params.h_start_vel, "H Start Vel", false);

    // V Start Velocity
    init_slider(&panel->sliders[panel->slider_count++],
               (Rectangle){start_x, start_y + 12 * spacing, slider_width, slider_height},
               -5.0f, 5.0f, &game_state->params.v_start_vel, "V Start Vel", false);
}

bool update_slider_panel(SliderPanel* panel, Vector2 mouse_pos, bool mouse_pressed) {
    bool any_changed = false;

    // Handle text input first
    if (handle_text_input(panel)) {
        any_changed = true;
    }

    // Handle mouse clicks on text input fields
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        for (int i = 0; i < panel->slider_count; i++) {
            Slider* slider = &panel->sliders[i];

            // Check if clicked on text input
            if (CheckCollisionPointRec(mouse_pos, slider->text_input_bounds)) {
                // Deactivate all other text inputs
                for (int j = 0; j < panel->slider_count; j++) {
                    panel->sliders[j].text_input_active = false;
                }
                // Activate this text input
                slider->text_input_active = true;
                slider->text_input_just_activated = true;
                continue;  // Don't process slider update for this one
            } else {
                slider->text_input_active = false;
            }
        }
    }

    // Handle slider updates (but not for sliders with active text input)
    for (int i = 0; i < panel->slider_count; i++) {
        Slider* slider = &panel->sliders[i];
        if (!slider->text_input_active) {
            if (update_slider(slider, mouse_pos, mouse_pressed)) {
                any_changed = true;
                panel->parameters_changed = true;
                // Update text buffer when slider changes
                update_text_input_buffer(slider);
            }
        }
    }

    return any_changed;
}

void draw_slider_panel(const SliderPanel* panel) {
    // Draw panel background (increased width and height for text inputs)
    Rectangle panel_bg = {820, 40, 450, 520};
    DrawRectangleRec(panel_bg, (Color){240, 240, 250, 200});
    DrawRectangleLinesEx(panel_bg, 2, BLACK);

    // Panel title
    DrawText("Parameter Controls", 830, 20, 18, BLACK);

    // Instructions for text input
    DrawText("Click text boxes for precise input", 830, 520, 12, DARKGRAY);

    // Draw all sliders
    for (int i = 0; i < panel->slider_count; i++) {
        draw_slider(&panel->sliders[i]);
    }

    // Draw reset button
    Rectangle reset_btn = {830, 480, 60, 30};
    Color btn_color = LIGHTGRAY;
    if (CheckCollisionPointRec(GetMousePosition(), reset_btn)) {
        btn_color = GRAY;
    }
    DrawRectangleRec(reset_btn, btn_color);
    DrawRectangleLinesEx(reset_btn, 2, BLACK);
    DrawText("Reset", 840, 490, 14, BLACK);

    // Draw apply button if parameters changed
    if (panel->parameters_changed) {
        Rectangle apply_btn = {900, 480, 60, 30};
        Color apply_color = (Color){100, 255, 100, 255};
        if (CheckCollisionPointRec(GetMousePosition(), apply_btn)) {
            apply_color = (Color){80, 200, 80, 255};
        }
        DrawRectangleRec(apply_btn, apply_color);
        DrawRectangleLinesEx(apply_btn, 2, BLACK);
        DrawText("Apply", 915, 490, 14, BLACK);
    }
}

void draw_start_button(bool show_start_button) {
    if (show_start_button) {
        Rectangle start_btn = {970, 480, 80, 30};
        Color start_color = (Color){255, 100, 100, 255}; // Red for start
        if (CheckCollisionPointRec(GetMousePosition(), start_btn)) {
            start_color = (Color){200, 80, 80, 255};
        }
        DrawRectangleRec(start_btn, start_color);
        DrawRectangleLinesEx(start_btn, 2, BLACK);
        DrawText("START", 985, 490, 14, WHITE);
    }
}

void reset_parameters_changed_flag(SliderPanel* panel) {
    panel->parameters_changed = false;
}

void update_text_input_buffer(Slider* slider) {
    // Update the text buffer to reflect current parameter value
    if (*slider->value_ptr >= 0.001 && *slider->value_ptr < 1000.0) {
        snprintf(slider->text_input_buffer, sizeof(slider->text_input_buffer), "%.3f", *slider->value_ptr);
    } else {
        snprintf(slider->text_input_buffer, sizeof(slider->text_input_buffer), "%.2e", *slider->value_ptr);
    }
}

bool validate_and_apply_text_input(Slider* slider) {
    char* endptr;
    double new_value = strtod(slider->text_input_buffer, &endptr);

    // Check if conversion was successful and within bounds
    if (endptr != slider->text_input_buffer && *endptr == '\0') {
        // Clamp to valid range
        if (new_value < slider->min_value) {
            new_value = slider->min_value;
        }
        if (new_value > slider->max_value) {
            new_value = slider->max_value;
        }

        if (fabs(new_value - *slider->value_ptr) > 1e-6) {
            *slider->value_ptr = new_value;
            update_text_input_buffer(slider);  // Update buffer to show clamped value
            return true;  // Value changed
        }
    } else {
        // Invalid input, restore original value
        update_text_input_buffer(slider);
    }
    return false;
}

bool handle_text_input(SliderPanel* panel) {
    bool any_changed = false;

    // Handle keyboard input for active text fields
    for (int i = 0; i < panel->slider_count; i++) {
        Slider* slider = &panel->sliders[i];

        if (slider->text_input_active) {
            // Handle character input
            int key = GetCharPressed();
            while (key > 0) {
                // Only accept valid characters for numbers
                if ((key >= '0' && key <= '9') || key == '.' || key == '-' || key == 'e' || key == 'E' || key == '+') {
                    int len = strlen(slider->text_input_buffer);
                    if (len < (int)(sizeof(slider->text_input_buffer) - 1)) {
                        slider->text_input_buffer[len] = (char)key;
                        slider->text_input_buffer[len + 1] = '\0';
                    }
                }
                key = GetCharPressed();
            }

            // Handle backspace
            if (IsKeyPressed(KEY_BACKSPACE)) {
                int len = strlen(slider->text_input_buffer);
                if (len > 0) {
                    slider->text_input_buffer[len - 1] = '\0';
                }
            }

            // Handle enter/escape
            if (IsKeyPressed(KEY_ENTER)) {
                if (validate_and_apply_text_input(slider)) {
                    any_changed = true;
                    panel->parameters_changed = true;
                }
                slider->text_input_active = false;
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                update_text_input_buffer(slider);  // Restore original value
                slider->text_input_active = false;
            }
        }
    }

    return any_changed;
}