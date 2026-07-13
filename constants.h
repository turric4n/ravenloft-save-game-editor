/* Copyright (c) 2026 Enric Fuentes */
/*
 * Ravenloft: Strahd's Possession - Save File Constants
 *
 * Every magic number, offset, and sentinel value used in the SAVE.DAT
 * binary format for the MS-DOS game by DreamForge Intertainment (1994).
 *
 * ENDIANNESS: All multi-byte values in SAVE.DAT are Little-Endian.
 */

#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <stdint.h>

/* ── Platform Compatibility ─────────────────────────────────────────────── */

#if defined(_WIN32)
  #include <string.h>
  #define strcasecmp  _stricmp
  #define strncasecmp _strnicmp
  #define PATH_SEP    '\\'
  #define PATH_SEP_STR "\\"
#elif defined(__MSDOS__) || defined(__DJGPP__) || defined(MSDOS)
  #include <strings.h>
  #define PATH_SEP    '\\'
  #define PATH_SEP_STR "\\"
#else
  #include <strings.h>
  #define PATH_SEP    '/'
  #define PATH_SEP_STR "/"
#endif

/* ── File Names ─────────────────────────────────────────────────────────── */

#define SAVE_FILENAME       "SAVE.DAT"
#define OBJECTS_FILENAME    "OBJECTS.DAT"

/* ── File Structure ─────────────────────────────────────────────────────── */

#define SAVE_FILE_SIZE              9354

#define HEADER_OFFSET               0x0000
#define HEADER_SIZE                 50

#define PARTY_OFFSET                0x0032
#define PARTY_SLOT_COUNT            4

#define GAME_STATE_OFFSET           0x0952
#define GAME_STATE_SIZE             1043

#define NPC_ROSTER_OFFSET           0x0D65
#define NPC_ROSTER_COUNT            10

/* ── Character Record Layout (584 bytes = 0x248) ───────────────────────── */

#define CHARACTER_RECORD_SIZE       0x248

#define RECORD_PRENAME_OFFSET       0x00
#define RECORD_PRENAME_SIZE         69
#define RECORD_NAME_OFFSET          0x45
#define RECORD_NAME_MAX_LENGTH      16
#define RECORD_STATS_OFFSET         0x55

/* ── Stats Block Field Offsets (relative to record + 0x55) ──────────────── */

#define STATS_PC_NPC_FLAG                0
#define STATS_UNKNOWN_01                 1
#define STATS_PORTRAIT_ID                2
#define STATS_RACE                       3
#define STATS_CLASS_1                    4
#define STATS_ALIGNMENT                  5
#define STATS_CLASS_2                    6
#define STATS_CLASS_3                    7
#define STATS_AGE                        8
#define STATS_SUB_FLAG                   10
#define STATS_CONSTANT_0A                11
#define STATS_HP_CURRENT                 12
#define STATS_HP_MAX                     14
#define STATS_LEVEL_1                    16
#define STATS_LEVEL_2                    18
#define STATS_LEVEL_3                    20
#define STATS_XP_1                       22
#define STATS_XP_2                       26
#define STATS_XP_3                       30
#define STATS_ABILITIES_OFFSET           34
#define STATS_STR_BASE                   34
#define STATS_STR_CURRENT                35
#define STATS_DEX_BASE                   36
#define STATS_DEX_CURRENT                37
#define STATS_CON_BASE                   38
#define STATS_CON_CURRENT                39
#define STATS_INT_BASE                   40
#define STATS_INT_CURRENT                41
#define STATS_WIS_BASE                   42
#define STATS_WIS_CURRENT                43
#define STATS_CHA_BASE                   44
#define STATS_CHA_CURRENT                45
#define STATS_EXCEPTIONAL_STR_BASE       46
#define STATS_EXCEPTIONAL_STR_CURRENT    47
#define STATS_ITEMS_START                48
#define STATS_ITEMS_END                  248
#define STATS_MAX_ITEM_SLOTS             ((STATS_ITEMS_END - STATS_ITEMS_START) / 2)
#define STATS_THAC0                      250

/* ── Class Identifiers ──────────────────────────────────────────────────── */

#define CLASS_FIGHTER            0
#define CLASS_PALADIN_RANGER     1
#define CLASS_CLERIC             3
#define CLASS_THIEF              4
#define CLASS_MAGE               5
#define NONE_CLASS               0xFF

/* ── Race Identifiers ───────────────────────────────────────────────────── */

#define RACE_HUMAN               0
#define RACE_ELF                 1
#define RACE_DWARF               2

/* ── Alignment Identifiers ──────────────────────────────────────────────── */

#define ALIGN_LAWFUL_GOOD        0
#define ALIGN_LAWFUL_NEUTRAL     1
#define ALIGN_LAWFUL_EVIL        2
#define ALIGN_NEUTRAL_GOOD       3
#define ALIGN_TRUE_NEUTRAL       4
#define ALIGN_NEUTRAL_EVIL       5
#define ALIGN_CHAOTIC_GOOD       6
#define ALIGN_CHAOTIC_NEUTRAL    7
#define ALIGN_CHAOTIC_EVIL       8

/* ── Sentinel / Null Values ─────────────────────────────────────────────── */

#define NPC_FLAG_VALUE                  0x80
#define PC_FLAG_VALUE                   0x00
#define NONE_LEVEL                      0xFFFF
#define NONE_XP                         0xFFFFFFFFU
#define EMPTY_ITEM_SLOT                 0xFFFF
#define INVENTORY_END_SENTINEL_COUNT    5

/* ── OBJECTS.DAT Format ─────────────────────────────────────────────────── */

#define OBJECT_RECORD_SIZE       65
#define OBJECT_PROPERTIES_SIZE   4
#define OBJECT_NAME_OFFSET       4
#define OBJECT_NAME_MAX_LENGTH   61
#define OBJECT_TOTAL_COUNT       336

/* ── AD&D 2e Rules Constants ────────────────────────────────────────────── */

#define ABILITY_MIN              3
#define ABILITY_MAX              18
#define EXCEPTIONAL_STR_MIN      1
#define EXCEPTIONAL_STR_MAX      100
#define LEVEL_MIN                1
#define LEVEL_MAX                20
#define HP_MIN                   1
#define HP_MAX                   999
#define THAC0_MIN                1
#define THAC0_MAX                20

/* ── Limits ─────────────────────────────────────────────────────────────── */

#define MAX_PATH_LEN             260
#define MAX_SAVE_SLOTS           100
#define MAX_NAME_BUF             34      /* Room for UTF-8 expansion */
#define MAX_ITEM_NAME_BUF        128     /* Room for UTF-8 expansion */
#define MAX_ITEMS                100
#define MAX_CLASS_SLOTS          3

/* ── Character Section ──────────────────────────────────────────────────── */

#define SECTION_PARTY            0
#define SECTION_NPC              1

/* ── Ability Indices ────────────────────────────────────────────────────── */

#define ABILITY_STR              0
#define ABILITY_DEX              1
#define ABILITY_CON              2
#define ABILITY_INT              3
#define ABILITY_WIS              4
#define ABILITY_CHA              5
#define NUM_ABILITIES            6

#endif /* CONSTANTS_H */
