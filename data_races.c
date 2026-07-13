/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition race definitions for Ravenloft: Strahd's Possession.
 */

#include "data_races.h"
#include <stddef.h>

static const RaceDefinition RACE_DEFS[] = {
    {
        RACE_HUMAN, "Human",
        "Most versatile race. Can be any single class. "
        "Only race that can dual-class (abandon one class for another). "
        "No level limits.",
        { {{-1, -1, -1}} },  /* Humans can't multi-class, only dual-class */
        0
    },
    {
        RACE_ELF, "Elf",
        "Long-lived, innate magic resistance (90%% sleep/charm). "
        "+1 with bows and swords, infravision 60'. "
        "Can multi-class as warrior/mage combinations.",
        {
            {{ CLASS_FIGHTER, CLASS_MAGE, -1 }},
            {{ CLASS_FIGHTER, CLASS_THIEF, -1 }},
            {{ CLASS_MAGE, CLASS_THIEF, -1 }},
            {{ CLASS_FIGHTER, CLASS_MAGE, CLASS_THIEF }},
        },
        4
    },
    {
        RACE_DWARF, "Dwarf",
        "Hardy and resistant. Infravision 60'. "
        "Bonuses against poison and magic. Limited class options.",
        {
            {{ CLASS_FIGHTER, CLASS_CLERIC, -1 }},
            {{ CLASS_FIGHTER, CLASS_THIEF, -1 }},
        },
        2
    },
};

#define NUM_RACE_DEFS (sizeof(RACE_DEFS) / sizeof(RACE_DEFS[0]))

const RaceDefinition *get_race_definition(int race_id) {
    for (size_t i = 0; i < NUM_RACE_DEFS; i++) {
        if (RACE_DEFS[i].id == race_id)
            return &RACE_DEFS[i];
    }
    return NULL;
}
