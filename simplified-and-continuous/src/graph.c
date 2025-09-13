#include "graph.h"
#include "graphics.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

void init_hp_graph(HPGraph* graph, int sample_interval) {
    graph->point_count = 0;
    graph->max_time = 0.0;
    graph->max_hp = 100.0; // Fixed scale, will be set by update_hp_graph_scale
    graph->sample_interval = sample_interval;
    graph->sample_counter = 0;
}

void record_hp_point(HPGraph* graph, const GameState* state) {
    graph->sample_counter++;

    // Only record every sample_interval steps
    if (graph->sample_counter % graph->sample_interval != 0) {
        return;
    }

    if (graph->point_count >= MAX_GRAPH_POINTS) {
        // Shift array to make room for new point
        for (int i = 0; i < MAX_GRAPH_POINTS - 1; i++) {
            graph->points[i] = graph->points[i + 1];
        }
        graph->point_count = MAX_GRAPH_POINTS - 1;
    }

    HPDataPoint* point = &graph->points[graph->point_count];
    point->time = state->time;
    point->h_hp = state->H.hp;
    point->v_hp = state->V.hp;

    graph->point_count++;

    // Update maximum time for scaling
    if (state->time > graph->max_time) {
        graph->max_time = state->time;
    }

    // Note: max_hp scale is now fixed and set by update_hp_graph_scale()
}

void reset_hp_graph(HPGraph* graph) {
    graph->point_count = 0;
    graph->max_time = 0.0;
    // Note: max_hp scale remains fixed, set by update_hp_graph_scale()
    graph->sample_counter = 0;
}

void update_hp_graph_scale(HPGraph* graph, double max_hp_param) {
    graph->max_hp = max_hp_param;
}

void draw_hp_graph(const HPGraph* graph, Rectangle bounds) {
    if (graph->point_count < 2) {
        return;
    }

    // Draw graph background
    DrawRectangleRec(bounds, WHITE);
    DrawRectangleLinesEx(bounds, 2, BLACK);

    // Draw grid lines
    int num_grid_lines = 5;
    for (int i = 1; i < num_grid_lines; i++) {
        float y = bounds.y + (bounds.height / num_grid_lines) * i;
        DrawLine((int)bounds.x, (int)y, (int)(bounds.x + bounds.width), (int)y, LIGHTGRAY);

        float x = bounds.x + (bounds.width / num_grid_lines) * i;
        DrawLine((int)x, (int)bounds.y, (int)x, (int)(bounds.y + bounds.height), LIGHTGRAY);
    }

    // Draw axes labels
    DrawText("HP vs Time", (int)bounds.x + 10, (int)bounds.y + 10, 14, BLACK);
    DrawText("Time", (int)(bounds.x + bounds.width/2 - 20), (int)(bounds.y + bounds.height - 15), 12, BLACK);

    // Draw HP scale
    char hp_label[32];
    snprintf(hp_label, sizeof(hp_label), "%.0f", graph->max_hp);
    DrawText(hp_label, (int)bounds.x + 5, (int)bounds.y + 5, 10, BLACK);
    DrawText("0", (int)bounds.x + 5, (int)(bounds.y + bounds.height - 15), 10, BLACK);

    // Draw time scale
    char time_label[32];
    snprintf(time_label, sizeof(time_label), "%.1f", graph->max_time);
    DrawText(time_label, (int)(bounds.x + bounds.width - 30), (int)(bounds.y + bounds.height - 15), 10, BLACK);

    // Draw HP curves
    for (int i = 1; i < graph->point_count; i++) {
        const HPDataPoint* prev = &graph->points[i - 1];
        const HPDataPoint* curr = &graph->points[i];

        // Calculate screen coordinates
        float prev_x = bounds.x + (prev->time / graph->max_time) * bounds.width;
        float curr_x = bounds.x + (curr->time / graph->max_time) * bounds.width;

        // H particle (red line)
        float prev_h_y = bounds.y + bounds.height - (prev->h_hp / graph->max_hp) * bounds.height;
        float curr_h_y = bounds.y + bounds.height - (curr->h_hp / graph->max_hp) * bounds.height;
        DrawLineEx((Vector2){prev_x, prev_h_y}, (Vector2){curr_x, curr_h_y}, 2.0f, RED);

        // V particle (blue line)
        float prev_v_y = bounds.y + bounds.height - (prev->v_hp / graph->max_hp) * bounds.height;
        float curr_v_y = bounds.y + bounds.height - (curr->v_hp / graph->max_hp) * bounds.height;
        DrawLineEx((Vector2){prev_x, prev_v_y}, (Vector2){curr_x, curr_v_y}, 2.0f, BLUE);
    }

    // Draw legend
    int legend_x = (int)(bounds.x + bounds.width - 80);
    int legend_y = (int)(bounds.y + 30);
    DrawRectangle(legend_x - 5, legend_y - 5, 75, 40, (Color){255, 255, 255, 200});
    DrawRectangleLines(legend_x - 5, legend_y - 5, 75, 40, BLACK);

    DrawLine(legend_x, legend_y, legend_x + 15, legend_y, RED);
    DrawText("H HP", legend_x + 20, legend_y - 5, 12, RED);
    DrawLine(legend_x, legend_y + 15, legend_x + 15, legend_y + 15, BLUE);
    DrawText("V HP", legend_x + 20, legend_y + 10, 12, BLUE);
}

