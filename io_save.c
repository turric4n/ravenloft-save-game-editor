/* Copyright (c) 2026 Enric Fuentes */
/*
 * SAVE.DAT reader/writer - binary serialization for Ravenloft save files.
 *
 * Reads the entire file into a mutable buffer, parses character records,
 * and can write individual field changes back before flushing to disk.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "io_save.h"

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #define getcwd _getcwd
#else
  #include <dirent.h>
  #include <sys/stat.h>
  #include <unistd.h>
#endif

/* ── Low-level binary helpers ───────────────────────────────────────────── */

static uint8_t read_u8(const uint8_t *data, int offset) {
    return data[offset];
}

static uint16_t read_u16(const uint8_t *data, int offset) {
    return (uint16_t)data[offset] | ((uint16_t)data[offset + 1] << 8);
}

static uint32_t read_u32(const uint8_t *data, int offset) {
    return (uint32_t)data[offset] |
           ((uint32_t)data[offset + 1] << 8) |
           ((uint32_t)data[offset + 2] << 16) |
           ((uint32_t)data[offset + 3] << 24);
}

static void write_u8(uint8_t *data, int offset, uint8_t value) {
    data[offset] = value;
}

static void write_u16(uint8_t *data, int offset, uint16_t value) {
    data[offset]     = (uint8_t)(value & 0xFF);
    data[offset + 1] = (uint8_t)((value >> 8) & 0xFF);
}

static void write_u32(uint8_t *data, int offset, uint32_t value) {
    data[offset]     = (uint8_t)(value & 0xFF);
    data[offset + 1] = (uint8_t)((value >> 8) & 0xFF);
    data[offset + 2] = (uint8_t)((value >> 16) & 0xFF);
    data[offset + 3] = (uint8_t)((value >> 24) & 0xFF);
}

static void read_string(const uint8_t *data, int offset, int max_len,
                         char *out, int out_size) {
    int len = 0;
    for (int i = 0; i < max_len && i < out_size - 1; i++) {
        if (data[offset + i] == 0) break;
        out[len++] = (char)data[offset + i];
    }
    out[len] = '\0';
    translate_spanish_chars(out);
}

/* ── Character Parsing ──────────────────────────────────────────────────── */

/*
 * Parse a single character record from the save data.
 * Returns 1 if valid character found, 0 if empty record.
 */
