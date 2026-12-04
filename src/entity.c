#include "entity.h"
#include "map.h"
#include "player.h"

#include <stdio.h>
#include <stdlib.h>

static int is_entity_cell(char cell) {

    return cell == 'T' || cell == 'R' || cell == '+' || cell == 'M';
}

int generate_entities(Map *map) {

    int count = 0;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            char cell = map->cells[y][x];
            if (is_entity_cell(cell)) {count++;}
        }
    }

    if (count == 0) {
        free_entities(map);
        return 1;
    }

    Entity *entities = malloc((size_t)count * sizeof *entities);
    if (entities == NULL) {return 0;}

    int index = 0;
    int stat_percent = 100 + (map->floor - 1) * ENTITY_STAT_GROWTH;

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            char cell = map->cells[y][x];
            if (!is_entity_cell(cell)) {continue;}

            entities[index].x = x;
            entities[index].y = y;
            entities[index].attack = 0;
            entities[index].defense = 0;

            if (cell == 'T') {
                entities[index].type = ENT_TREE;
                entities[index].hp = TREE_HP * stat_percent / 100;
                entities[index].drop_item_id = ITEM_WOOD;
            }
            else if (cell == 'R') {
                entities[index].type = ENT_ROCK;
                entities[index].hp = ROCK_HP * stat_percent / 100;
                entities[index].drop_item_id = ITEM_STONE;
            }
            else if (cell == '+') {
                entities[index].type = ENT_HEAL;
                entities[index].hp = 1;
                entities[index].drop_item_id = ITEM_EMPTY;
            }
            else {
                entities[index].type = ENT_MONSTER;
                entities[index].hp = MONSTER_HP * stat_percent / 100;
                entities[index].attack = MONSTER_ATTACK * stat_percent / 100;
                entities[index].defense = MONSTER_DEFENSE * stat_percent / 100;
                entities[index].drop_item_id = ITEM_SWORD;
            }

            entities[index].max_hp = entities[index].hp;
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

Entity *find_entity(Map *map, int x, int y) {

    for (int i = 0; i < map->entity_count; i++) {
        Entity *entity = &map->entities[i];
        if (entity->hp > 0 && entity->x == x && entity->y == y) {return entity;}
    }

    return NULL;
    
}

void mine_resource(Map *map, Entity *resource, Player *player, const ItemCatalog *items, char event[EVENT_TEXT_SIZE]) {

    spend_stamina(player, MINING_STAMINA_COST);

    int damage = player->attack;
    if (damage > resource->hp) {damage = resource->hp;}
    resource->hp -= damage;

    const char *name = items->names[resource->drop_item_id];
    if (resource->hp > 0) {
        snprintf(event, EVENT_TEXT_SIZE, "%s: нанесено %d урона, осталось %d прочности.",
                 name, damage, resource->hp);
        return;
    }

    map->cells[resource->y][resource->x] = '.';
    if (add_item(player, resource->drop_item_id)) {
        snprintf(event, EVENT_TEXT_SIZE, "Получен ресурс: %s!", name);
    }
    else {
        snprintf(event, EVENT_TEXT_SIZE, "Рюкзак полон! Ресурс пропал.");
    }
    
}

int restore_amount(int current, int max, int limit) {

    if (current >= max) {return 0;}

    int missing = max - current;
    if (missing > limit) {return limit;}
    return missing;
    
}

void collect_heal(Map *map, Entity *heal, Player *player, char event[EVENT_TEXT_SIZE]) {

    int hp = restore_amount(player->current_hp, player->max_hp, HEAL_HP);
    int stamina = restore_amount(player->current_stamina, player->max_stamina, HEAL_STAMINA);

    player->current_hp += hp;
    player->current_stamina += stamina;
    heal->hp = 0;
    map->cells[heal->y][heal->x] = '.';

    snprintf(event, EVENT_TEXT_SIZE, "Аптечка восстановила %d HP и %d выносливости.", hp, stamina);
    
}

int calculate_damage(int attack, int defense, int target_hp) {

    int damage = attack - defense / 2;
    if (damage < 1) {damage = 1;}
    if (damage > target_hp) {damage = target_hp;}
    return damage;
    
}

void reward_monster_victory(Map *map, Entity *monster, Player *player, const ItemCatalog *items, char event[EVENT_TEXT_SIZE]) {

    map->cells[monster->y][monster->x] = '.';

    int gold = MONSTER_GOLD_REWARD * map->floor;
    player->gold += gold;
    if (rand() % 100 >= MONSTER_DROP_CHANCE) {snprintf(event, EVENT_TEXT_SIZE, "Монстр побеждён. Получено %d золота.", gold); return;}

    if (add_item(player, monster->drop_item_id)) {snprintf(event, EVENT_TEXT_SIZE, "Монстр побеждён. Получено %d золота и трофей %s.", gold, items->names[monster->drop_item_id]);}
    else {snprintf(event, EVENT_TEXT_SIZE, "Монстр побеждён. Получено %d золота. Рюкзак полон!", gold);}
}

void fight_monster(Map *map, Entity *monster, Player *player, const ItemCatalog *items, char event[EVENT_TEXT_SIZE]) {

    spend_stamina(player, FIGHT_STAMINA_COST);

    int damage = calculate_damage(player->attack, monster->defense, monster->hp);
    monster->hp -= damage;
    if (monster->hp == 0) {reward_monster_victory(map, monster, player, items, event); return;}

    int counter_damage = calculate_damage(monster->attack, player->defense, player->current_hp);
    player->current_hp -= counter_damage;
    snprintf(event, EVENT_TEXT_SIZE, "Монстру нанесено %d урона, HP %d/%d. Герой потерял %d HP.", damage, monster->hp, monster->max_hp, counter_damage);
    
}
