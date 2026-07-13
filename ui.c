/* Copyright (c) 2026 Enric Fuentes */
/*
 * Ravenloft Save Editor - Console UI implementation.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ui.h"
#include "io_objects.h"
#include "io_save.h"
#include "data_rules.h"

#ifdef _WIN32
  #include <windows.h>
#endif

/* ── Ability Info Tables ────────────────────────────────────────────────── */

static const char *ABILITY_NAMES[NUM_ABILITIES] = {
    "Strength", "Dexterity", "Constitution",
    "Intelligence", "Wisdom", "Charisma"
};

static const char *ABILITY_SHORT[NUM_ABILITIES] = {
    "STR", "DEX", "CON", "INT", "WIS", "CHA"
};

/* ── Input Helpers ──────────────────────────────────────────────────────── */

static void clear_screen(void) {
#if defined(_WIN32) || defined(__MSDOS__) || defined(__DJGPP__) || defined(MSDOS)
    system("cls");
#else
    system("clear");
#endif
}

static void read_line(char *buf, int bufsize) {
    if (fgets(buf, bufsize, stdin)) {
        /* Strip newline */
        int len = (int)strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = '\0';
    }
}

static void prompt_string(const char *prompt, char *buf, int bufsize,
                          const char *default_val) {
    printf("  %s" COL_YELLOW " [%s]" COL_RESET ": ", prompt, default_val);
    fflush(stdout);
    read_line(buf, bufsize);
    if (buf[0] == '\0')
        strncpy(buf, default_val, (size_t)(bufsize - 1));
    buf[bufsize - 1] = '\0';
}

static int prompt_int(const char *prompt, int default_val) {
    char buf[64];
    printf("  %s" COL_YELLOW " [%d]" COL_RESET ": ", prompt, default_val);
    fflush(stdout);
    read_line(buf, sizeof(buf));
    if (buf[0] == '\0')
        return default_val;
    return atoi(buf);
}

static int prompt_confirm(const char *prompt, int default_yes) {
    char buf[16];
    printf("  %s" COL_YELLOW " [%s]" COL_RESET ": ",
           prompt, default_yes ? "Y/n" : "y/N");
    fflush(stdout);
    read_line(buf, sizeof(buf));
    if (buf[0] == '\0')
        return default_yes;
    return (buf[0] == 'y' || buf[0] == 'Y');
}

static void wait_enter(void) {
    char buf[16];
    printf("  " COL_DIM "Press Enter to continue..." COL_RESET);
    fflush(stdout);
    read_line(buf, sizeof(buf));
}

/* ── Banner ─────────────────────────────────────────────────────────────── */

static void show_banner(void) {
    printf(COL_RED COL_BOLD);
    printf("  ######     ###    ##     ## ######## ##    ## ##        #######  ######## ######## \n");
    printf("  ##    ##  ## ##   ##     ## ##       ###   ## ##       ##     ## ##          ##    \n");
    printf(COL_YELLOW);
    printf("  ######   ##   ##  ##     ## ######   ## ## ## ##       ##     ## ######      ##    \n");
    printf("  ##   ##  #######   ##   ##  ##       ##  #### ##       ##     ## ##          ##    \n");
    printf(COL_RED);
    printf("  ##    ## ##     ##  ## ##   ##       ##   ### ##       ##     ## ##          ##    \n");
    printf("  ##    ## ##     ##   ###    ######## ##    ## ########  #######  ##          ##    \n");
    printf(COL_RESET COL_BOLD COL_WHITE);
    printf("         Strahd's Possession - Save Game Editor\n");
    printf(COL_RESET COL_DIM);
    printf("         DreamForge Intertainment - AD&D 2nd Edition\n");
    printf(COL_RESET "\n");
}

/* ── Table Helpers ──────────────────────────────────────────────────────── */

static void print_separator(int width) {
    for (int i = 0; i < width; i++) putchar('-');
    putchar('\n');
}

/* ── Party / NPC Table ──────────────────────────────────────────────────── */

static void show_party_table(const Character *chars, int count,
                             const char *title) {
    printf(COL_CYAN COL_BOLD "\n  %s\n" COL_RESET, title);
    print_separator(110);
    printf("  " COL_CYAN COL_BOLD
           "%-3s %-14s %-10s %-20s %-5s %-9s %-8s %-5s "
           "%-4s %-4s %-4s %-4s %-4s %-4s %-5s"
           COL_RESET "\n",
           "#", "Name", "Race", "Class", "Align", "Lvl", "HP",
           "THAC0", "STR", "DEX", "CON", "INT", "WIS", "CHA", "Items");
    print_separator(110);

    for (int i = 0; i < count; i++) {
        const Character *c = &chars[i];
        char class_buf[64], level_buf[32];
        character_class_display(c, class_buf, sizeof(class_buf));
        character_level_display(c, level_buf, sizeof(level_buf));

        const char *hp_col = COL_GREEN;
        if (c->hp_current <= 0) hp_col = COL_RED;
        else if (c->hp_current < c->hp_max) hp_col = COL_YELLOW;

        printf("  %-3d %-14s %-10s %-20s %-5s %-9s %s%u/%u" COL_RESET
               " %*s%-5u %-4u %-4u %-4u %-4u %-4u %-4u %-5d\n",
               i + 1, c->name, character_race_name(c), class_buf,
               get_alignment_short(c->alignment_id), level_buf,
               hp_col, (unsigned)c->hp_current, (unsigned)c->hp_max,
               (int)(8 - snprintf(NULL, 0, "%u/%u",
                   (unsigned)c->hp_current, (unsigned)c->hp_max)), "",
               (unsigned)c->thac0,
               (unsigned)c->strength.current,
               (unsigned)c->dexterity.current,
               (unsigned)c->constitution.current,
               (unsigned)c->intelligence.current,
               (unsigned)c->wisdom.current,
               (unsigned)c->charisma.current,
               c->item_count);
    }
    print_separator(110);
    printf("\n");
}

