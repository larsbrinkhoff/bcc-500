# BCC-500 Frontend Makefile

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -g
LDFLAGS = 

# SDL2 flags
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2")
SDL_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null || echo "-lSDL2")

# Optional SDL2_ttf for text rendering
TTF_CFLAGS := $(shell pkg-config --cflags SDL2_ttf 2>/dev/null)
TTF_LIBS := $(shell pkg-config --libs SDL2_ttf 2>/dev/null)

CFLAGS += $(SDL_CFLAGS) $(TTF_CFLAGS)
LDFLAGS += $(SDL_LIBS) $(TTF_LIBS) -lm

# Source files
SRCDIR = src
OBJDIR = obj
BINDIR = .

SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
TARGET = $(BINDIR)/bcc500_frontend

# Default target
all: $(TARGET)

# Create directories
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Link
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Built: $@"

# Compile
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Dependencies
$(OBJDIR)/main.o: $(SRCDIR)/main.c $(SRCDIR)/terminal.h $(SRCDIR)/display.h
$(OBJDIR)/terminal.o: $(SRCDIR)/terminal.c $(SRCDIR)/terminal.h
$(OBJDIR)/display.o: $(SRCDIR)/display.c $(SRCDIR)/display.h

# Clean
clean:
	rm -rf $(OBJDIR) $(TARGET)

# Install dependencies (Ubuntu/Debian)
deps:
	sudo apt-get install libsdl2-dev libsdl2-ttf-dev

# Run
run: $(TARGET)
	./$(TARGET)

# Debug build
debug: CFLAGS += -DDEBUG -O0
debug: clean all

.PHONY: all clean deps run debug