static int parse_character(const uint8_t *data, int record_base,
                           int slot_index, int section, Character *out) {
    memset(out, 0, sizeof(*out));

    /* Read name */
    read_string(data, record_base + RECORD_NAME_OFFSET,
                RECORD_NAME_MAX_LENGTH, out->name, MAX_NAME_BUF);

    /* Check for empty record */
    if (out->name[0] == '\0')
        return 0;

    /* Filter out garbage (all non-printable) */
    int has_alnum = 0;
    for (int i = 0; out->name[i]; i++) {
        if (isalnum((unsigned char)out->name[i])) {
            has_alnum = 1;
            break;
        }
    }
    if (!has_alnum)
        return 0;

    int S = record_base + RECORD_STATS_OFFSET;

    out->record_offset = record_base;
    out->slot_index = slot_index;
    out->section = section;

    /* Identity */
    out->is_npc = (read_u8(data, S + STATS_PC_NPC_FLAG) == NPC_FLAG_VALUE);
    out->portrait_id = read_u8(data, S + STATS_PORTRAIT_ID);
    out->race_id = read_u8(data, S + STATS_RACE);
    out->alignment_id = read_u8(data, S + STATS_ALIGNMENT);
    out->age = read_u16(data, S + STATS_AGE);

    /* Classes (up to 3 slots) */
    out->classes[0].class_id = read_u8(data, S + STATS_CLASS_1);
    out->classes[1].class_id = read_u8(data, S + STATS_CLASS_2);
    out->classes[2].class_id = read_u8(data, S + STATS_CLASS_3);

    out->classes[0].level = read_u16(data, S + STATS_LEVEL_1);
    out->classes[1].level = read_u16(data, S + STATS_LEVEL_2);
    out->classes[2].level = read_u16(data, S + STATS_LEVEL_3);

    out->classes[0].xp = read_u32(data, S + STATS_XP_1);
    out->classes[1].xp = read_u32(data, S + STATS_XP_2);
    out->classes[2].xp = read_u32(data, S + STATS_XP_3);

    /* HP and THAC0 */
    out->hp_current = read_u16(data, S + STATS_HP_CURRENT);
    out->hp_max = read_u16(data, S + STATS_HP_MAX);
    out->thac0 = read_u8(data, S + STATS_THAC0);

    /* Ability scores (6 pairs of base, current) */
    int ab = S + STATS_ABILITIES_OFFSET;
    out->strength.base     = read_u8(data, ab);
    out->strength.current  = read_u8(data, ab + 1);
    out->dexterity.base    = read_u8(data, ab + 2);
    out->dexterity.current = read_u8(data, ab + 3);
    out->constitution.base    = read_u8(data, ab + 4);
    out->constitution.current = read_u8(data, ab + 5);
    out->intelligence.base    = read_u8(data, ab + 6);
    out->intelligence.current = read_u8(data, ab + 7);
    out->wisdom.base    = read_u8(data, ab + 8);
    out->wisdom.current = read_u8(data, ab + 9);
    out->charisma.base    = read_u8(data, ab + 10);
    out->charisma.current = read_u8(data, ab + 11);

    out->exceptional_str.base    = read_u8(data, S + STATS_EXCEPTIONAL_STR_BASE);
    out->exceptional_str.current = read_u8(data, S + STATS_EXCEPTIONAL_STR_CURRENT);

    /* Inventory: read u16 item IDs */
    out->item_count = 0;
    int ff_run = 0;
    int off = S + STATS_ITEMS_START;
    int end = S + STATS_ITEMS_END;

    while (off + 1 <= end && out->item_count < MAX_ITEMS) {
        uint16_t val = read_u16(data, off);
        off += 2;

        if (val == EMPTY_ITEM_SLOT) {
            ff_run++;
            if (ff_run >= INVENTORY_END_SENTINEL_COUNT)
                break;
        } else {
            ff_run = 0;
            if (val < OBJECT_TOTAL_COUNT)
                out->item_ids[out->item_count++] = val;
        }
    }

    return 1;
}

/* ── Extract slot number from directory name ────────────────────────────── */

static int extract_slot_number(const char *dirname) {
    /* Find last path separator to get the basename */
    const char *base = strrchr(dirname, PATH_SEP);
    if (!base) base = strrchr(dirname, '/');
    if (base) base++;
    else base = dirname;

    /* Skip "SAVE" prefix (case-insensitive) */
    if (strncasecmp(base, "SAVE", 4) != 0)
        return 0;

    return atoi(base + 4);
}

/* ── SaveGame Loading ───────────────────────────────────────────────────── */

int load_save(const char *save_dir, SaveGame *out) {
    savegame_init(out);

    /* Build path to SAVE.DAT */
    char save_path[MAX_PATH_LEN];
    snprintf(save_path, sizeof(save_path), "%s%c%s",
             save_dir, PATH_SEP, SAVE_FILENAME);

    FILE *f = fopen(save_path, "rb");
    if (!f) {
        fprintf(stderr, "ERROR: Cannot open %s\n", save_path);
        return -1;
    }

    /* Read entire file */
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    out->raw_data = (uint8_t *)malloc((size_t)file_size);
    if (!out->raw_data) {
        fclose(f);
        return -1;
    }
    out->raw_data_size = (size_t)file_size;

    if (fread(out->raw_data, 1, (size_t)file_size, f) != (size_t)file_size) {
        free(out->raw_data);
        out->raw_data = NULL;
        fclose(f);
        return -1;
    }
    fclose(f);

    /* Store file path */
    strncpy(out->file_path, save_path, MAX_PATH_LEN - 1);
    out->file_path[MAX_PATH_LEN - 1] = '\0';

    /* Read header text */
    read_string(out->raw_data, HEADER_OFFSET, 16,
                out->header_text, MAX_NAME_BUF);

    /* Extract slot number */
    out->slot_number = extract_slot_number(save_dir);

    /* Parse party members */
    out->party_count = 0;
    for (int i = 0; i < PARTY_SLOT_COUNT; i++) {
        int base = PARTY_OFFSET + i * CHARACTER_RECORD_SIZE;
        Character ch;
        if (parse_character(out->raw_data, base, i, SECTION_PARTY, &ch))
            out->party[out->party_count++] = ch;
    }

    /* Parse NPC roster */
    out->npc_count = 0;
    for (int i = 0; i < NPC_ROSTER_COUNT; i++) {
        int base = NPC_ROSTER_OFFSET + i * CHARACTER_RECORD_SIZE;
        Character ch;
        if (parse_character(out->raw_data, base, i, SECTION_NPC, &ch))
            out->npcs[out->npc_count++] = ch;
    }

    out->modified = 0;
    return 0;
}

