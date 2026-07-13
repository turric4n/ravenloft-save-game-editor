/* Copyright (c) 2026 Enric Fuentes */
/*
 * Ravenloft: Strahd's Possession - Save Game Editor
 *
 * Entry point. Auto-detects the game directory or accepts it as an argument:
 *
 *   ravenloft_editor                    (auto-detect from CWD)
 *   ravenloft_editor C:\GAMES\RLOFT    (explicit path)
 *
 * The game directory should contain OBJECTS.DAT and SAVE** subdirectories.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "constants.h"
#include "models.h"
#include "io_save.h"
#include "ui.h"

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #define getcwd _getcwd
#else
  #include <unistd.h>
  #include <sys/stat.h>
#endif

/* ── Enable ANSI colors on Windows ──────────────────────────────────────── */

#ifdef _WIN32
static void enable_ansi_colors(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) return;
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    /* Set UTF-8 output */
    SetConsoleOutputCP(65001);
}
#endif

/* ── File/Directory Existence ───────────────────────────────────────────── */

static int path_exists(const char *path) {
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return (attrs != INVALID_FILE_ATTRIBUTES);
#else
    struct stat st;
    return (stat(path, &st) == 0);
#endif
}

static int is_directory(const char *path) {
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return (attrs != INVALID_FILE_ATTRIBUTES &&
            (attrs & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
#endif
}

/* ── Auto-Detect Game Directory ─────────────────────────────────────────── */

/*
 * Search CWD and up to 3 parent levels for a directory containing
 * OBJECTS.DAT and at least one SAVE* subdirectory with SAVE.DAT.
 */
static int find_game_directory(char *result, int result_size) {
    char cwd[MAX_PATH_LEN];
    if (getcwd(cwd, sizeof(cwd)) == NULL)
        return -1;

    for (int i = 0; i < 4; i++) {
        /* Check for OBJECTS.DAT */
        char objects_path[MAX_PATH_LEN];
        snprintf(objects_path, sizeof(objects_path), "%s%c%s",
                 cwd, PATH_SEP, OBJECTS_FILENAME);

        if (path_exists(objects_path)) {
            /* Check for at least one save slot */
            char slots[1][MAX_PATH_LEN];
            if (find_save_slots(cwd, slots, 1) > 0) {
                strncpy(result, cwd, (size_t)(result_size - 1));
                result[result_size - 1] = '\0';
                return 0;
            }
        }

        /* Go to parent directory */
        char *last_sep = strrchr(cwd, PATH_SEP);
#ifndef _WIN32
        if (!last_sep) last_sep = strrchr(cwd, '/');
#endif
        if (!last_sep || last_sep == cwd)
            break;
        *last_sep = '\0';
    }

    return -1;
}

/* ── Main ───────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
#ifdef _WIN32
    enable_ansi_colors();
#endif

    char game_path[MAX_PATH_LEN] = "";

    if (argc > 1) {
        /* Explicit game path from command line */
        strncpy(game_path, argv[1], sizeof(game_path) - 1);
        game_path[sizeof(game_path) - 1] = '\0';
    } else {
        /* Auto-detect */
        if (find_game_directory(game_path, sizeof(game_path)) != 0) {
            fprintf(stderr,
                "ERROR: Could not find the game directory.\n"
                "Run this from the RLOFT folder, or pass the path as an argument:\n"
                "  ravenloft_editor C:\\GAMES\\RLOFT\n");
            return 1;
        }
    }

    if (!is_directory(game_path)) {
        fprintf(stderr, "ERROR: Not a directory: %s\n", game_path);
        return 1;
    }

    /* Initialize and run editor */
    EditorState state;
    memset(&state, 0, sizeof(state));
    strncpy(state.game_path, game_path, sizeof(state.game_path) - 1);
    item_db_init(&state.item_db);
    state.has_save_loaded = 0;

    editor_run(&state);

    /* Cleanup */
    if (state.has_save_loaded)
        savegame_free(&state.current_save);
    item_db_free(&state.item_db);

    return 0;
}
