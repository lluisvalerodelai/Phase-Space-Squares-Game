#ifndef VISUALIZATION_H
#define VISUALIZATION_H

#include "statespace.h"
#include <stdint.h>

typedef struct {
    uint8_t r, g, b;
} RGB;

typedef struct {
    int width, height;
    RGB* pixels;
} AnalysisImage;

// Image creation and management
AnalysisImage* image_create(int width, int height);
void image_destroy(AnalysisImage* img);
void image_set_pixel(AnalysisImage* img, int x, int y, RGB color);
RGB image_get_pixel(AnalysisImage* img, int x, int y);

// Color mapping functions
RGB color_from_winner(int winner);
RGB color_from_collision_count(int collisions, int max_collisions);
RGB color_from_duration(float duration, float max_duration);
RGB color_lerp(RGB a, RGB b, float t);

// Visualization generation
AnalysisImage* visualize_winner_map(StateSpace* space);
AnalysisImage* visualize_collision_heatmap(StateSpace* space);
AnalysisImage* visualize_duration_heatmap(StateSpace* space);
AnalysisImage* visualize_combined_overlay(StateSpace* space);

// Image I/O
bool image_save_ppm(AnalysisImage* img, const char* filename);
void image_save_analysis_set(StateSpace* space, const char* base_filename);

// Color constants
#define COLOR_RED      (RGB){255, 0, 0}
#define COLOR_BLUE     (RGB){0, 0, 255}
#define COLOR_WHITE    (RGB){255, 255, 255}
#define COLOR_BLACK    (RGB){0, 0, 0}
#define COLOR_GRAY     (RGB){128, 128, 128}
#define COLOR_GREEN    (RGB){0, 255, 0}
#define COLOR_YELLOW   (RGB){255, 255, 0}

#endif