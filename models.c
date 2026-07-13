/* Copyright (c) 2026 Enric Fuentes */
/*
 * Models - helper functions for game entity structs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "models.h"

/* ── Name Lookup Tables ─────────────────────────────────────────────────── */

const char *get_class_name(uint8_t class_id) {
    switch (class_id) {
    case CLASS_FIGHTER:        return "Fighter";
    case CLASS_PALADIN_RANGER: return "Paladin/Ranger";
    case CLASS_CLERIC:         return "Cleric";
    case CLASS_THIEF:          return "Thief";
    case CLASS_MAGE:           return "Mage";
    case NONE_CLASS:           return "-";
    default:                   return "Unknown";
    }
}

const char *get_alignment_name(uint8_t alignment_id) {
    switch (alignment_id) {
    case ALIGN_LAWFUL_GOOD:     return "Lawful Good";
    case ALIGN_LAWFUL_NEUTRAL:  return "Lawful Neutral";
    case ALIGN_LAWFUL_EVIL:     return "Lawful Evil";
    case ALIGN_NEUTRAL_GOOD:    return "Neutral Good";
    case ALIGN_TRUE_NEUTRAL:    return "True Neutral";
    case ALIGN_NEUTRAL_EVIL:    return "Neutral Evil";
    case ALIGN_CHAOTIC_GOOD:    return "Chaotic Good";
    case ALIGN_CHAOTIC_NEUTRAL: return "Chaotic Neutral";
    case ALIGN_CHAOTIC_EVIL:    return "Chaotic Evil";
    default:                    return "Unknown";
    }
}

const char *get_alignment_short(uint8_t alignment_id) {
    switch (alignment_id) {
    case ALIGN_LAWFUL_GOOD:     return "LG";
    case ALIGN_LAWFUL_NEUTRAL:  return "LN";
    case ALIGN_LAWFUL_EVIL:     return "LE";
    case ALIGN_NEUTRAL_GOOD:    return "NG";
    case ALIGN_TRUE_NEUTRAL:    return "TN";
    case ALIGN_NEUTRAL_EVIL:    return "NE";
    case ALIGN_CHAOTIC_GOOD:    return "CG";
    case ALIGN_CHAOTIC_NEUTRAL: return "CN";
    case ALIGN_CHAOTIC_EVIL:    return "CE";
    default:                    return "??";
    }
}

const char *get_race_name_raw(uint8_t race_id) {
    switch (race_id) {
    case RACE_HUMAN:  return "Human";
    case RACE_ELF:    return "Elf";
    case RACE_DWARF:  return "Dwarf";
    default:          return "Unknown";
    }
}

/* ── ClassSlot ──────────────────────────────────────────────────────────── */

int class_slot_is_active(const ClassSlot *cs) {
    return cs->class_id != NONE_CLASS;
}

/* ── Character Helpers ──────────────────────────────────────────────────── */

int character_active_class_count(const Character *c) {
    int count = 0;
    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (class_slot_is_active(&c->classes[i]))
            count++;
    }
    return count;
}

/*
 * Infer the full AD&D race name from the stored race byte and class combo.
 *
 * The game stores only a "base appearance" byte (0=Human-type, 1=Elf-type).
 * Half-Elf is inferred:
 *   Race 0 + multi-class -> Half-Elf (Humans can't multi-class)
 *   Race 1 + Cleric      -> Half-Elf (Elves can't be Clerics)
 */
const char *character_race_name(const Character *c) {
    int active_count = character_active_class_count(c);
    int is_multiclass = (active_count > 1);
    int has_cleric = 0;

    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (class_slot_is_active(&c->classes[i]) &&
            c->classes[i].class_id == CLASS_CLERIC) {
            has_cleric = 1;
            break;
        }
    }

    if (c->race_id == RACE_HUMAN) {
        if (is_multiclass)
            return "Half-Elf";      /* Humans can't multi-class */
        return "Human";
    }

    if (c->race_id == RACE_ELF) {
        if (has_cleric)
            return "Half-Elf";      /* Elves can't be Clerics */
        if (is_multiclass && active_count > 2)
            return "Half-Elf";      /* Triple multi-class hints Half-Elf */
        return "Elf";
    }

    return get_race_name_raw(c->race_id);
}

void character_class_display(const Character *c, char *buf, size_t buflen) {
    buf[0] = '\0';
    int is_multi = character_active_class_count(c) > 1;
    int first = 1;

    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (!class_slot_is_active(&c->classes[i]))
            continue;

        if (!first && strlen(buf) + 1 < buflen)
            strncat(buf, "/", buflen - strlen(buf) - 1);

        const char *name;
        if (is_multi && c->classes[i].class_id == CLASS_PALADIN_RANGER)
            name = "Fighter";
        else
            name = get_class_name(c->classes[i].class_id);

        strncat(buf, name, buflen - strlen(buf) - 1);
        first = 0;
    }

    if (first)
        strncpy(buf, "None", buflen - 1);
    buf[buflen - 1] = '\0';
}

