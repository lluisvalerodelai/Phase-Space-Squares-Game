CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 $(shell pkg-config --cflags raylib)
LIBS = $(shell pkg-config --libs raylib) -lGL -lm -lpthread -ldl -lrt -lX11
TARGET = oscillator
SRCDIR = src
BINDIR = bin
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean install

all: $(TARGET)

$(BINDIR):
	mkdir -p $(BINDIR)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
	rm -f $(SRCDIR)/*.o
	rm -f *.o *.out *.exe
	rm -f core core.*
	rm -f $(SRCDIR)/core $(SRCDIR)/core.*
	rm -f *.so *.a *.dll
	rm -f *.log *.tmp
	rm -rf $(BINDIR)
	rm -f *~ $(SRCDIR)/*~
	rm -f .*.swp $(SRCDIR)/.*.swp

install:
	sudo apt update && sudo apt install -y libraylib-dev

run: $(TARGET)
	./$(TARGET)

.PHONY: debug test-programs
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Example rule for auxiliary binaries (uncomment and modify as needed)
# test-programs: $(BINDIR)
#	$(CC) $(CFLAGS) $(SRCDIR)/test_program.c -o $(BINDIR)/test_program $(LIBS)
#	$(CC) $(CFLAGS) $(SRCDIR)/utility.c -o $(BINDIR)/utility $(LIBS)