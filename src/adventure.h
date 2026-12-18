#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "map.h"
#include "player.h"
#include "time.h"

#define BONFIRE 3
#define NEW_LOCATION 2
#define GOLD_MULTIPLIER 10
#define LIGHT_LEVEL 3
#define MIN_MAP 5
#define MAX_MAP 26
#define DAILY_FLOORS 3
#define DAILY_FLOOR_SEED_STEP 100000000u

typedef struct {
    int x;
    int y;
} Bonfire;

typedef struct {
    int x;
    int y;
    int vision;
} Light;

typedef struct Adventure {
    Map map;
    Player *player;
    Bonfire bonfire;
    Light light;
    Time *time;
    time_t floor_started_at;
    unsigned int daily_date;
    const ItemCatalog *items;
    char last_event[EVENT_TEXT_SIZE];
    int resources_collected;
    int monsters_defeated;
} Adventure;

void game(Player *player, Time *game_time, const ItemCatalog *items);
void daily_game(const Player *player, const ItemCatalog *items, time_t launched_at);
void evacuation(Adventure *adventure);
#endif