/* ── Character Sheet ────────────────────────────────────────────────────── */

static void show_character_sheet(const Character *ch, const ItemDatabase *db) {
    char class_buf[64];
    character_class_display(ch, class_buf, sizeof(class_buf));

    printf(COL_RED COL_BOLD "\n  === %s ===" COL_RESET "\n", ch->name);
    printf("  %s | %s%s" COL_RESET " | %s%s" COL_RESET
           " | %s%s" COL_RESET " | Age %s%u" COL_RESET "\n",
           ch->is_npc ? COL_DIM "NPC" COL_RESET : COL_GREEN "PC" COL_RESET,
           COL_WHITE, character_race_name(ch),
           COL_WHITE, class_buf,
           COL_WHITE, get_alignment_name(ch->alignment_id),
           COL_WHITE, (unsigned)ch->age);

    /* HP + THAC0 */
    const char *hp_col = COL_GREEN;
    if (ch->hp_current <= 0) hp_col = COL_RED;
    else if (ch->hp_current < ch->hp_max) hp_col = COL_YELLOW;

    printf("\n  HP: %s%u" COL_RESET " / %s%u" COL_RESET
           "    THAC0: %s%u" COL_RESET,
           hp_col, (unsigned)ch->hp_current,
           COL_WHITE, (unsigned)ch->hp_max,
           COL_WHITE, (unsigned)ch->thac0);

    if (ch->exceptional_str.current > 0)
        printf("    STR: %s%u" COL_RESET "/" COL_MAGENTA "%02u" COL_RESET,
               COL_WHITE, (unsigned)ch->strength.current,
               (unsigned)ch->exceptional_str.current);

    printf("\n");

    /* Ability Scores */
    printf(COL_CYAN COL_BOLD "\n  %-5s %-5s %-5s %-20s" COL_RESET "\n",
           "", "Base", "Curr", "Bonus");
    print_separator(40);

    const AbilityScore *abilities[] = {
        &ch->strength, &ch->dexterity, &ch->constitution,
        &ch->intelligence, &ch->wisdom, &ch->charisma
    };

    for (int i = 0; i < NUM_ABILITIES; i++) {
        char bonus[32] = "";

        if (i == ABILITY_STR) {
            int hit = str_to_hit_bonus(abilities[i]->current,
                                       ch->exceptional_str.current);
            int dmg = str_damage_bonus(abilities[i]->current,
                                       ch->exceptional_str.current);
            snprintf(bonus, sizeof(bonus), "Hit:%+d Dmg:%+d", hit, dmg);
        } else if (i == ABILITY_DEX) {
            int ac = dex_ac_bonus(abilities[i]->current);
            snprintf(bonus, sizeof(bonus), "AC:%+d", ac);
        } else if (i == ABILITY_CON) {
            int is_war = 0;
            for (int j = 0; j < MAX_CLASS_SLOTS; j++) {
                if (class_slot_is_active(&ch->classes[j]) &&
                    (ch->classes[j].class_id == CLASS_FIGHTER ||
                     ch->classes[j].class_id == CLASS_PALADIN_RANGER))
                    is_war = 1;
            }
            int hp = con_hp_bonus(abilities[i]->current, is_war);
            snprintf(bonus, sizeof(bonus), "HP/Lvl:%+d", hp);
        }

        printf("  " COL_YELLOW "%-5s" COL_RESET " %-5u %-5u %-20s\n",
               ABILITY_SHORT[i],
               (unsigned)abilities[i]->base,
               (unsigned)abilities[i]->current,
               bonus);
    }

    /* Class/Level/XP */
    printf(COL_MAGENTA COL_BOLD "\n  %-16s %-6s %-12s %-12s" COL_RESET "\n",
           "Class", "Level", "XP", "Next Lvl XP");
    print_separator(50);

    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        const ClassSlot *cs = &ch->classes[i];
        if (!class_slot_is_active(cs))
            continue;

        char xp_buf[20];
        if (cs->xp == NONE_XP)
            strcpy(xp_buf, "-");
        else
            format_commas(cs->xp, xp_buf, sizeof(xp_buf));

        char next_buf[20] = "-";
        int next_xp = xp_for_level(cs->class_id, (int)cs->level + 1);
        if (next_xp >= 0)
            format_commas((uint32_t)next_xp, next_buf, sizeof(next_buf));

        printf("  %-16s %-6u %-12s %-12s\n",
               get_class_name(cs->class_id),
               (cs->level == NONE_LEVEL) ? 0 : (unsigned)cs->level,
               xp_buf, next_buf);
    }

    /* Inventory */
    if (ch->item_count > 0) {
        printf(COL_YELLOW COL_BOLD "\n  Inventory (%d items)\n" COL_RESET,
               ch->item_count);
        print_separator(50);
        for (int i = 0; i < ch->item_count; i++) {
            const char *name = item_db_get_name(db, ch->item_ids[i]);
            printf("  " COL_DIM "%2d." COL_RESET " " COL_WHITE "#%3d" COL_RESET
                   " %s\n", i + 1, ch->item_ids[i], name);
        }
    } else {
        printf(COL_DIM "\n  Inventory: (empty)\n" COL_RESET);
    }
    printf("\n");
}

