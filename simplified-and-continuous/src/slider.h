#ifndef SLIDER_H
#define SLIDER_H

#include "oscillator.h"
#include "raylib.h"
#include <stdbool.h>

typedef struct {
    Rectangle bounds;
    float min_value;
    float max_value;
    double* value_ptr;
    const char* label;
    bool is_dragging;
    bool log_scale;  // For parameters that vary over multiple orders of magnitude
    Rectangle text_input_bounds;
    char text_input_buffer[32];
    bool text_input_active;
    bool text_input_just_activated;
} Slider;

typedef struct {
    Slider sliders[15];  // Increased for new position/velocity sliders
    int slider_count;
    bool parameters_changed;
} SliderPanel;

// Slider functions
void init_slider(Slider* slider, Rectangle bounds, float min_val, float max_val,
                double* value_ptr, const char* label, bool log_scale);
bool update_slider(Slider* slider, Vector2 mouse_pos, bool mouse_pressed);
void draw_slider(const Slider* slider);

// Slider panel functions
void init_slider_panel(SliderPanel* panel, GameState* game_state);
bool update_slider_panel(SliderPanel* panel, Vector2 mouse_pos, bool mouse_pressed);
void draw_slider_panel(const SliderPanel* panel);
void draw_start_button(bool show_start_button);
void reset_parameters_changed_flag(SliderPanel* panel);

// Text input functions
bool handle_text_input(SliderPanel* panel);
void update_text_input_buffer(Slider* slider);
bool validate_and_apply_text_input(Slider* slider);

#endif // SLIDER_H