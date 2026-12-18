#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_FILE "save.txt"

void save_player(Player *player, const Time *game_time);
Player *load_player(Player *current, Time *game_time, const char *path);

#endif