/* ── Character Editor ───────────────────────────────────────────────────── */

static void edit_name(EditorState *state, Character *ch) {
    printf("  Current name: " COL_WHITE "%s" COL_RESET "\n", ch->name);
    char new_name[MAX_NAME_BUF];
    prompt_string("New name (max 15 chars)", new_name, sizeof(new_name), ch->name);
    new_name[15] = '\0';
    if (new_name[0] && strcmp(new_name, ch->name) != 0) {
        write_name(&state->current_save, ch, new_name);
        printf("  " COL_GREEN "Done." COL_RESET " Name changed to "
               COL_WHITE "%s" COL_RESET "\n", ch->name);
    }
}

static void edit_hp(EditorState *state, Character *ch) {
    printf("  Current HP: " COL_WHITE "%u / %u" COL_RESET "\n",
           (unsigned)ch->hp_current, (unsigned)ch->hp_max);

    int hp_max = prompt_int("New Max HP", (int)ch->hp_max);
    if (hp_max < HP_MIN) hp_max = HP_MIN;
    if (hp_max > HP_MAX) hp_max = HP_MAX;

    int cur_default = (int)ch->hp_current;
    if (cur_default > hp_max) cur_default = hp_max;
    int hp_cur = prompt_int("New Current HP", cur_default);
    if (hp_cur < 0) hp_cur = 0;
    if (hp_cur > hp_max) hp_cur = hp_max;

    write_hp(&state->current_save, ch, (uint16_t)hp_cur, (uint16_t)hp_max);
    printf("  " COL_GREEN "Done." COL_RESET " HP set to "
           COL_WHITE "%u/%u" COL_RESET "\n",
           (unsigned)ch->hp_current, (unsigned)ch->hp_max);
}

static void edit_abilities(EditorState *state, Character *ch) {
    printf(COL_CYAN COL_BOLD "\n  Edit Ability Scores\n" COL_RESET);
    print_separator(50);

    for (int i = 0; i < NUM_ABILITIES; i++) {
        const AbilityScore *ab = ((const AbilityScore *[]){
            &ch->strength, &ch->dexterity, &ch->constitution,
            &ch->intelligence, &ch->wisdom, &ch->charisma
        })[i];
        printf("  " COL_YELLOW "%s" COL_RESET " (%s): Base="
               COL_WHITE "%u" COL_RESET "  Current=" COL_WHITE "%u" COL_RESET "\n",
               ABILITY_SHORT[i], ABILITY_NAMES[i],
               (unsigned)ab->base, (unsigned)ab->current);
    }

    printf("\n  Enter ability to edit (STR/DEX/CON/INT/WIS/CHA) or B to go back\n");
    char choice[8];
    prompt_string("Ability", choice, sizeof(choice), "B");

    if (choice[0] == 'b' || choice[0] == 'B') return;

    /* Convert to uppercase */
    for (int i = 0; choice[i]; i++)
        choice[i] = (char)toupper((unsigned char)choice[i]);

    int idx = -1;
    for (int i = 0; i < NUM_ABILITIES; i++) {
        if (strcmp(choice, ABILITY_SHORT[i]) == 0) {
            idx = i;
            break;
        }
    }

    if (idx < 0) {
        printf("  " COL_RED "Unknown ability." COL_RESET "\n");
        return;
    }

    const AbilityScore *old = ((const AbilityScore *[]){
        &ch->strength, &ch->dexterity, &ch->constitution,
        &ch->intelligence, &ch->wisdom, &ch->charisma
    })[idx];

    int new_base = prompt_int(ABILITY_SHORT[idx], (int)old->base);
    if (new_base < ABILITY_MIN) new_base = ABILITY_MIN;
    if (new_base > ABILITY_MAX) new_base = ABILITY_MAX;

    int new_cur = prompt_int("Current", new_base);
    if (new_cur < ABILITY_MIN) new_cur = ABILITY_MIN;
    if (new_cur > ABILITY_MAX) new_cur = ABILITY_MAX;

    write_ability_score(&state->current_save, ch, idx,
                        (uint8_t)new_base, (uint8_t)new_cur);

    /* Handle exceptional STR */
    if (idx == ABILITY_STR && new_base == 18) {
        int is_warrior = 0;
        for (int j = 0; j < MAX_CLASS_SLOTS; j++) {
            if (class_slot_is_active(&ch->classes[j]) &&
                (ch->classes[j].class_id == CLASS_FIGHTER ||
                 ch->classes[j].class_id == CLASS_PALADIN_RANGER))
                is_warrior = 1;
        }
        if (is_warrior) {
            int exc = prompt_int("Exceptional STR (1-100, 0=none)",
                                 (int)ch->exceptional_str.base);
            if (exc < 0) exc = 0;
            if (exc > EXCEPTIONAL_STR_MAX) exc = EXCEPTIONAL_STR_MAX;
            write_exceptional_str(&state->current_save, ch,
                                  (uint8_t)exc, (uint8_t)exc);
        }
    }

    printf("  " COL_GREEN "Done." COL_RESET " %s updated.\n", ABILITY_SHORT[idx]);
}

