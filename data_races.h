/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition race definitions for Ravenloft: Strahd's Possession.
 *
 * Available races: Human, Elf, Half-Elf, Dwarf.
 * The save file stores only a "base appearance" byte (0 or 1).
 * Full race identity is inferred from class combinations.
 */

#ifndef DATA_RACES_H
#define DATA_RACES_H

#include "constants.h"

/* Multi-class combination (up to 3 class IDs, -1 = unused) */
typedef struct {
    int classes[3];
} MultiClassCombo;

/* Static definition of an AD&D 2e player race. */
typedef struct {
    int                id;
    const char        *name;
    const char        *description;
    MultiClassCombo    multiclass_options[8];  /* Max 8 combos */
    int                multiclass_count;
} RaceDefinition;

const RaceDefinition *get_race_definition(int race_id);

#endif /* DATA_RACES_H */
