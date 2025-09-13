#include "visualization.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

AnalysisImage* image_create(int width, int height) {
    AnalysisImage* img = malloc(sizeof(AnalysisImage));
    if (!img) return NULL;
    
    img->width = width;
    img->height = height;
    img->pixels = calloc(width * height, sizeof(RGB));
    
    if (!img->pixels) {
        free(img);
        return NULL;
    }
    
    return img;
}

void image_destroy(AnalysisImage* img) {
    if (img) {
        free(img->pixels);
        free(img);
    }
}

void image_set_pixel(AnalysisImage* img, int x, int y, RGB color) {
    if (!img || x < 0 || x >= img->width || y < 0 || y >= img->height) return;
    img->pixels[y * img->width + x] = color;
}

RGB image_get_pixel(AnalysisImage* img, int x, int y) {
    if (!img || x < 0 || x >= img->width || y < 0 || y >= img->height) {
        return COLOR_BLACK;
    }
    return img->pixels[y * img->width + x];
}

RGB color_from_winner(int winner) {
    switch (winner) {
        case 1: return COLOR_RED;    // Square 1 (RED_VERTICAL) wins
        case 2: return COLOR_BLUE;   // Square 2 (RED_HORIZONTAL) wins
        case 0: return COLOR_WHITE;  // Draw
        default: return COLOR_BLACK; // Invalid/no simulation
    }
}

RGB color_from_collision_count(int collisions, int max_collisions) {
    if (max_collisions == 0) return COLOR_BLACK;
    
    float intensity = (float)collisions / max_collisions;
    uint8_t value = (uint8_t)(intensity * 255);
    return (RGB){value, value, value}; // Grayscale
}

RGB color_from_duration(float duration, float max_duration) {
    if (max_duration <= 0) return COLOR_BLACK;
    
    float t = duration / max_duration;
    
    // Color gradient: Blue (short) -> Green -> Yellow -> Red (long)
    if (t < 0.33f) {
        // Blue to Green
        float local_t = t / 0.33f;
        return color_lerp(COLOR_BLUE, COLOR_GREEN, local_t);
    } else if (t < 0.66f) {
        // Green to Yellow
        float local_t = (t - 0.33f) / 0.33f;
        return color_lerp(COLOR_GREEN, COLOR_YELLOW, local_t);
    } else {
        // Yellow to Red
        float local_t = (t - 0.66f) / 0.34f;
        return color_lerp(COLOR_YELLOW, COLOR_RED, local_t);
    }
}

RGB color_lerp(RGB a, RGB b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    
    return (RGB){
        (uint8_t)(a.r + t * (b.r - a.r)),
        (uint8_t)(a.g + t * (b.g - a.g)),
        (uint8_t)(a.b + t * (b.b - a.b))
    };
}

AnalysisImage* visualize_winner_map(StateSpace* space) {
    if (!space) return NULL;
    
    AnalysisImage* img = image_create(space->width, space->height);
    if (!img) return NULL;
    
    printf("Generating winner map visualization...\n");
    
    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            SimulationResult* result = statespace_get_result(space, x, y);
            RGB color;
            
            if (result && result->valid) {
                color = color_from_winner(result->winner);
            } else {
                color = COLOR_BLACK; // Invalid position
            }
            
            image_set_pixel(img, x, y, color);
        }
    }
    
    return img;
}

AnalysisImage* visualize_collision_heatmap(StateSpace* space) {
    if (!space) return NULL;
    
    AnalysisImage* img = image_create(space->width, space->height);
    if (!img) return NULL;
    
    printf("Generating collision heatmap...\n");
    
    // Find maximum collision count for normalization
    int max_collisions = 0;
    for (int i = 0; i < space->total_simulations; i++) {
        if (space->results[i].valid && space->results[i].collisions > max_collisions) {
            max_collisions = space->results[i].collisions;
        }
    }
    
    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            SimulationResult* result = statespace_get_result(space, x, y);
            RGB color;
            
            if (result && result->valid) {
                color = color_from_collision_count(result->collisions, max_collisions);
            } else {
                color = COLOR_BLACK;
            }
            
            image_set_pixel(img, x, y, color);
        }
    }
    
    printf("Max collisions: %d\n", max_collisions);
    return img;
}

