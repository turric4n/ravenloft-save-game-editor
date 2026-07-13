/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition game rules - THAC0, XP tables, Strength bonuses.
 */

#include <stddef.h>
#include "data_rules.h"
#include "constants.h"

/* ═══════════════════════════════════════════════════════════════════════════
 * THAC0 TABLES (To Hit Armor Class 0)
 * Lower THAC0 = better. Base THAC0 at level 1 is 20 for all classes.
 * ═══════════════════════════════════════════════════════════════════════════ */

int fighter_thac0(int level) {
    /* Fighter/Paladin/Ranger: improves by 1 every level.
       L1=20, L2=19, ..., L20=1 */
    int val = 21 - level;
    return val < 1 ? 1 : val;
}

int cleric_thac0(int level) {
    /* Cleric: improves by 2 every 3 levels.
       L1=20, L2=20, L3=18, ... */
    int val = 20 - ((level - 1) * 2) / 3;
    return val < 1 ? 1 : val;
}

int mage_thac0(int level) {
    /* Mage: improves by 1 every 3 levels.
       L1=20, L2=20, L3=20, L4=19, ... */
    int val = 20 - (level - 1) / 3;
    return val < 1 ? 1 : val;
}

int thief_thac0(int level) {
    /* Thief: improves by 1 every 2 levels.
       L1=20, L2=20, L3=19, L4=19, L5=18, ... */
    int val = 20 - (level - 1) / 2;
    return val < 1 ? 1 : val;
}

int class_thac0(int class_id, int level) {
    if (level == (int)NONE_LEVEL || level <= 0)
        return -1;  /* Invalid */
    switch (class_id) {
    case CLASS_FIGHTER:
    case CLASS_PALADIN_RANGER:
        return fighter_thac0(level);
    case CLASS_CLERIC:
        return cleric_thac0(level);
    case CLASS_THIEF:
        return thief_thac0(level);
    case CLASS_MAGE:
        return mage_thac0(level);
    default:
        return -1;
    }
}

int compute_thac0(const int *class_ids, const int *levels, int count,
                  int str_val, int exceptional_str) {
    int per_class[MAX_CLASS_SLOTS];
    int num = 0;

    for (int i = 0; i < count; i++) {
        int t = class_thac0(class_ids[i], levels[i]);
        if (t >= 0)
            per_class[num++] = t;
    }

    if (num == 0)
        return 20;  /* Default worst THAC0 */

    int base;
    if (num == 3) {
        /* Triple multi-class: floor of average */
        base = (per_class[0] + per_class[1] + per_class[2]) / 3;
    } else {
        /* Best (lowest) THAC0 */
        base = per_class[0];
        for (int i = 1; i < num; i++) {
            if (per_class[i] < base)
                base = per_class[i];
        }
    }

    int bonus = str_to_hit_bonus(str_val, exceptional_str);
    int result = base - bonus;
    return result < 1 ? 1 : result;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * STRENGTH TO-HIT BONUS
 * ═══════════════════════════════════════════════════════════════════════════ */

int str_to_hit_bonus(int strength, int exceptional) {
    if (strength <= 1) return -5;
    if (strength <= 3) return -3;
    if (strength <= 5) return -2;
    if (strength <= 7) return -1;
    if (strength <= 16) return 0;
    if (strength == 17) return 1;
    if (strength == 18) {
        if (exceptional == 0) return 1;
        if (exceptional <= 50) return 1;
        if (exceptional <= 99) return 2;
        return 3;  /* 18/00 (stored as 100) */
    }
    return 3;  /* Beyond table */
}

int str_damage_bonus(int strength, int exceptional) {
    if (strength <= 1) return -4;
    if (strength <= 2) return -2;
    if (strength <= 5) return -1;
    if (strength <= 15) return 0;
    if (strength <= 17) return 1;
    if (strength == 18) {
        if (exceptional == 0) return 2;
        if (exceptional <= 75) return 3;
        if (exceptional <= 90) return 4;
        if (exceptional <= 99) return 5;
        return 6;  /* 18/00 */
    }
    return 6;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * DEX AC BONUS
 * ═══════════════════════════════════════════════════════════════════════════ */

int dex_ac_bonus(int dex) {
    if (dex <= 3)  return 4;    /* Penalty */
    if (dex <= 5)  return 3;
    if (dex <= 6)  return 2;
    if (dex <= 7)  return 1;
    if (dex <= 14) return 0;
    if (dex == 15) return -1;
    if (dex == 16) return -2;
    if (dex == 17) return -3;
    if (dex >= 18) return -4;
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * CON HP BONUS
 * ═══════════════════════════════════════════════════════════════════════════ */

int con_hp_bonus(int con, int is_warrior) {
    if (con <= 3)  return -2;
    if (con <= 6)  return -1;
    if (con <= 14) return 0;
    if (con == 15) return 1;
    if (con == 16) return 2;
    if (con == 17) return is_warrior ? 3 : 2;
    if (con >= 18) return is_warrior ? 4 : 2;
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * XP TABLES
 * ═══════════════════════════════════════════════════════════════════════════ */

static const int FIGHTER_XP[] = {
    0, 0, 2000, 4000, 8000, 16000, 32000, 64000,
    125000, 250000, 500000, 750000, 1000000
};

static const int CLERIC_XP[] = {
    0, 0, 1500, 3000, 6000, 13000, 27500, 55000,
    110000, 225000, 450000, 675000, 900000
};

static const int THIEF_XP[] = {
    0, 0, 1250, 2500, 5000, 10000, 20000, 40000,
    70000, 110000, 160000, 220000, 440000
};

static const int MAGE_XP[] = {
    0, 0, 2500, 5000, 10000, 20000, 40000, 60000,
    90000, 135000, 250000, 375000, 750000
};

#define XP_TABLE_SIZE 13  /* Index 0 unused, levels 1-12 */

static const int *get_xp_table(int class_id) {
    switch (class_id) {
    case CLASS_FIGHTER:
    case CLASS_PALADIN_RANGER:
        return FIGHTER_XP;
    case CLASS_CLERIC:
        return CLERIC_XP;
    case CLASS_THIEF:
        return THIEF_XP;
    case CLASS_MAGE:
        return MAGE_XP;
    default:
        return NULL;
    }
}

int xp_for_level(int class_id, int level) {
    const int *table = get_xp_table(class_id);
    if (!table || level < 1 || level >= XP_TABLE_SIZE)
        return -1;
    return table[level];
}

int level_from_xp(int class_id, uint32_t xp) {
    const int *table = get_xp_table(class_id);
    if (!table)
        return 1;

    int current_level = 1;
    for (int lvl = 1; lvl < XP_TABLE_SIZE; lvl++) {
        if ((uint32_t)table[lvl] <= xp)
            current_level = lvl;
        else
            break;
    }
    return current_level;
}
