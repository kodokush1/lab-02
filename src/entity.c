#include "entity.h"
#include "map.h"
#include "player.h"

#include <stdio.h>
#include <stdlib.h>

#define TREE_HP 10
#define ROCK_HP 15
#define RESOURCE_HP_GROWTH 20

int generate_entities(Map *map) {

    int count = 0;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            char cell = map->cells[y][x];
            if (cell == 'T' || cell == 'R') {count++;}
        }
    }

    if (count == 0) {
        free_entities(map);
        return 1;
    }

    Entity *entities = malloc((size_t)count * sizeof *entities);
    if (entities == NULL) {return 0;}

    int index = 0;
    int hp_percent = 100 + (map->floor - 1) * RESOURCE_HP_GROWTH;

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            char cell = map->cells[y][x];
            if (cell != 'T' && cell != 'R') {continue;}

            entities[index].x = x;
            entities[index].y = y;

            if (cell == 'T') {
                entities[index].type = ENT_TREE;
                entities[index].hp = TREE_HP;
                entities[index].drop_item_id = ITEM_WOOD;
            }
            else {
                entities[index].type = ENT_ROCK;
                entities[index].hp = ROCK_HP;
                entities[index].drop_item_id = ITEM_STONE;
            }

            entities[index].hp = entities[index].hp * hp_percent / 100;
            index++;
        }
    }

    free_entities(map);
    map->entities = entities;
    map->entity_count = count;
    return 1;
    
}

void free_entities(Map *map) {

    if (map->entities == NULL) {return;}

    printf("Память массива сущностей по адресу %p освобождена\n", (void *)map->entities);
    free(map->entities);
    map->entities = NULL;
    map->entity_count = 0;
    
}