/* ── Field Writers ──────────────────────────────────────────────────────── */

void write_hp(SaveGame *save, Character *ch,
              uint16_t hp_current, uint16_t hp_max) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    write_u16(save->raw_data, S + STATS_HP_CURRENT, hp_current);
    write_u16(save->raw_data, S + STATS_HP_MAX, hp_max);
    ch->hp_current = hp_current;
    ch->hp_max = hp_max;
    savegame_mark_modified(save);
}

void write_level_xp(SaveGame *save, Character *ch,
                    int slot_index, uint16_t level, uint32_t xp) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    static const int level_offsets[] = { STATS_LEVEL_1, STATS_LEVEL_2, STATS_LEVEL_3 };
    static const int xp_offsets[] = { STATS_XP_1, STATS_XP_2, STATS_XP_3 };

    if (slot_index < 0 || slot_index >= MAX_CLASS_SLOTS) return;

    write_u16(save->raw_data, S + level_offsets[slot_index], level);
    write_u32(save->raw_data, S + xp_offsets[slot_index], xp);
    ch->classes[slot_index].level = level;
    ch->classes[slot_index].xp = xp;
    savegame_mark_modified(save);
}

void write_ability_score(SaveGame *save, Character *ch,
                         int ability_index, uint8_t base, uint8_t current) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    int offset = S + STATS_ABILITIES_OFFSET + ability_index * 2;
    write_u8(save->raw_data, offset, base);
    write_u8(save->raw_data, offset + 1, current);

    AbilityScore *ab = character_ability_by_index(ch, ability_index);
    if (ab) {
        ab->base = base;
        ab->current = current;
    }
    savegame_mark_modified(save);
}

void write_exceptional_str(SaveGame *save, Character *ch,
                           uint8_t base, uint8_t current) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    write_u8(save->raw_data, S + STATS_EXCEPTIONAL_STR_BASE, base);
    write_u8(save->raw_data, S + STATS_EXCEPTIONAL_STR_CURRENT, current);
    ch->exceptional_str.base = base;
    ch->exceptional_str.current = current;
    savegame_mark_modified(save);
}

void write_thac0(SaveGame *save, Character *ch, uint8_t thac0) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    write_u8(save->raw_data, S + STATS_THAC0, thac0);
    ch->thac0 = thac0;
    savegame_mark_modified(save);
}

void write_name(SaveGame *save, Character *ch, const char *name) {
    int offset = ch->record_offset + RECORD_NAME_OFFSET;
    int copy_len = (int)strlen(name);
    if (copy_len > RECORD_NAME_MAX_LENGTH - 1)
        copy_len = RECORD_NAME_MAX_LENGTH - 1;

    /* Write name bytes + null padding */
    memcpy(&save->raw_data[offset], name, (size_t)copy_len);
    memset(&save->raw_data[offset + copy_len], 0,
           (size_t)(RECORD_NAME_MAX_LENGTH - copy_len));

    strncpy(ch->name, name, MAX_NAME_BUF - 1);
    ch->name[MAX_NAME_BUF - 1] = '\0';
    savegame_mark_modified(save);
}

void write_inventory(SaveGame *save, Character *ch,
                     const uint16_t *item_ids, int count) {
    int S = ch->record_offset + RECORD_STATS_OFFSET;
    int slot_offset = S + STATS_ITEMS_START;
    int total_bytes = STATS_ITEMS_END - STATS_ITEMS_START;

    /* Fill entire area with 0xFFFF */
    for (int i = 0; i < total_bytes; i += 2)
        write_u16(save->raw_data, slot_offset + i, EMPTY_ITEM_SLOT);

    /* Write item IDs */
    for (int i = 0; i < count && i * 2 < total_bytes; i++)
        write_u16(save->raw_data, slot_offset + i * 2, item_ids[i]);

    /* Update character struct */
    ch->item_count = count < MAX_ITEMS ? count : MAX_ITEMS;
    for (int i = 0; i < ch->item_count; i++)
        ch->item_ids[i] = item_ids[i];

    savegame_mark_modified(save);
}