AnalysisImage* visualize_duration_heatmap(StateSpace* space) {
    if (!space) return NULL;
    
    AnalysisImage* img = image_create(space->width, space->height);
    if (!img) return NULL;
    
    printf("Generating duration heatmap...\n");
    
    // Find maximum duration for normalization
    float max_duration = 0.0f;
    for (int i = 0; i < space->total_simulations; i++) {
        if (space->results[i].valid && space->results[i].duration > max_duration) {
            max_duration = space->results[i].duration;
        }
    }
    
    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            SimulationResult* result = statespace_get_result(space, x, y);
            RGB color;
            
            if (result && result->valid) {
                color = color_from_duration(result->duration, max_duration);
            } else {
                color = COLOR_BLACK;
            }
            
            image_set_pixel(img, x, y, color);
        }
    }
    
    printf("Max duration: %.2f seconds\n", max_duration);
    return img;
}

AnalysisImage* visualize_combined_overlay(StateSpace* space) {
    if (!space) return NULL;
    
    AnalysisImage* img = image_create(space->width, space->height);
    if (!img) return NULL;
    
    printf("Generating combined overlay visualization...\n");
    
    // Find maximum collision count for intensity mapping
    int max_collisions = 0;
    for (int i = 0; i < space->total_simulations; i++) {
        if (space->results[i].valid && space->results[i].collisions > max_collisions) {
            max_collisions = space->results[i].collisions;
        }
    }
    
    for (int y = 0; y < space->height; y++) {
        for (int x = 0; x < space->width; x++) {
            SimulationResult* result = statespace_get_result(space, x, y);
            RGB color;
            
            if (result && result->valid) {
                // Get base color from winner
                RGB base_color = color_from_winner(result->winner);
                
                // Calculate intensity from collision count (0.3 to 1.0 range)
                float intensity = 0.3f;
                if (max_collisions > 0) {
                    intensity = 0.3f + 0.7f * ((float)result->collisions / max_collisions);
                }
                
                // Apply intensity to base color
                color = (RGB){
                    (uint8_t)(base_color.r * intensity),
                    (uint8_t)(base_color.g * intensity),
                    (uint8_t)(base_color.b * intensity)
                };
            } else {
                color = COLOR_BLACK;
            }
            
            image_set_pixel(img, x, y, color);
        }
    }
    
    return img;
}

bool image_save_ppm(AnalysisImage* img, const char* filename) {
    if (!img || !filename) return false;
    
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("Failed to create file: %s\n", filename);
        return false;
    }
    
    // Write PPM header
    fprintf(file, "P6\n%d %d\n255\n", img->width, img->height);
    
    // Write pixel data
    for (int i = 0; i < img->width * img->height; i++) {
        fwrite(&img->pixels[i], sizeof(RGB), 1, file);
    }
    
    fclose(file);
    printf("Image saved: %s (%dx%d)\n", filename, img->width, img->height);
    return true;
}

void image_save_analysis_set(StateSpace* space, const char* base_filename) {
    if (!space || !base_filename) return;
    
    char filename[256];
    
    // Winner map
    AnalysisImage* winner_img = visualize_winner_map(space);
    if (winner_img) {
        snprintf(filename, sizeof(filename), "%s_winners.ppm", base_filename);
        image_save_ppm(winner_img, filename);
        image_destroy(winner_img);
    }
    
    // Collision heatmap
    AnalysisImage* collision_img = visualize_collision_heatmap(space);
    if (collision_img) {
        snprintf(filename, sizeof(filename), "%s_collisions.ppm", base_filename);
        image_save_ppm(collision_img, filename);
        image_destroy(collision_img);
    }
    
    // Duration heatmap
    AnalysisImage* duration_img = visualize_duration_heatmap(space);
    if (duration_img) {
        snprintf(filename, sizeof(filename), "%s_duration.ppm", base_filename);
        image_save_ppm(duration_img, filename);
        image_destroy(duration_img);
    }
    
    // Combined overlay
    AnalysisImage* combined_img = visualize_combined_overlay(space);
    if (combined_img) {
        snprintf(filename, sizeof(filename), "%s_combined.ppm", base_filename);
        image_save_ppm(combined_img, filename);
        image_destroy(combined_img);
    }
    
    printf("Complete analysis visualization set saved with base name: %s\n", base_filename);
}