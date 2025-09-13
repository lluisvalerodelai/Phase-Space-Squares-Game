CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

TARGET = redcubes
SRCDIR = .
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean run debug

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

install-deps:
	@echo "Installing raylib dependencies..."
	@echo "On Ubuntu/Debian: sudo apt install libraylib-dev"
	@echo "On Arch/Manjaro: sudo pacman -S raylib"
	@echo "On Fedora: sudo dnf install raylib-devel"

help:
	@echo "Red Cubes Collision Simulation"
	@echo ""
	@echo "Available targets:"
	@echo "  all       - Build the simulation (default)"
	@echo "  clean     - Remove build files"
	@echo "  run       - Build and run the simulation"
	@echo "  debug     - Build with debug symbols"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Controls in simulation:"
	@echo "  SPACE     - Pause/Resume"
	@echo "  R         - Reset simulation"
	@echo "  UP/DOWN   - Adjust simulation speed"
	@echo "  1-5       - Load different starting scenarios"
	@echo "  Ctrl+S    - Run statistical study (100 iterations)"
	@echo "  ESC       - Exit"