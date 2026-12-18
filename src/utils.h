#ifndef UTILS_H
#define UTILS_H

#include "player.h"
#include "time.h"

struct Adventure;

enum InputResult {
    INPUT_INVALID = -1,
    INPUT_STATS = -2,
    INPUT_SAVE = -3,
    INPUT_LOAD = -4
};

int input_check(void);
int input_main_menu(void);
int input_inventory_check(int limit);
int utf8_len(const char *str);
void diary(const Player *player, const Time *time, const ItemCatalog *items);
void diary_adventure(const struct Adventure *adventure, const char *result);
void check_village(const Time *time);
int records(int current, int max);
ItemCatalog load_items(void);

#endif
