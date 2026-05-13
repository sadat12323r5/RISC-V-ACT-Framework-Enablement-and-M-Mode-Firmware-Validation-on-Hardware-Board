# ============================================================================
# Makefile - UART Communication Program
# ============================================================================
# 
# This Makefile provides build targets for the UART communication program.
# 
# Build Targets:
#   make           - Build the uart_comm executable
#   make clean     - Remove build artifacts
#   make help      - Display build options
# 
# Usage:
#   make
#   make clean
#   sudo ./uart_comm /dev/ttyS0 115200
# 
# ============================================================================

# Compiler and compilation flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g

# Linker flags
LDFLAGS = 

# Target executable
TARGET = uart_comm

# Source files
SOURCES = uart_comm.c
HEADERS = uart_utils.h
OBJECTS = $(SOURCES:.c=.o)

# ============================================================================
# Build Rules
# ============================================================================

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(OBJECTS)
	@echo "Linking $@..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Build successful: $@"

# Compile source files to object files
%.o: %.c $(HEADERS)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(OBJECTS) $(TARGET)
	@echo "✓ Clean complete"

# Display help information
help:
	@echo "UART Communication Program - Build Instructions"
	@echo "=============================================="
	@echo ""
	@echo "Available targets:"
	@echo "  make           - Build the uart_comm executable"
	@echo "  make clean     - Remove build artifacts"
	@echo "  make help      - Display this help message"
	@echo ""
	@echo "Build and run:"
	@echo "  make"
	@echo "  sudo ./$(TARGET) /dev/ttyS0 115200"
	@echo ""
	@echo "Compile flags: $(CFLAGS)"
	@echo ""

# Phony targets (not actual files)
.PHONY: all clean help
