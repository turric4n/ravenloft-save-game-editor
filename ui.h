/* Copyright (c) 2026 Enric Fuentes */
/*
 * Ravenloft Save Editor - Console UI.
 *
 * Menu-driven terminal interface for browsing save games,
 * viewing/editing characters, and managing inventories.
 * Uses ANSI escape codes for colored output.
 */

#ifndef UI_H
#define UI_H

#include "models.h"

/* ── ANSI Color Codes ───────────────────────────────────────────────────── */
/* Compile with -DNO_COLOR to disable ANSI escapes (e.g. DOS without ANSI.SYS) */

#ifdef NO_COLOR
  #define COL_RESET   ""
  #define COL_BOLD    ""
  #define COL_DIM     ""
  #define COL_RED     ""
  #define COL_GREEN   ""
  #define COL_YELLOW  ""
  #define COL_CYAN    ""
  #define COL_WHITE   ""
  #define COL_MAGENTA ""
#else
  #define COL_RESET   "\033[0m"
  #define COL_BOLD    "\033[1m"
  #define COL_DIM     "\033[2m"
  #define COL_RED     "\033[91m"
  #define COL_GREEN   "\033[92m"
  #define COL_YELLOW  "\033[93m"
  #define COL_CYAN    "\033[96m"
  #define COL_WHITE   "\033[97m"
  #define COL_MAGENTA "\033[95m"
#endif

/* ── Editor State ───────────────────────────────────────────────────────── */

typedef struct {
    char         game_path[MAX_PATH_LEN];
    ItemDatabase item_db;
    SaveGame     current_save;
    int          has_save_loaded;
} EditorState;

/* ── Main Entry Point ───────────────────────────────────────────────────── */

void editor_run(EditorState *state);

#endif /* UI_H */
