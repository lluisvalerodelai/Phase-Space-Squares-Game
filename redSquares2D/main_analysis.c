#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "statespace.h"
#include "visualization.h"

void progress_callback(int completed, int total) {
    float percent = (float)completed / total * 100.0f;
    printf("Progress: %d/%d (%.1f%%)\r", completed, total, percent);
    fflush(stdout);
}

int create_directory(const char* path) {
    struct stat st = {0};
    if (stat(path, &st) == -1) {
        if (mkdir(path, 0755) == -1) {
            perror("mkdir");
            return -1;
        }
        printf("Created directory: %s\n", path);
    }
    return 0;
}

void create_descriptive_folder_name(char* folder_name, size_t size,
                                   int width, int height, float pixel_size,
                                   float speed, float boundary_width, float boundary_height,
                                   const char* output_name, const char* timestamp) {
    // Create a descriptive folder name based on parameters
    snprintf(folder_name, size, "%s_%dx%d_p%.0f_s%.0f_b%.0fx%.0f_%s",
             output_name, width, height, pixel_size, speed,
             boundary_width, boundary_height, timestamp);
}

void print_usage(const char* program_name) {
    printf("Red Squares State Space Analysis Tool\n");
    printf("Usage: %s [options]\n\n", program_name);
    printf("Options:\n");
    printf("  --width W         Grid width in pixels (default: 160) [DEPRECATED: use --image-width]\n");
    printf("  --height H        Grid height in pixels (default: 120) [DEPRECATED: use --image-height]\n");
    printf("  --image-width W   Image resolution width (default: 160)\n");
    printf("  --image-height H  Image resolution height (default: 120)\n");
    printf("  --pixel-size P    Size per grid cell (default: 5.0) [DEPRECATED: calculated from boundary/image ratio]\n");
    printf("  --speed S         Constant speed for both squares (default: 200.0)\n");
    printf("  --boundary WxH    Boundary dimensions (default: 800x600)\n");
    printf("  --fixed-pos X,Y   Fixed square position (default: center)\n");
    printf("  --fixed-vel X,Y   Fixed square velocity direction (default: 1,0)\n");
    printf("  --var-vel X,Y     Variable square velocity direction (default: -1,0)\n");
    printf("  --output NAME     Output filename base (default: analysis)\n");
    printf("  --quick           Quick analysis mode (smaller grid)\n");
    printf("  --help            Show this help\n\n");
    printf("Resolution Control:\n");
    printf("  --boundary defines the physics simulation area\n");
    printf("  --image-width/height defines output image resolution\n");
    printf("  pixel_size = boundary_width / image_width (calculated automatically)\n\n");
    printf("Output Organization:\n");
    printf("  Results are automatically organized into descriptive folders:\n");
    printf("  Format: NAME_WIDTHxHEIGHT_pPIXEL_sSPEED_bBOUNDARY_TIMESTAMP/\n");
    printf("  Example: analysis_2400x1800_p0.33_s200_b800x600_20250902_123456/\n\n");
    printf("Examples:\n");
    printf("  %s --quick --speed 150\n", program_name);
    printf("  %s --boundary 800x600 --image-width 2400 --image-height 1800 --output ultra_detailed\n", program_name);
    printf("  %s --boundary 400x300 --image-width 800 --image-height 600 --speed 100\n", program_name);
}