void character_level_display(const Character *c, char *buf, size_t buflen) {
    char tmp[64] = "";
    int first = 1;

    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (!class_slot_is_active(&c->classes[i]))
            continue;
        char part[16];
        if (c->classes[i].level == NONE_LEVEL)
            snprintf(part, sizeof(part), "%s-", first ? "" : "/");
        else
            snprintf(part, sizeof(part), "%s%u", first ? "" : "/",
                     (unsigned)c->classes[i].level);
        strncat(tmp, part, sizeof(tmp) - strlen(tmp) - 1);
        first = 0;
    }

    if (first)
        snprintf(buf, buflen, "-");
    else
        snprintf(buf, buflen, "L%s", tmp);
}

int character_primary_level(const Character *c) {
    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (class_slot_is_active(&c->classes[i]) &&
            c->classes[i].level != NONE_LEVEL)
            return (int)c->classes[i].level;
    }
    return 0;
}

uint32_t character_primary_xp(const Character *c) {
    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (class_slot_is_active(&c->classes[i]) &&
            c->classes[i].xp != NONE_XP)
            return c->classes[i].xp;
    }
    return 0;
}

AbilityScore *character_ability_by_index(Character *c, int index) {
    switch (index) {
    case ABILITY_STR: return &c->strength;
    case ABILITY_DEX: return &c->dexterity;
    case ABILITY_CON: return &c->constitution;
    case ABILITY_INT: return &c->intelligence;
    case ABILITY_WIS: return &c->wisdom;
    case ABILITY_CHA: return &c->charisma;
    default: return NULL;
    }
}

/* ── ItemDatabase ───────────────────────────────────────────────────────── */

void item_db_init(ItemDatabase *db) {
    db->items = NULL;
    db->count = 0;
}

void item_db_free(ItemDatabase *db) {
    free(db->items);
    db->items = NULL;
    db->count = 0;
}

const char *item_db_get_name(const ItemDatabase *db, int item_id) {
    if (db->items && item_id >= 0 && item_id < db->count)
        return db->items[item_id].name;
    return "Unknown";
}

/* Case-insensitive substring search */
static const char *stristr(const char *haystack, const char *needle) {
    if (!*needle) return haystack;
    for (; *haystack; haystack++) {
        const char *h = haystack;
        const char *n = needle;
        while (*h && *n &&
               tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
            h++;
            n++;
        }
        if (!*n) return haystack;
    }
    return NULL;
}

int item_db_search(const ItemDatabase *db, const char *keyword,
                   int *result_ids, int max_results) {
    int count = 0;
    if (!db->items || !keyword || !keyword[0])
        return 0;

    for (int i = 0; i < db->count && count < max_results; i++) {
        if (stristr(db->items[i].name, keyword))
            result_ids[count++] = i;
    }
    return count;
}

/* ── SaveGame ───────────────────────────────────────────────────────────── */

void savegame_init(SaveGame *sg) {
    memset(sg, 0, sizeof(*sg));
    sg->raw_data = NULL;
}

void savegame_free(SaveGame *sg) {
    free(sg->raw_data);
    sg->raw_data = NULL;
    sg->raw_data_size = 0;
}

void savegame_mark_modified(SaveGame *sg) {
    sg->modified = 1;
}

/* ── Utilities ──────────────────────────────────────────────────────────── */

/*
 * Translate Spanish CD character substitutions to UTF-8.
 * The DreamForge engine used ASCII stand-ins for accented letters.
 * str must have enough room for UTF-8 expansion (~2x).
 */
void translate_spanish_chars(char *str) {
    char temp[256];
    int j = 0;
    for (int i = 0; str[i] != '\0' && j < 254; i++) {
        unsigned char ch = (unsigned char)str[i];
        switch (ch) {
        case '$': temp[j++] = (char)0xC3; temp[j++] = (char)0x89; break; /* E */
        case '%': temp[j++] = (char)0xC3; temp[j++] = (char)0x8D; break; /* I */
        case '&': temp[j++] = (char)0xC3; temp[j++] = (char)0x93; break; /* O */
        case '#': temp[j++] = (char)0xC3; temp[j++] = (char)0x81; break; /* A */
        case '}': temp[j++] = (char)0xC3; temp[j++] = (char)0x91; break; /* N with tilde */
        case '@': temp[j++] = (char)0xC3; temp[j++] = (char)0x9A; break; /* U */
        default:  temp[j++] = str[i]; break;
        }
    }
    temp[j] = '\0';
    strcpy(str, temp);
}

void format_commas(uint32_t val, char *buf, size_t bufsize) {
    char tmp[20];
    int len = snprintf(tmp, sizeof(tmp), "%u", val);

    if (len <= 3 || (size_t)len >= bufsize) {
        strncpy(buf, tmp, bufsize - 1);
        buf[bufsize - 1] = '\0';
        return;
    }

    int commas = (len - 1) / 3;
    int total = len + commas;
    if (total >= (int)bufsize)
        total = (int)bufsize - 1;

    buf[total] = '\0';
    int src = len - 1;
    int dst = total - 1;
    int group = 0;

    while (src >= 0 && dst >= 0) {
        buf[dst--] = tmp[src--];
        group++;
        if (group == 3 && src >= 0 && dst >= 0) {
            buf[dst--] = ',';
            group = 0;
        }
    }
}

void format_item_properties_hex(const uint8_t *props, char *buf, size_t bufsize) {
    snprintf(buf, bufsize, "%02X %02X %02X %02X",
             props[0], props[1], props[2], props[3]);
}
