/* Copyright (c) 2026 Enric Fuentes */
/*
 * Models - struct definitions for game entities.
 *
 * Character, Item, ItemDatabase, SaveGame structs and associated
 * helper function declarations.
 */

#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>
#include <stddef.h>
#include "constants.h"

/* ── AbilityScore ───────────────────────────────────────────────────────── */

typedef struct {
    uint8_t base;       /* Permanent value */
    uint8_t current;    /* Effective value (after buffs/debuffs/drain) */
} AbilityScore;

/* ── ClassSlot ──────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t  class_id;  /* Class identifier (see CLASS_* constants) */
    uint16_t level;     /* Current level (0xFFFF = N/A) */
    uint32_t xp;        /* Experience points (0xFFFFFFFF = N/A) */
} ClassSlot;

int class_slot_is_active(const ClassSlot *cs);

/* ── Character ──────────────────────────────────────────────────────────── */

typedef struct {
    /* Tracking (used for save/load) */
    int          record_offset;  /* Absolute byte offset in SAVE.DAT */
    int          slot_index;     /* 0-3 for party, 0-9 for NPC roster */
    int          section;        /* SECTION_PARTY or SECTION_NPC */

    /* Identity */
    char         name[MAX_NAME_BUF];
    int          is_npc;
    uint8_t      portrait_id;
    uint8_t      race_id;
    uint8_t      alignment_id;
    uint16_t     age;

    /* Classes (1 to 3 slots) */
    ClassSlot    classes[MAX_CLASS_SLOTS];

    /* Combat */
    uint16_t     hp_current;
    uint16_t     hp_max;
    uint8_t      thac0;

    /* Ability Scores */
    AbilityScore strength;
    AbilityScore dexterity;
    AbilityScore constitution;
    AbilityScore intelligence;
    AbilityScore wisdom;
    AbilityScore charisma;
    AbilityScore exceptional_str;

    /* Inventory */
    uint16_t     item_ids[MAX_ITEMS];
    int          item_count;
} Character;

/* Character helper functions */
const char *get_class_name(uint8_t class_id);
const char *get_alignment_name(uint8_t alignment_id);
const char *get_alignment_short(uint8_t alignment_id);
const char *get_race_name_raw(uint8_t race_id);
const char *character_race_name(const Character *c);
void        character_class_display(const Character *c, char *buf, size_t buflen);
void        character_level_display(const Character *c, char *buf, size_t buflen);
int         character_primary_level(const Character *c);
uint32_t    character_primary_xp(const Character *c);
int         character_active_class_count(const Character *c);
AbilityScore *character_ability_by_index(Character *c, int index);

/* ── Item ───────────────────────────────────────────────────────────────── */

typedef struct {
    int     id;                                /* Index in OBJECTS.DAT */
    char    name[MAX_ITEM_NAME_BUF];           /* Display name */
    uint8_t properties[OBJECT_PROPERTIES_SIZE]; /* First 4 bytes (type/flags) */
} Item;

/* ── ItemDatabase ───────────────────────────────────────────────────────── */

typedef struct {
    Item *items;    /* Dynamically allocated array */
    int   count;    /* Number of items */
} ItemDatabase;

void        item_db_init(ItemDatabase *db);
void        item_db_free(ItemDatabase *db);
const char *item_db_get_name(const ItemDatabase *db, int item_id);
int         item_db_search(const ItemDatabase *db, const char *keyword,
                           int *result_ids, int max_results);

/* ── SaveGame ───────────────────────────────────────────────────────────── */

typedef struct {
    int       slot_number;                 /* Save slot index (e.g. 2 for SAVE02) */
    char      file_path[MAX_PATH_LEN];     /* Full path to SAVE.DAT */
    char      header_text[MAX_NAME_BUF];   /* First 16 bytes decoded */
    uint8_t  *raw_data;                    /* Mutable copy of entire file */
    size_t    raw_data_size;
    Character party[PARTY_SLOT_COUNT];     /* Up to 4 party members */
    int       party_count;
    Character npcs[NPC_ROSTER_COUNT];      /* Up to 10 NPCs */
    int       npc_count;
    int       modified;                    /* True if edits were made */
} SaveGame;

void savegame_init(SaveGame *sg);
void savegame_free(SaveGame *sg);
void savegame_mark_modified(SaveGame *sg);

/* ── Utilities ──────────────────────────────────────────────────────────── */

void translate_spanish_chars(char *str);
void format_commas(uint32_t val, char *buf, size_t bufsize);
void format_item_properties_hex(const uint8_t *props, char *buf, size_t bufsize);

#endif /* MODELS_H */
