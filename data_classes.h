/* Copyright (c) 2026 Enric Fuentes */
/*
 * AD&D 2nd Edition class definitions for Ravenloft: Strahd's Possession.
 *
 * Contains class descriptions, hit dice, allowed races, and special notes.
 */

#ifndef DATA_CLASSES_H
#define DATA_CLASSES_H

#include "constants.h"

/* Static definition of an AD&D 2e character class. */
typedef struct {
    int         id;             /* Game engine class ID */
    const char *name;           /* Primary display name */
    const char *hit_die;        /* Hit die type rolled per level */
    const char *prime_ability;  /* Primary ability score */
    const char *description;    /* Brief class description */
} ClassDefinition;

const ClassDefinition *get_class_definition(int class_id);
const char *get_class_def_name(int class_id);

#endif /* DATA_CLASSES_H */
