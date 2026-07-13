/* Copyright (c) 2026 Enric Fuentes */
/*
 * SAVE.DAT reader/writer - binary serialization for Ravenloft save files.
 *
 * All multi-byte values use little-endian (Intel x86) byte order.
 */

#ifndef IO_SAVE_H
#define IO_SAVE_H

#include "models.h"

/* ── Save Slot Discovery ────────────────────────────────────────────────── */

/*
 * Find all save slot directories in the game directory.
 * Returns number of slots found (0 if none).
 * Fills slots[][] with full directory paths, sorted.
 */
int find_save_slots(const char *game_dir, char slots[][MAX_PATH_LEN],
                    int max_slots);

/* ── Load ───────────────────────────────────────────────────────────────── */

/*
 * Load a save game from a directory containing SAVE.DAT.
 * Returns 0 on success, -1 on error.
 * On success, out->raw_data is dynamically allocated.
 */
int load_save(const char *save_dir, SaveGame *out);

/* ── Write Functions ────────────────────────────────────────────────────── */
/* Each writer modifies the raw_data buffer in-place and marks save dirty. */

void write_hp(SaveGame *save, Character *ch,
              uint16_t hp_current, uint16_t hp_max);

void write_level_xp(SaveGame *save, Character *ch,
                    int slot_index, uint16_t level, uint32_t xp);

void write_ability_score(SaveGame *save, Character *ch,
                         int ability_index, uint8_t base, uint8_t current);

void write_exceptional_str(SaveGame *save, Character *ch,
                           uint8_t base, uint8_t current);

void write_thac0(SaveGame *save, Character *ch, uint8_t thac0);

void write_name(SaveGame *save, Character *ch, const char *name);

void write_inventory(SaveGame *save, Character *ch,
                     const uint16_t *item_ids, int count);

/* ── Save to Disk ───────────────────────────────────────────────────────── */

/*
 * Write the modified raw_data back to the save file.
 * If backup is nonzero, creates a .BAK copy first.
 * Returns 0 on success, -1 on error.
 */
int savegame_save_to_disk(SaveGame *sg, int backup);

#endif /* IO_SAVE_H */