static void edit_levels_xp(EditorState *state, Character *ch) {
    printf(COL_CYAN COL_BOLD "\n  Edit Levels & XP\n" COL_RESET);
    print_separator(60);

    int active_slots[MAX_CLASS_SLOTS];
    int active_count = 0;

    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (!class_slot_is_active(&ch->classes[i])) continue;
        active_slots[active_count] = i;

        char xp_buf[20];
        format_commas(ch->classes[i].xp, xp_buf, sizeof(xp_buf));

        int next_xp = xp_for_level(ch->classes[i].class_id,
                                   (int)ch->classes[i].level + 1);
        char next_buf[32] = "";
        if (next_xp >= 0) {
            char n[20];
            format_commas((uint32_t)next_xp, n, sizeof(n));
            snprintf(next_buf, sizeof(next_buf), " (next: %s)", n);
        }

        printf("  [%d] " COL_YELLOW "%s" COL_RESET " - Level "
               COL_WHITE "%u" COL_RESET ", XP " COL_WHITE "%s" COL_RESET "%s\n",
               active_count + 1, get_class_name(ch->classes[i].class_id),
               (unsigned)ch->classes[i].level, xp_buf, next_buf);
        active_count++;
    }

    int slot_choice = prompt_int("Class slot to edit (1/2/3)", 1);
    slot_choice--;

    if (slot_choice < 0 || slot_choice >= active_count) {
        printf("  " COL_RED "Invalid slot." COL_RESET "\n");
        return;
    }

    int real_slot = active_slots[slot_choice];
    ClassSlot *cs = &ch->classes[real_slot];

    char label[64];
    snprintf(label, sizeof(label), "New Level for %s",
             get_class_name(cs->class_id));
    int new_level = prompt_int(label, (int)cs->level);
    if (new_level < LEVEL_MIN) new_level = LEVEL_MIN;
    if (new_level > LEVEL_MAX) new_level = LEVEL_MAX;

    int suggested_xp = xp_for_level(cs->class_id, new_level);
    if (suggested_xp < 0) suggested_xp = (int)cs->xp;

    int new_xp = prompt_int("New XP", suggested_xp);
    if (new_xp < 0) new_xp = 0;

    write_level_xp(&state->current_save, ch, real_slot,
                    (uint16_t)new_level, (uint32_t)new_xp);

    char xp_str[20];
    format_commas((uint32_t)new_xp, xp_str, sizeof(xp_str));
    printf("  " COL_GREEN "Done." COL_RESET " %s: Level %d, XP %s\n",
           get_class_name(cs->class_id), new_level, xp_str);
}

static void edit_thac0(EditorState *state, Character *ch) {
    printf("  Current THAC0: " COL_WHITE "%u" COL_RESET "\n",
           (unsigned)ch->thac0);

    /* Compute expected */
    int class_ids[MAX_CLASS_SLOTS], levels[MAX_CLASS_SLOTS];
    int count = 0;
    for (int i = 0; i < MAX_CLASS_SLOTS; i++) {
        if (class_slot_is_active(&ch->classes[i])) {
            class_ids[count] = ch->classes[i].class_id;
            levels[count] = (int)ch->classes[i].level;
            count++;
        }
    }
    int expected = compute_thac0(class_ids, levels, count,
                                 (int)ch->strength.current,
                                 (int)ch->exceptional_str.current);
    printf("  Computed from class/level/STR: " COL_MAGENTA "%d" COL_RESET "\n",
           expected);

    char buf[16];
    prompt_string("Set THAC0 (or 'auto' to use computed)", buf, sizeof(buf), "auto");

    int new_thac0;
    if (strcasecmp(buf, "auto") == 0) {
        new_thac0 = expected;
    } else {
        new_thac0 = atoi(buf);
        if (new_thac0 < THAC0_MIN) new_thac0 = THAC0_MIN;
        if (new_thac0 > THAC0_MAX) new_thac0 = THAC0_MAX;
    }

    write_thac0(&state->current_save, ch, (uint8_t)new_thac0);
    printf("  " COL_GREEN "Done." COL_RESET " THAC0 set to "
           COL_WHITE "%u" COL_RESET "\n", (unsigned)ch->thac0);
}

