# =====================================================
# Compiler settings
# =====================================================

CC = gcc
CFLAGS = -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra -pedantic -Iinclude

#require installation of these packages for debugging on system
GDB_FLAGS = -g3 -O0
SANITIZE_FLAGS = -fsanitize=address,undefined

# =====================================================
# Output program name (OS Aware)
# =====================================================

ifeq ($(OS),Windows_NT)
    TARGET = vfs.exe
    DEBUG_TARGET = vfs_dbg.exe
    SANITIZE_TARGET = vfs_sanitize.exe
else
    TARGET = vfs
    DEBUG_TARGET = vfs_dbg
    SANITIZE_TARGET = vfs_sanitize
endif

# =====================================================
# Source files (Auto-discovery)
# =====================================================

SRCS := $(wildcard src/*.c) \
        $(wildcard src/*/*.c) \
        $(wildcard src/*/*/*.c)

# =====================================================
# Build Rules
# =====================================================

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

# =====================================================
# Run Rule
# =====================================================

run: all
ifeq ($(OS),Windows_NT)
	.\$(TARGET)
else
	./$(TARGET)
endif

# =====================================================
# Debug & Sanitize Rules
# =====================================================

dbg: $(SRCS)
	$(CC) $(CFLAGS) $(GDB_FLAGS) $(SRCS) -o $(DEBUG_TARGET)

sntz: $(SRCS)
	$(CC) $(CFLAGS) $(GDB_FLAGS) $(SANITIZE_FLAGS) $(SRCS) -o $(SANITIZE_TARGET)

debug: dbg
ifeq ($(OS),Windows_NT)
	gdb .\$(DEBUG_TARGET)
else
	gdb ./$(DEBUG_TARGET)
endif

sanitize: sntz
ifeq ($(OS),Windows_NT)
	.\$(SANITIZE_TARGET)
else
	./$(SANITIZE_TARGET)
endif

# =====================================================
# Clean Rule
# =====================================================

clean:
ifeq ($(OS),Windows_NT)
	if exist $(TARGET) del /Q /F $(TARGET)
	if exist $(DEBUG_TARGET) del /Q /F $(DEBUG_TARGET)
	if exist $(SANITIZE_TARGET) del /Q /F $(SANITIZE_TARGET)
else
	rm -f $(TARGET) $(DEBUG_TARGET) $(SANITIZE_TARGET)
	rm -rf vfs_file_paths_on_OS
endif

# =====================================================
# Phony targets
# =====================================================

.PHONY: all run dbg sntz debug sanitize clean
