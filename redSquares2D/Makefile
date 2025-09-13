CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O3 -march=native -ffast-math -flto -funroll-loops -fomit-frame-pointer
SIM_LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
ANALYSIS_LIBS = -lm

TARGET = redsquares2d
ANALYSIS_TARGET = analysis2d
SRCDIR = .

# Main simulation sources  
MAIN_SOURCES = main.c render.c simulation.c square.c
MAIN_OBJECTS = $(MAIN_SOURCES:.c=.o)

# Analysis program sources (no raylib dependency)
ANALYSIS_SOURCES = main_analysis.c statespace.c visualization.c square.c
ANALYSIS_OBJECTS = $(ANALYSIS_SOURCES:.c=.o)

.PHONY: all clean run debug analysis run-analysis

all: $(TARGET)

analysis: $(ANALYSIS_TARGET)

both: $(TARGET) $(ANALYSIS_TARGET)

$(TARGET): $(MAIN_OBJECTS)
	$(CC) $(CFLAGS) $(MAIN_OBJECTS) -o $(TARGET) $(SIM_LIBS)

$(ANALYSIS_TARGET): $(ANALYSIS_OBJECTS)
	$(CC) $(CFLAGS) $(ANALYSIS_OBJECTS) -o $(ANALYSIS_TARGET) $(ANALYSIS_LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(MAIN_OBJECTS) $(ANALYSIS_OBJECTS) $(TARGET) $(ANALYSIS_TARGET)

run: $(TARGET)
	./$(TARGET)

run-analysis: $(ANALYSIS_TARGET)
	./$(ANALYSIS_TARGET) --help

debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

debug-analysis: CFLAGS += -g -DDEBUG
debug-analysis: $(ANALYSIS_TARGET)

install-deps:
	@echo "Installing raylib dependencies..."
	@echo "On Ubuntu/Debian: sudo apt install libraylib-dev"
	@echo "On Arch/Manjaro: sudo pacman -S raylib"
	@echo "On Fedora: sudo dnf install raylib-devel"

help:
	@echo "Red Squares 2D Collision Simulation & State Space Analysis"
	@echo "Faithful recreation of the Reddit DVD screensaver animation"
	@echo ""
	@echo "Available targets:"
	@echo "  all            - Build the simulation (default)"
	@echo "  analysis       - Build the state space analysis tool"
	@echo "  both           - Build both simulation and analysis tools"
	@echo "  clean          - Remove all build files"
	@echo "  run            - Build and run the interactive simulation"
	@echo "  run-analysis   - Build and show analysis tool help"
	@echo "  debug          - Build simulation with debug symbols"
	@echo "  debug-analysis - Build analysis tool with debug symbols"
	@echo "  help           - Show this help message"
	@echo ""
	@echo "Controls in simulation:"
	@echo "  SPACE     - Pause/Resume"
	@echo "  R         - Reset simulation"
	@echo "  UP/DOWN   - Adjust simulation speed (0.25x - 5.0x)"
	@echo "  LEFT/RIGHT - Adjust boundary width (200-1400)"
	@echo "  W/S       - Adjust boundary height (200-1000)"
	@echo "  1-6       - Load different starting scenarios"
	@echo "  Ctrl+S    - Run statistical study (100 iterations)"
	@echo "  ESC       - Exit"
	@echo ""
	@echo "Study different starting positions and their effects on outcomes!"