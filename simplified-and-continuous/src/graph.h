#ifndef GRAPH_H
#define GRAPH_H

#include "oscillator.h"
#include "analysis.h"
#include "raylib.h"
#include <stdbool.h>

#define MAX_GRAPH_POINTS 10000

typedef struct {
    double time;
    double h_hp;
    double v_hp;
} HPDataPoint;

typedef struct {
    HPDataPoint points[MAX_GRAPH_POINTS];
    int point_count;
    double max_time;
    double max_hp;  // Fixed scale based on parameters
    int sample_interval;
    int sample_counter;
} HPGraph;

typedef struct {
    bool show_export_dialog;
    bool export_png;
    bool export_csv;
    char export_filename[256];
    double dialog_timer;
} ExportDialog;

// HP Graph functions
void init_hp_graph(HPGraph* graph, int sample_interval);
void record_hp_point(HPGraph* graph, const GameState* state);
void reset_hp_graph(HPGraph* graph);
void update_hp_graph_scale(HPGraph* graph, double max_hp_param);
void draw_hp_graph(const HPGraph* graph, Rectangle bounds);

// Export functions
void export_hp_graph_png(const HPGraph* graph, const char* filename);
void export_hp_graph_csv(const HPGraph* graph, const char* filename);

// Export dialog functions
void init_export_dialog(ExportDialog* dialog);
void show_export_dialog(ExportDialog* dialog, const char* base_filename);
bool update_export_dialog(ExportDialog* dialog, const HPGraph* graph);
void draw_export_dialog(const ExportDialog* dialog);

#endif // GRAPH_H