# Ravenloft Save Editor

A small C-based save game editor for the classic Ravenloft game data files. This project provides a command-line tool for loading and editing save game content from the game directory.

## Features

- Detects the game directory automatically or accepts a path argument
- Loads and edits save game data structures
- Supports item, race, rule, and object data handling
- Builds with a simple Makefile for GCC/Clang and MSVC-compatible compilation

## Project Structure

- `main.c` — application entry point and directory detection
- `models.c` / `models.h` — core data models
- `data_classes.c` / `data_classes.h` — class-related data
- `data_races.c` / `data_races.h` — race-related data
- `data_rules.c` / `data_rules.h` — rule-related data
- `io_objects.c` / `io_objects.h` — object file I/O
- `io_save.c` / `io_save.h` — save file I/O
- `ui.c` / `ui.h` — terminal user interface
- `constants.h` — shared constants
- `Makefile` — build instructions

## Building

On Linux/macOS/Windows with GCC or Clang:

```bash
make
```

To clean build artifacts:

```bash
make clean
```

### MSVC example

```bat
cl /W4 /std:c17 main.c models.c data_classes.c data_races.c data_rules.c io_objects.c io_save.c ui.c /Fe:ravenloft_editor.exe
```

## Usage

Run the editor from the game folder or provide the game path explicitly:

```bash
./ravenloft_editor
```

```bash
./ravenloft_editor "C:/Games/RLOFT"
```

## Notes

This project is intended for experimentation and editing of Ravenloft save data files. Use it responsibly and only with game data you own or are authorized to modify.

## License

This project is provided as-is for educational and personal use.
