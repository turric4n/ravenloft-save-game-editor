/* Copyright (c) 2026 Enric Fuentes */
/*
 * OBJECTS.DAT reader - loads the game's item database.
 *
 * Each object record in OBJECTS.DAT is 65 bytes:
 *   +0..+3  (4 bytes)  Item properties (type/flags)
 *   +4..+64 (61 bytes) Item name (null-terminated ASCII)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io_objects.h"

int load_objects(const char *objects_path, ItemDatabase *db) {
    FILE *f = fopen(objects_path, "rb");
    if (!f) {
        fprintf(stderr, "ERROR: Cannot open %s\n", objects_path);
        return -1;
    }

    /* Get file size */
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (file_size < OBJECT_RECORD_SIZE) {
        fprintf(stderr, "ERROR: OBJECTS.DAT too small (%ld bytes)\n", file_size);
        fclose(f);
        return -1;
    }

    /* Read entire file */
    uint8_t *data = (uint8_t *)malloc((size_t)file_size);
    if (!data) {
        fclose(f);
        return -1;
    }
    if (fread(data, 1, (size_t)file_size, f) != (size_t)file_size) {
        free(data);
        fclose(f);
        return -1;
    }
    fclose(f);

    int record_count = (int)(file_size / OBJECT_RECORD_SIZE);

    db->items = (Item *)calloc((size_t)record_count, sizeof(Item));
    if (!db->items) {
        free(data);
        return -1;
    }
    db->count = record_count;

    for (int i = 0; i < record_count; i++) {
        int offset = i * OBJECT_RECORD_SIZE;
        Item *item = &db->items[i];
        item->id = i;

        /* Copy properties */
        memcpy(item->properties, &data[offset], OBJECT_PROPERTIES_SIZE);

        /* Read name (null-terminated ASCII) */
        const uint8_t *name_raw = &data[offset + OBJECT_NAME_OFFSET];
        int name_len = 0;
        for (int j = 0; j < OBJECT_NAME_MAX_LENGTH; j++) {
            if (name_raw[j] == 0) break;
            name_len = j + 1;
        }

        /* Copy name bytes, strip trailing whitespace */
        if (name_len > 0 && name_len < MAX_ITEM_NAME_BUF) {
            memcpy(item->name, name_raw, (size_t)name_len);
            item->name[name_len] = '\0';
        } else {
            item->name[0] = '\0';
        }

        /* Trim trailing spaces */
        int end = (int)strlen(item->name) - 1;
        while (end >= 0 && item->name[end] == ' ')
            item->name[end--] = '\0';

        /* Apply Spanish character translation */
        translate_spanish_chars(item->name);
    }

    free(data);
    return 0;
}