int main(int argc, char* argv[]) {
    // Default parameters
    int width = 160;           // DEPRECATED: kept for compatibility
    int height = 120;          // DEPRECATED: kept for compatibility
    int image_width = 160;     // New: actual image resolution width
    int image_height = 120;    // New: actual image resolution height
    float pixel_size = 5.0f;   // DEPRECATED: will be calculated
    float speed = 200.0f;
    float boundary_width = 800.0f;
    float boundary_height = 600.0f;
    Vector2 fixed_pos = {200.0f, 150.0f};  // Upper-left quadrant by default
    Vector2 fixed_vel = {1.0f, 0.0f};     // Right
    Vector2 var_vel = {-1.0f, 0.0f};      // Left
    char output_name[256] = "analysis";

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            width = atoi(argv[++i]);
            image_width = width;  // Keep compatibility
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            height = atoi(argv[++i]);
            image_height = height;  // Keep compatibility
        } else if (strcmp(argv[i], "--image-width") == 0 && i + 1 < argc) {
            image_width = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--image-height") == 0 && i + 1 < argc) {
            image_height = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--pixel-size") == 0 && i + 1 < argc) {
            pixel_size = atof(argv[++i]);
        } else if (strcmp(argv[i], "--speed") == 0 && i + 1 < argc) {
            speed = atof(argv[++i]);
        } else if (strcmp(argv[i], "--boundary") == 0 && i + 1 < argc) {
            sscanf(argv[++i], "%fx%f", &boundary_width, &boundary_height);
        } else if (strcmp(argv[i], "--fixed-pos") == 0 && i + 1 < argc) {
            sscanf(argv[++i], "%f,%f", &fixed_pos.x, &fixed_pos.y);
        } else if (strcmp(argv[i], "--fixed-vel") == 0 && i + 1 < argc) {
            sscanf(argv[++i], "%f,%f", &fixed_vel.x, &fixed_vel.y);
        } else if (strcmp(argv[i], "--var-vel") == 0 && i + 1 < argc) {
            sscanf(argv[++i], "%f,%f", &var_vel.x, &var_vel.y);
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            strncpy(output_name, argv[++i], sizeof(output_name) - 1);
        } else if (strcmp(argv[i], "--quick") == 0) {
            image_width = 80;
            image_height = 60;
            printf("Quick mode enabled: %dx%d image resolution\n", image_width, image_height);
        }
    }

    // Calculate pixel_size from boundary and image dimensions
    pixel_size = boundary_width / image_width;

    // Update width/height to match image dimensions for compatibility
    width = image_width;
    height = image_height;

    // Mark as used to prevent warnings
    (void)width;
    (void)height;

    // Update fixed position to upper-left quadrant if using defaults
    if (fixed_pos.x == 200.0f && fixed_pos.y == 150.0f) {
        fixed_pos.x = boundary_width * 0.25f;  // 25% from left edge
        fixed_pos.y = boundary_height * 0.25f; // 25% from top edge
    }

    printf("=== RED SQUARES STATE SPACE ANALYSIS ===\n");
    printf("Image resolution: %dx%d pixels\n", image_width, image_height);
    printf("Boundary dimensions: %.1fx%.1f pixels\n", boundary_width, boundary_height);
    printf("Calculated pixel size: %.6f (boundary_width / image_width)\n", pixel_size);
    printf("Physical coverage per pixel: %.6fx%.6f\n", pixel_size, boundary_height / image_height);
    printf("Constant speed: %.1f pixels/second\n", speed);
    printf("Fixed square: (%.1f, %.1f) moving (%.2f, %.2f)\n",
           fixed_pos.x, fixed_pos.y, fixed_vel.x, fixed_vel.y);
    printf("Variable square velocity: (%.2f, %.2f)\n", var_vel.x, var_vel.y);
    printf("Output base name: %s\n", output_name);
    printf("Total simulations: %d\n\n", image_width * image_height);

    // Create state space using image dimensions for grid size
    StateSpace* space = statespace_create(image_width, image_height, pixel_size,
                                         fixed_pos, fixed_vel, var_vel,
                                         speed, boundary_width, boundary_height);

    if (!space) {
        printf("Failed to create state space!\n");
        return 1;
    }

    // Run analysis
    time_t start_time = time(NULL);
    printf("Starting analysis at %s", ctime(&start_time));

    statespace_run_analysis(space, progress_callback);

    time_t end_time = time(NULL);
    printf("\nAnalysis completed in %ld seconds\n", end_time - start_time);

    // Generate timestamp for output files
    struct tm* tm_info = localtime(&end_time);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tm_info);

    // Create descriptive folder name
    char folder_name[512];
    create_descriptive_folder_name(folder_name, sizeof(folder_name),
                                  image_width, image_height, pixel_size, speed,
                                  boundary_width, boundary_height,
                                  output_name, timestamp);

    // Create the output directory
    if (create_directory(folder_name) == -1) {
        printf("Failed to create output directory: %s\n", folder_name);
        statespace_destroy(space);
        return 1;
    }

    char full_output_name[512];
    snprintf(full_output_name, sizeof(full_output_name), "%s/%s", folder_name, output_name);

    // Save data file
    char data_filename[512];
    snprintf(data_filename, sizeof(data_filename), "%s.csv", full_output_name);
    statespace_save_data(space, data_filename);

    // Generate and save visualizations
    printf("Generating visualizations...\n");
    image_save_analysis_set(space, full_output_name);

    // Create summary report
    char report_filename[512];
    snprintf(report_filename, sizeof(report_filename), "%s_report.txt", full_output_name);
    FILE* report = fopen(report_filename, "w");
    if (report) {
        fprintf(report, "Red Squares State Space Analysis Report\n");
        fprintf(report, "Generated: %s", ctime(&end_time));
        fprintf(report, "Analysis Duration: %ld seconds\n\n", end_time - start_time);

        fprintf(report, "Parameters:\n");
        fprintf(report, "  Image Resolution: %dx%d pixels\n", image_width, image_height);
        fprintf(report, "  Boundary Dimensions: %.1fx%.1f pixels\n", boundary_width, boundary_height);
        fprintf(report, "  Calculated Pixel Size: %.6f (boundary_width / image_width)\n", pixel_size);
        fprintf(report, "  Physical Coverage: %.6fx%.6f pixels per image pixel\n", pixel_size, boundary_height / image_height);
        fprintf(report, "  Constant Speed: %.1f pixels/second\n", speed);
        fprintf(report, "  Fixed Square: (%.1f, %.1f) velocity (%.2f, %.2f)\n",
                fixed_pos.x, fixed_pos.y, fixed_vel.x, fixed_vel.y);
        fprintf(report, "  Variable Square Velocity: (%.2f, %.2f)\n\n", var_vel.x, var_vel.y);

        fprintf(report, "Output Directory: %s\n\n", folder_name);
        fprintf(report, "Output Files:\n");
        fprintf(report, "  %s.csv - Raw simulation data\n", output_name);
        fprintf(report, "  %s_winners.ppm - Winner map (Red=Square1, Blue=Square2, White=Draw)\n", output_name);
        fprintf(report, "  %s_collisions.ppm - Collision count heatmap (grayscale)\n", output_name);
        fprintf(report, "  %s_duration.ppm - Duration heatmap (blue to red)\n", output_name);
        fprintf(report, "  %s_combined.ppm - Combined winner+intensity visualization\n", output_name);

        fclose(report);
        printf("Analysis report saved: %s\n", report_filename);
    }

    printf("\n=== ANALYSIS COMPLETE ===\n");
    printf("All files saved in folder: %s/\n", folder_name);
    printf("  - %s.csv (raw data)\n", output_name);
    printf("  - %s_*.ppm (visualizations)\n", output_name);
    printf("  - %s_report.txt (analysis summary)\n", output_name);
    printf("\nView the .ppm images with an image viewer that supports PPM format\n");
    printf("(e.g., GIMP, ImageMagick display, or convert to PNG with: convert image.ppm image.png)\n");

    // Cleanup
    statespace_destroy(space);

    return 0;
}