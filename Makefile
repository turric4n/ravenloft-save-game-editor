# Copyright (c) 2026 Enric Fuentes
# Ravenloft Save Editor - C Build
#
# Usage:
#   make                 Build with gcc (MinGW on Windows, gcc on Linux/macOS)
#   make clean           Remove build artifacts
#
# Cross-compilation:
#   make CC=i586-pc-msdosdjgpp-gcc TARGET=rloft.exe    DOS (DJGPP cross-compiler)
#   make CC=x86_64-w64-mingw32-gcc                     Windows from Linux (MinGW-w64)
#
# Disable ANSI colors (e.g. for DOS without ANSI.SYS):
#   make CFLAGS="-Wall -Wextra -std=c99 -O2 -DNO_COLOR"
#
# MSVC (alternative):
#   cl /W4 /std:c17 main.c models.c data_classes.c data_races.c data_rules.c io_objects.c io_save.c ui.c /Fe:ravenloft_editor.exe

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2
TARGET  = ravenloft_editor

SRCS = main.c models.c data_classes.c data_races.c data_rules.c \
       io_objects.c io_save.c ui.c

OBJS = $(SRCS:.c=.o)

# Detect Windows
ifdef OS
  # Windows (MinGW)
  TARGET := $(TARGET).exe
  RM = del /Q
else
  RM = rm -f
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	$(RM) $(OBJS) $(TARGET)

# Header dependencies
main.o:         main.c constants.h models.h io_save.h ui.h
models.o:       models.c models.h constants.h
data_classes.o: data_classes.c data_classes.h constants.h
data_races.o:   data_races.c data_races.h constants.h
data_rules.o:   data_rules.c data_rules.h constants.h
io_objects.o:   io_objects.c io_objects.h models.h constants.h
io_save.o:      io_save.c io_save.h models.h constants.h
ui.o:           ui.c ui.h models.h io_objects.h io_save.h data_rules.h constants.h

.PHONY: all clean
