#ifndef UTILS_H
#define UTILS_H

#include "player.h"
#include "time.h"

enum InputResult {
    INPUT_INVALID = -1
};

int input_check(void);
int input_inventory_check(int limit);
int utf8_len(const char *str);
void diary(const Player *player, const Time *time, const ItemCatalog *items);
void check_village(const Time *time);
ItemCatalog load_items(void);

#endif