/* ── Inventory Editor ───────────────────────────────────────────────────── */

static void show_inventory(const Character *ch, const ItemDatabase *db) {
    printf(COL_YELLOW COL_BOLD "\n  %s's Inventory (%d items)\n" COL_RESET,
           ch->name, ch->item_count);
    print_separator(50);
    if (ch->item_count == 0) {
        printf("  " COL_DIM "(empty)" COL_RESET "\n");
    } else {
        for (int i = 0; i < ch->item_count; i++) {
            const char *name = item_db_get_name(db, ch->item_ids[i]);
            printf("  " COL_DIM "%2d." COL_RESET " " COL_WHITE "#%3d" COL_RESET
                   " %s\n", i + 1, ch->item_ids[i], name);
        }
    }
    printf("\n");
}

static void add_item(EditorState *state, Character *ch) {
    int item_id = prompt_int("Item ID (0-335)", -1);
    if (item_id < 0 || item_id >= OBJECT_TOTAL_COUNT) {
        printf("  " COL_RED "Invalid item ID." COL_RESET "\n");
        return;
    }

    const char *name = item_db_get_name(&state->item_db, item_id);
    printf("  Adding: " COL_WHITE "#%d" COL_RESET " %s\n", item_id, name);

    if (prompt_confirm("Confirm?", 1)) {
        uint16_t new_items[MAX_ITEMS];
        int new_count = ch->item_count;
        memcpy(new_items, ch->item_ids, sizeof(uint16_t) * (size_t)new_count);
        if (new_count < MAX_ITEMS) {
            new_items[new_count++] = (uint16_t)item_id;
            write_inventory(&state->current_save, ch, new_items, new_count);
            printf("  " COL_GREEN "Done." COL_RESET " Item added.\n");
        } else {
            printf("  " COL_RED "Inventory full." COL_RESET "\n");
        }
    }
}

static void remove_item(EditorState *state, Character *ch) {
    if (ch->item_count == 0) {
        printf("  " COL_DIM "Inventory is empty." COL_RESET "\n");
        return;
    }

    int slot = prompt_int("Item slot to remove (1-N)", 0);
    if (slot < 1 || slot > ch->item_count) {
        printf("  " COL_RED "Invalid slot number." COL_RESET "\n");
        return;
    }

    int removed_id = ch->item_ids[slot - 1];
    const char *name = item_db_get_name(&state->item_db, removed_id);
    printf("  Removing: " COL_WHITE "#%d" COL_RESET " %s\n", removed_id, name);

    if (prompt_confirm("Confirm?", 1)) {
        uint16_t new_items[MAX_ITEMS];
        int new_count = 0;
        for (int i = 0; i < ch->item_count; i++) {
            if (i != slot - 1)
                new_items[new_count++] = ch->item_ids[i];
        }
        write_inventory(&state->current_save, ch, new_items, new_count);
        printf("  " COL_GREEN "Done." COL_RESET " Item removed.\n");
    }
}

static void search_and_add_item(EditorState *state, Character *ch) {
    char keyword[64];
    prompt_string("Search keyword", keyword, sizeof(keyword), "");
    if (keyword[0] == '\0') return;

    int results[1000];
    int count = item_db_search(&state->item_db, keyword, results, 1000);
    if (count == 0) {
        printf("  " COL_YELLOW "No items found." COL_RESET "\n");
        return;
    }

    printf(COL_YELLOW COL_BOLD "\n  Search: '%s' (%d results)\n" COL_RESET,
           keyword, count);
    print_separator(60);
    printf("  " COL_YELLOW "%-5s %-40s %-14s" COL_RESET "\n",
           "ID", "Name", "Props");
    print_separator(60);

    int show = count > 30 ? 30 : count;
    for (int i = 0; i < show; i++) {
        const Item *item = &state->item_db.items[results[i]];
        char props[20];
        format_item_properties_hex(item->properties, props, sizeof(props));
        printf("  %-5d %-40s %-14s\n", item->id, item->name, props);
    }
    if (count > 30)
        printf("  " COL_DIM "... and %d more results" COL_RESET "\n",
               count - 30);
    printf("\n");

    char buf[16];
    prompt_string("Enter item ID to add, or Enter to cancel", buf, sizeof(buf), "");
    if (buf[0] && buf[0] != '\n') {
        int item_id = atoi(buf);
        if (item_id >= 0 && item_id < OBJECT_TOTAL_COUNT) {
            uint16_t new_items[MAX_ITEMS];
            int new_count = ch->item_count;
            memcpy(new_items, ch->item_ids,
                   sizeof(uint16_t) * (size_t)new_count);
            if (new_count < MAX_ITEMS) {
                new_items[new_count++] = (uint16_t)item_id;
                write_inventory(&state->current_save, ch,
                                new_items, new_count);
                printf("  " COL_GREEN "Done." COL_RESET " Item added.\n");
            }
        }
    }
}

