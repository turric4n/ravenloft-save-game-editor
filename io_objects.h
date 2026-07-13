/* Copyright (c) 2026 Enric Fuentes */
/*
 * OBJECTS.DAT reader - loads the game's item database.
 */

#ifndef IO_OBJECTS_H
#define IO_OBJECTS_H

#include "models.h"

/*
 * Load all items from an OBJECTS.DAT file.
 * Returns 0 on success, -1 on error.
 * On success, db->items is dynamically allocated (caller must free with item_db_free).
 */
int load_objects(const char *objects_path, ItemDatabase *db);

#endif /* IO_OBJECTS_H */
