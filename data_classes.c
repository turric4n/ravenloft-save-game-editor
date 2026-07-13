/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition class definitions for Ravenloft: Strahd's Possession.
 */

#include "data_classes.h"
#include <stddef.h>

static const ClassDefinition CLASS_DEFS[] = {
    {
        CLASS_FIGHTER, "Fighter", "d10", "STR",
        "Pure warrior specializing in combat. "
        "Best THAC0 progression and highest hit die. "
        "Can achieve exceptional Strength (18/xx percentile)."
    },
    {
        CLASS_PALADIN_RANGER, "Paladin/Ranger", "d10", "STR",
        "Warrior subclass. Same THAC0 and XP table as Fighter. "
        "Paladin: Human only, Lawful Good, divine aura. "
        "Ranger: Human/Elf/Half-Elf, any Good, tracking & two-weapon."
    },
    {
        CLASS_CLERIC, "Cleric", "d8", "WIS",
        "Divine spellcaster. Heals party, turns undead (vital in Ravenloft). "
        "Medium THAC0 progression, medium hit die."
    },
    {
        CLASS_THIEF, "Thief", "d6", "DEX",
        "Rogue with percentile-based skills: pick locks, find/remove traps, "
        "move silently, hide in shadows, detect noise, climb walls. "
        "Backstab multiplier increases with level."
    },
    {
        CLASS_MAGE, "Mage", "d4", "INT",
        "Arcane spellcaster. Weakest in melee (worst THAC0, lowest HP) "
        "but devastating spell damage and utility. "
        "Learns spells from scrolls and spell books."
    },
};

#define NUM_CLASS_DEFS (sizeof(CLASS_DEFS) / sizeof(CLASS_DEFS[0]))

const ClassDefinition *get_class_definition(int class_id) {
    for (size_t i = 0; i < NUM_CLASS_DEFS; i++) {
        if (CLASS_DEFS[i].id == class_id)
            return &CLASS_DEFS[i];
    }
    return NULL;
}

const char *get_class_def_name(int class_id) {
    const ClassDefinition *def = get_class_definition(class_id);
    if (def) return def->name;
    if (class_id == NONE_CLASS) return "-";
    return "Unknown";
}
