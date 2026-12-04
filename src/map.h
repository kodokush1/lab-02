#ifndef MAP_H
#define MAP_H

#include "entity.h"

#define TREE_CHANCE 15
#define ROCK_CHANCE 30
#define HEAL_CHANCE 5
#define MONSTER_CHANCE 8

typedef struct Map {
    char **cells;
    int height;
    int width;
    int floor;
    Entity *entities;
    int entity_count;
} Map;

void free_map(Map *map);
int create_map(Map *map, int height, int width);
void generate_map(Map *map);

#endif