/* ── File Copy Helper ───────────────────────────────────────────────────── */

static int copy_file(const char *src, const char *dst) {
    FILE *fin = fopen(src, "rb");
    if (!fin) return -1;
    FILE *fout = fopen(dst, "wb");
    if (!fout) { fclose(fin); return -1; }

    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fin)) > 0) {
        if (fwrite(buf, 1, n, fout) != n) {
            fclose(fin);
            fclose(fout);
            return -1;
        }
    }

    fclose(fin);
    fclose(fout);
    return 0;
}

/* ── Save to Disk ───────────────────────────────────────────────────────── */

int savegame_save_to_disk(SaveGame *sg, int backup) {
    if (backup) {
        char backup_path[MAX_PATH_LEN];
        strncpy(backup_path, sg->file_path, sizeof(backup_path) - 1);
        backup_path[sizeof(backup_path) - 1] = '\0';

        char *dot = strrchr(backup_path, '.');
        if (dot)
            strcpy(dot, ".BAK");
        else
            strncat(backup_path, ".BAK",
                    sizeof(backup_path) - strlen(backup_path) - 1);

        copy_file(sg->file_path, backup_path);
    }

    FILE *f = fopen(sg->file_path, "wb");
    if (!f) {
        fprintf(stderr, "ERROR: Cannot write to %s\n", sg->file_path);
        return -1;
    }

    if (fwrite(sg->raw_data, 1, sg->raw_data_size, f) != sg->raw_data_size) {
        fclose(f);
        return -1;
    }

    fclose(f);
    sg->modified = 0;
    return 0;
}

/* ── Save Slot Discovery ────────────────────────────────────────────────── */

static int file_exists(const char *path) {
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return (attrs != INVALID_FILE_ATTRIBUTES);
#else
    struct stat st;
    return (stat(path, &st) == 0);
#endif
}

#ifdef _WIN32

int find_save_slots(const char *game_dir, char slots[][MAX_PATH_LEN],
                    int max_slots) {
    char pattern[MAX_PATH_LEN];
    snprintf(pattern, sizeof(pattern), "%s\\*", game_dir);

    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return 0;

    int count = 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            continue;
        if (strncasecmp(fd.cFileName, "SAVE", 4) != 0)
            continue;
        /* Must have a digit after SAVE */
        if (!isdigit((unsigned char)fd.cFileName[4]))
            continue;

        char save_path[MAX_PATH_LEN];
        snprintf(save_path, sizeof(save_path), "%s\\%s\\%s",
                 game_dir, fd.cFileName, SAVE_FILENAME);

        if (!file_exists(save_path))
            continue;

        if (count < max_slots) {
            snprintf(slots[count], MAX_PATH_LEN, "%s\\%s",
                     game_dir, fd.cFileName);
            count++;
        }
    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);

    /* Sort alphabetically */
    qsort(slots, (size_t)count, MAX_PATH_LEN,
          (int (*)(const void *, const void *))strcmp);
    return count;
}

#else /* POSIX */

int find_save_slots(const char *game_dir, char slots[][MAX_PATH_LEN],
                    int max_slots) {
    DIR *dir = opendir(game_dir);
    if (!dir) return 0;

    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && count < max_slots) {
        if (strncasecmp(entry->d_name, "SAVE", 4) != 0)
            continue;
        if (!isdigit((unsigned char)entry->d_name[4]))
            continue;

        char fullpath[MAX_PATH_LEN];
        snprintf(fullpath, sizeof(fullpath), "%s/%s",
                 game_dir, entry->d_name);

        struct stat st;
        if (stat(fullpath, &st) != 0 || !S_ISDIR(st.st_mode))
            continue;

        char save_path[MAX_PATH_LEN];
        snprintf(save_path, sizeof(save_path), "%s/%s/%s",
                 game_dir, entry->d_name, SAVE_FILENAME);
        if (stat(save_path, &st) != 0)
            continue;

        strncpy(slots[count], fullpath, MAX_PATH_LEN - 1);
        slots[count][MAX_PATH_LEN - 1] = '\0';
        count++;
    }

    closedir(dir);
    qsort(slots, (size_t)count, MAX_PATH_LEN,
          (int (*)(const void *, const void *))strcmp);
    return count;
}

#endif