static void edit_inventory(EditorState *state, Character *ch) {
    char choice[8];
    while (1) {
        clear_screen();
        show_inventory(ch, &state->item_db);

        printf("  " COL_CYAN "[A]" COL_RESET " Add item\n");
        printf("  " COL_CYAN "[R]" COL_RESET " Remove item\n");
        printf("  " COL_CYAN "[S]" COL_RESET " Search items by name\n");
        printf("  " COL_CYAN "[C]" COL_RESET " Clear all items\n");
        printf("  " COL_CYAN "[B]" COL_RESET " Back\n");

        prompt_string("Choose", choice, sizeof(choice), "b");

        char c = (char)tolower((unsigned char)choice[0]);
        if (c == 'b') break;
        else if (c == 'a') add_item(state, ch);
        else if (c == 'r') remove_item(state, ch);
        else if (c == 's') search_and_add_item(state, ch);
        else if (c == 'c') {
            if (prompt_confirm(COL_YELLOW "Clear all items?" COL_RESET, 0)) {
                write_inventory(&state->current_save, ch, NULL, 0);
                printf("  " COL_GREEN "Done." COL_RESET " Inventory cleared.\n");
            }
        }
    }
}

/* ── Character Editor Menu ──────────────────────────────────────────────── */

static void edit_character(EditorState *state, Character *ch) {
    char choice[8];
    while (1) {
        clear_screen();
        show_character_sheet(ch, &state->item_db);

        printf(COL_CYAN COL_BOLD "  Edit %s\n" COL_RESET, ch->name);
        printf("  " COL_CYAN "[1]" COL_RESET " Edit Name\n");
        printf("  " COL_CYAN "[2]" COL_RESET " Edit HP\n");
        printf("  " COL_CYAN "[3]" COL_RESET " Edit Ability Scores\n");
        printf("  " COL_CYAN "[4]" COL_RESET " Edit Levels & XP\n");
        printf("  " COL_CYAN "[5]" COL_RESET " Edit THAC0\n");
        printf("  " COL_CYAN "[6]" COL_RESET " Edit Inventory\n");
        printf("  " COL_CYAN "[B]" COL_RESET " Back\n");

        prompt_string("Choose", choice, sizeof(choice), "b");

        switch (tolower((unsigned char)choice[0])) {
        case 'b': return;
        case '1': edit_name(state, ch); wait_enter(); break;
        case '2': edit_hp(state, ch); wait_enter(); break;
        case '3': edit_abilities(state, ch); wait_enter(); break;
        case '4': edit_levels_xp(state, ch); wait_enter(); break;
        case '5': edit_thac0(state, ch); wait_enter(); break;
        case '6': edit_inventory(state, ch); break;
        }
    }
}

/* ── List Save Slots ────────────────────────────────────────────────────── */

static void list_savegames(EditorState *state) {
    clear_screen();
    show_banner();

    char slots[MAX_SAVE_SLOTS][MAX_PATH_LEN];
    int count = find_save_slots(state->game_path, slots, MAX_SAVE_SLOTS);

    if (count == 0) {
        printf("  " COL_YELLOW "No save slots found." COL_RESET "\n\n");
        return;
    }

    printf(COL_CYAN COL_BOLD "\n  Save Game Slots\n" COL_RESET);
    print_separator(80);
    printf("  " COL_CYAN "%-6s %-12s %-48s %-8s" COL_RESET "\n",
           "Slot", "Directory", "Party Members", "Size");
    print_separator(80);

    for (int i = 0; i < count; i++) {
        SaveGame sg;
        if (load_save(slots[i], &sg) == 0) {
            /* Build party member list */
            char names[256] = "";
            for (int j = 0; j < sg.party_count; j++) {
                if (j > 0) strncat(names, ", ",
                                   sizeof(names) - strlen(names) - 1);
                char part[64];
                snprintf(part, sizeof(part), "%s (L%d)",
                         sg.party[j].name,
                         character_primary_level(&sg.party[j]));
                strncat(names, part, sizeof(names) - strlen(names) - 1);
            }

            /* Get basename */
            const char *base = strrchr(slots[i], PATH_SEP);
            if (!base) base = strrchr(slots[i], '/');
            if (base) base++; else base = slots[i];

            printf("  %02d     %-12s %-48s %zu\n",
                   sg.slot_number, base, names, sg.raw_data_size);
            savegame_free(&sg);
        }
    }
    print_separator(80);
    printf("\n");
}

/* ── Load Save Game ─────────────────────────────────────────────────────── */