void export_hp_graph_csv(const HPGraph* graph, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Error: Could not open %s for HP graph export\n", filename);
        return;
    }

    fprintf(file, "time,h_hp,v_hp\n");
    for (int i = 0; i < graph->point_count; i++) {
        const HPDataPoint* point = &graph->points[i];
        fprintf(file, "%.6f,%.3f,%.3f\n", point->time, point->h_hp, point->v_hp);
    }

    fclose(file);
    printf("Exported HP graph data to %s\n", filename);
}

void export_hp_graph_png(const HPGraph* graph, const char* filename) {
    // Create a larger render target for high quality export
    int export_width = 800;
    int export_height = 600;

    RenderTexture2D target = LoadRenderTexture(export_width, export_height);

    BeginTextureMode(target);
    ClearBackground(WHITE);

    Rectangle graph_bounds = {50, 50, export_width - 100, export_height - 100};
    draw_hp_graph(graph, graph_bounds);

    // Add title
    DrawText("HP vs Time - 1D Territorial Damage Oscillator",
             export_width/2 - 200, 20, 20, BLACK);

    EndTextureMode();

    // Export the render texture as PNG
    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);  // Fix upside-down texture
    ExportImage(image, filename);

    UnloadImage(image);
    UnloadRenderTexture(target);

    printf("Exported HP graph image to %s\n", filename);
}

void init_export_dialog(ExportDialog* dialog) {
    dialog->show_export_dialog = false;
    dialog->export_png = true;
    dialog->export_csv = true;
    dialog->export_filename[0] = '\0';
    dialog->dialog_timer = 0.0;
}

void show_export_dialog(ExportDialog* dialog, const char* base_filename) {
    dialog->show_export_dialog = true;
    dialog->dialog_timer = 10.0; // Show for 10 seconds
    strncpy(dialog->export_filename, base_filename, sizeof(dialog->export_filename) - 1);
}

bool update_export_dialog(ExportDialog* dialog, const HPGraph* graph) {
    if (!dialog->show_export_dialog) {
        return false;
    }

    dialog->dialog_timer -= GetFrameTime();
    if (dialog->dialog_timer <= 0.0) {
        dialog->show_export_dialog = false;
        return false;
    }

    // Check for key presses
    if (IsKeyPressed(KEY_P)) {
        if (dialog->export_png) {
            char png_filename[300];
            snprintf(png_filename, sizeof(png_filename), "%s.png", dialog->export_filename);
            export_hp_graph_png(graph, png_filename);
        }
    }

    if (IsKeyPressed(KEY_C)) {
        if (dialog->export_csv) {
            char csv_filename[300];
            snprintf(csv_filename, sizeof(csv_filename), "%s.csv", dialog->export_filename);
            export_hp_graph_csv(graph, csv_filename);
        }
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) {
        dialog->show_export_dialog = false;
        return false;
    }

    return true;
}

void draw_export_dialog(const ExportDialog* dialog) {
    if (!dialog->show_export_dialog) {
        return;
    }

    // Semi-transparent overlay
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0, 0, 0, 128});

    // Dialog box
    Rectangle dialog_box = {SCREEN_WIDTH/2 - 250, SCREEN_HEIGHT/2 - 100, 500, 200};
    DrawRectangleRec(dialog_box, WHITE);
    DrawRectangleLinesEx(dialog_box, 3, BLACK);

    // Title
    DrawText("Export HP Graph", (int)dialog_box.x + 20, (int)dialog_box.y + 20, 20, BLACK);

    // Instructions
    int y_offset = 60;
    DrawText("Game Over! Export options:", (int)dialog_box.x + 20, (int)dialog_box.y + y_offset, 16, DARKBLUE);

    y_offset += 30;
    if (dialog->export_png) {
        DrawText("Press P - Export as PNG image", (int)dialog_box.x + 30, (int)dialog_box.y + y_offset, 14, BLACK);
        y_offset += 20;
    }

    if (dialog->export_csv) {
        DrawText("Press C - Export as CSV data", (int)dialog_box.x + 30, (int)dialog_box.y + y_offset, 14, BLACK);
        y_offset += 20;
    }

    y_offset += 10;
    DrawText("Press ENTER/ESC to close", (int)dialog_box.x + 30, (int)dialog_box.y + y_offset, 14, GRAY);

    // Timer
    char timer_text[32];
    snprintf(timer_text, sizeof(timer_text), "Auto-close in %.1fs", dialog->dialog_timer);
    DrawText(timer_text, (int)dialog_box.x + 20, (int)dialog_box.y + 170, 12, GRAY);
}