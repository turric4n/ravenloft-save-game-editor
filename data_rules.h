/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition game rules - THAC0, XP tables, Strength bonuses.
 *
 * All formulas based on the AD&D 2e Player's Handbook tables and
 * verified against actual save file data from Ravenloft: Strahd's Possession.
 */

#ifndef DATA_RULES_H
#define DATA_RULES_H

#include <stdint.h>

/* THAC0 functions */
int fighter_thac0(int level);
int cleric_thac0(int level);
int mage_thac0(int level);
int thief_thac0(int level);
int class_thac0(int class_id, int level);
int compute_thac0(const int *class_ids, const int *levels, int count,
                  int str_val, int exceptional_str);

/* Strength bonuses */
int str_to_hit_bonus(int strength, int exceptional);
int str_damage_bonus(int strength, int exceptional);

/* Dexterity AC bonus */
int dex_ac_bonus(int dex);

/* Constitution HP bonus */
int con_hp_bonus(int con, int is_warrior);

/* XP tables */
int      xp_for_level(int class_id, int level);
int      level_from_xp(int class_id, uint32_t xp);

#endif /* DATA_RULES_H */