static void load_savegame_prompt(EditorState *state) {
    char slots[MAX_SAVE_SLOTS][MAX_PATH_LEN];
    int count = find_save_slots(state->game_path, slots, MAX_SAVE_SLOTS);

    if (count == 0) {
        printf("  " COL_YELLOW "No save slots found." COL_RESET "\n\n");
        return;
    }

    /* List available slot numbers */
    printf("  Available slots: " COL_WHITE);
    for (int i = 0; i < count; i++) {
        const char *base = strrchr(slots[i], PATH_SEP);
        if (!base) base = strrchr(slots[i], '/');
        if (base) base++; else base = slots[i];
        if (i > 0) printf(", ");
        printf("%s", base);
    }
    printf(COL_RESET "\n");

    char slot_str[8];
    prompt_string("Enter slot number", slot_str, sizeof(slot_str), "02");

    /* Pad to 2 digits */
    int slot_num = atoi(slot_str);
    char target[16];
    snprintf(target, sizeof(target), "SAVE%02d", slot_num);

    /* Find matching slot */
    int found = -1;
    for (int i = 0; i < count; i++) {
        const char *base = strrchr(slots[i], PATH_SEP);
        if (!base) base = strrchr(slots[i], '/');
        if (base) base++; else base = slots[i];
        if (strcasecmp(base, target) == 0) {
            found = i;
            break;
        }
    }

    if (found < 0) {
        printf("  " COL_RED "Slot %s not found." COL_RESET "\n\n", target);
        return;
    }

    /* Check unsaved changes */
    if (state->has_save_loaded && state->current_save.modified) {
        printf("\n  " COL_YELLOW "You have unsaved changes!" COL_RESET "\n");
        if (prompt_confirm("Save before continuing?", 1)) {
            savegame_save_to_disk(&state->current_save, 1);
            printf("  " COL_GREEN "Saved." COL_RESET "\n");
        }
        savegame_free(&state->current_save);
    }

    SaveGame sg;
    if (load_save(slots[found], &sg) == 0) {
        state->current_save = sg;
        state->has_save_loaded = 1;
        printf("\n  " COL_GREEN "Loaded" COL_RESET " " COL_WHITE "%s" COL_RESET
               " - " COL_WHITE "%d" COL_RESET " party members, "
               COL_WHITE "%d" COL_RESET " NPCs\n\n",
               target, sg.party_count, sg.npc_count);
    } else {
        printf("  " COL_RED "Error loading save." COL_RESET "\n\n");
    }
}

/* ── Party Overview ─────────────────────────────────────────────────────── */

static void party_overview(EditorState *state) {
    if (!state->has_save_loaded) return;
    char choice[8];

    while (1) {
        clear_screen();
        show_party_table(state->current_save.party,
                         state->current_save.party_count,
                         "Party Members");

        printf("  Enter character number to edit, or B to go back\n");
        prompt_string("Choose", choice, sizeof(choice), "b");

        if (choice[0] == 'b' || choice[0] == 'B') break;

        int idx = atoi(choice) - 1;
        if (idx >= 0 && idx < state->current_save.party_count)
            edit_character(state, &state->current_save.party[idx]);
        else
            printf("  " COL_RED "Invalid number." COL_RESET "\n");
    }
}

/* ── NPC Roster ─────────────────────────────────────────────────────────── */

static void npc_roster(EditorState *state) {
    if (!state->has_save_loaded) return;

    clear_screen();
    show_party_table(state->current_save.npcs,
                     state->current_save.npc_count,
                     "NPC Roster");
    printf("  " COL_DIM "NPC roster is read-only (template data)." COL_RESET "\n");
    printf("\n  Enter NPC number to view details, or B to go back\n");

    char choice[8];
    prompt_string("Choose", choice, sizeof(choice), "b");
    if (choice[0] != 'b' && choice[0] != 'B') {
        int idx = atoi(choice) - 1;
        if (idx >= 0 && idx < state->current_save.npc_count) {
            show_character_sheet(&state->current_save.npcs[idx],
                                &state->item_db);
            wait_enter();
        }
    }
}

/* ── Item Catalog ───────────────────────────────────────────────────────── */

static void item_catalog(EditorState *state) {
    if (state->item_db.count == 0) {
        printf("  " COL_YELLOW "No item database loaded." COL_RESET "\n\n");
        return;
    }

    clear_screen();
    printf(COL_CYAN COL_BOLD "\n  Item Catalog (%d items)\n" COL_RESET,
           state->item_db.count);

    char keyword[64];
    prompt_string("Search by name (or Enter to show all)",
                  keyword, sizeof(keyword), "");

    int results[1000];
    int count;
    if (keyword[0]) {
        count = item_db_search(&state->item_db, keyword, results, 1000);
    } else {
        /* Show all */
        count = state->item_db.count;
        for (int i = 0; i < count && i < 1000; i++)
            results[i] = i;
        if (count > 1000) count = 1000;
    }

    if (count == 0) {
        printf("  " COL_YELLOW "No items found." COL_RESET "\n\n");
        return;
    }

    int page_size = 40;
    for (int page_start = 0; page_start < count; page_start += page_size) {
        int page_end = page_start + page_size;
        if (page_end > count) page_end = count;

        printf("\n  " COL_YELLOW COL_BOLD "%-5s %-45s %-14s" COL_RESET "\n",
               "ID", "Name", "Properties");
        print_separator(65);

        for (int i = page_start; i < page_end; i++) {
            const Item *item = &state->item_db.items[results[i]];
            char props[20];
            format_item_properties_hex(item->properties, props, sizeof(props));
            printf("  %-5d %-45s %-14s\n", item->id, item->name, props);
        }

        int remaining = count - page_end;
        if (remaining > 0) {
            char buf[8];
            printf("\n  " COL_DIM "%d more items." COL_RESET " ", remaining);
            prompt_string("Enter for next page, Q to stop", buf, sizeof(buf), "");
            if (buf[0] == 'q' || buf[0] == 'Q') break;
        }
    }
    printf("\n");
}

/* ── Save to Disk ───────────────────────────────────────────────────────── */

static void save_to_disk(EditorState *state) {
    if (!state->has_save_loaded) {
        printf("  " COL_YELLOW "No save loaded." COL_RESET "\n\n");
        return;
    }
    if (!state->current_save.modified) {
        printf("  " COL_DIM "No changes to save." COL_RESET "\n\n");
        return;
    }

    printf("  Saving to: " COL_WHITE "%s" COL_RESET "\n",
           state->current_save.file_path);
    printf("  " COL_DIM "A .BAK backup will be created automatically." COL_RESET "\n");

    if (prompt_confirm("Write changes?", 1)) {
        if (savegame_save_to_disk(&state->current_save, 1) == 0)
            printf("  " COL_GREEN "Save written successfully!" COL_RESET "\n\n");
        else
            printf("  " COL_RED "Error writing save." COL_RESET "\n\n");
    }
}

/* ── Check Unsaved ──────────────────────────────────────────────────────── */

static void check_unsaved(EditorState *state) {
    if (state->has_save_loaded && state->current_save.modified) {
        printf("\n  " COL_YELLOW "You have unsaved changes!" COL_RESET "\n");
        if (prompt_confirm("Save before exiting?", 1))
            save_to_disk(state);
    }
}

/* ── Main Menu ──────────────────────────────────────────────────────────── */

static void main_menu(EditorState *state) {
    if (state->has_save_loaded) {
        const char *mod = state->current_save.modified ?
                          COL_YELLOW " *" COL_RESET : "";
        printf("  " COL_DIM "Loaded:" COL_RESET " " COL_WHITE "SAVE%02d" COL_RESET
               " (", state->current_save.slot_number);
        for (int i = 0; i < state->current_save.party_count; i++) {
            if (i > 0) printf(", ");
            printf("%s", state->current_save.party[i].name);
        }
        printf(")%s\n\n", mod);
    }

    printf(COL_CYAN COL_BOLD "  Main Menu\n" COL_RESET);
    print_separator(40);
    printf("  " COL_CYAN "[1]" COL_RESET " List Save Slots\n");
    printf("  " COL_CYAN "[2]" COL_RESET " Load Save Game\n");
    printf("  " COL_CYAN "[3]" COL_RESET " Edit Party Characters\n");
    printf("  " COL_CYAN "[4]" COL_RESET " View NPC Roster\n");
    printf("  " COL_CYAN "[5]" COL_RESET " Browse Item Catalog\n");
    if (state->has_save_loaded && state->current_save.modified)
        printf("  " COL_CYAN "[6]" COL_RESET " "
               COL_GREEN "Save Changes to Disk" COL_RESET "\n");
    printf("  " COL_CYAN "[Q]" COL_RESET " Quit\n");
    printf("\n");
}

/* ── Main Run Loop ──────────────────────────────────────────────────────── */

void editor_run(EditorState *state) {
    clear_screen();
    show_banner();

    /* Load item database */
    char objects_path[MAX_PATH_LEN];
    snprintf(objects_path, sizeof(objects_path), "%s%c%s",
             state->game_path, PATH_SEP, OBJECTS_FILENAME);

    if (load_objects(objects_path, &state->item_db) == 0) {
        printf("  " COL_GREEN "OK" COL_RESET " Loaded "
               COL_WHITE "%d" COL_RESET " items from "
               COL_DIM "%s" COL_RESET "\n", state->item_db.count, OBJECTS_FILENAME);
    } else {
        printf("  " COL_YELLOW "!" COL_RESET " %s not found - "
               "item names will show as IDs\n", OBJECTS_FILENAME);
        item_db_init(&state->item_db);
    }

    /* Find save slots */
    char slots[MAX_SAVE_SLOTS][MAX_PATH_LEN];
    int slot_count = find_save_slots(state->game_path, slots, MAX_SAVE_SLOTS);
    printf("  " COL_GREEN "OK" COL_RESET " Found "
           COL_WHITE "%d" COL_RESET " save slot(s) in "
           COL_DIM "%s" COL_RESET "\n\n", slot_count, state->game_path);

    /* Main loop */
    char choice[8];
    while (1) {
        main_menu(state);
        prompt_string("Choose", choice, sizeof(choice), "q");

        char c = (char)tolower((unsigned char)choice[0]);
        switch (c) {
        case 'q':
            check_unsaved(state);
            return;
        case '1':
            list_savegames(state);
            break;
        case '2':
            load_savegame_prompt(state);
            break;
        case '3':
            if (state->has_save_loaded)
                party_overview(state);
            else
                printf("  " COL_YELLOW "No save loaded. Load one first."
                       COL_RESET "\n\n");
            break;
        case '4':
            if (state->has_save_loaded)
                npc_roster(state);
            else
                printf("  " COL_YELLOW "No save loaded. Load one first."
                       COL_RESET "\n\n");
            break;
        case '5':
            item_catalog(state);
            break;
        case '6':
            save_to_disk(state);
            break;
        }
    }
}
