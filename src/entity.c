#include "entity.h"
#include "map.h"
#include "player.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    if (count == 0) {free_entities(map); return 1;}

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
            entities[index].bleed_damage = 0;
            entities[index].bleed_steps = 0;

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

static void start_player_bleeding(Player *player, int damage) {

    player->bleed_part = rand() % BLEED_PART_COUNT;
    if (player->bleed_part == BLEED_NECK) {damage *= NECK_BLEED_MULTIPLIER;}
    player->bleed_damage = damage;
    player->bleed_steps = BLEED_STEPS;

}

int mine_resource(Map *map, Entity *resource, Player *player, const ItemCatalog *items, char event[EVENT_TEXT_SIZE]) {

    spend_stamina(player, MINING_STAMINA_COST);

    int damage = player->attack;
    if (damage > resource->hp) {damage = resource->hp;}
    resource->hp -= damage;
    player->stats.max_output = records(damage, player->stats.max_output);

    int collected = 0;
    const char *name = items->names[resource->drop_item_id];
    if (resource->hp > 0) {
        snprintf(event, EVENT_TEXT_SIZE, "%s: нанесено %d урона, осталось %d прочности.", name, damage, resource->hp);
    }
    else {
        map->cells[resource->y][resource->x] = '.';
        collected = add_item(player, resource->drop_item_id);
        if (collected) {
            if (resource->type == ENT_TREE) {player->stats.count_trees++;}
            else if (resource->type == ENT_ROCK) {player->stats.count_rocks++;}
            snprintf(event, EVENT_TEXT_SIZE, "Получен ресурс: %s!", name);
        }
        else {snprintf(event, EVENT_TEXT_SIZE, "Рюкзак полон! Ресурс пропал.");}
    }

    if (resource->type == ENT_TREE && rand() % 100 < TREE_BLEED_CHANCE) {
        start_player_bleeding(player, TREE_BLEED_DAMAGE);
        size_t used = strlen(event);
        snprintf(event + used, EVENT_TEXT_SIZE - used, " Ветка ранила героя.");
    }

    return collected;
    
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

    size_t used = strlen(event);
    const char *separator = "";
    if (used > 0) {separator = " ";}
    snprintf(event + used, EVENT_TEXT_SIZE - used, "%sАптечка восстановила %d HP и %d выносливости.", separator, hp, stamina);
    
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

enum CombatEffect roll_combat_effect(void) {

    int roll = rand() % 100;
    if (roll < STUN_CHANCE) {return STUN_EFFECT;}
    if (roll < STUN_CHANCE + BLEED_CHANCE) {return BLEED_EFFECT;}
    return NO_EFFECT;

}

int bleed_damage_from_attack(int attack) {

    int damage = attack * BLEED_DAMAGE_PERCENT / 100;
    if (damage < 1) {return 1;}
    return damage;

}

void fight_monster(Map *map, Entity *monster, Player *player, const ItemCatalog *items, char event[EVENT_TEXT_SIZE]) {

    spend_stamina(player, FIGHT_STAMINA_COST);

    int damage = calculate_damage(player->attack, monster->defense, monster->hp);
    enum CombatEffect hero_effect = roll_combat_effect();
    enum CombatEffect monster_effect = NO_EFFECT;
    if (hero_effect != STUN_EFFECT && damage < monster->hp) {
        monster_effect = roll_combat_effect();
    }

    int counter_damage = calculate_damage(monster->attack, player->defense, player->current_hp);
    if (monster_effect == STUN_EFFECT) {
        player->current_hp -= counter_damage;
        player->stats.max_input = records(counter_damage, player->stats.max_input);
        player->stunned = 1;
        snprintf(event, EVENT_TEXT_SIZE, "Монстр оглушил героя и нанёс %d урона. Герой пропустил удар.", counter_damage);
        return;
    }

    monster->hp -= damage;
    player->stats.max_output = records(damage, player->stats.max_output);
    if (monster->hp == 0) {reward_monster_victory(map, monster, player, items, event); return;}

    if (hero_effect == STUN_EFFECT) {
        snprintf(event, EVENT_TEXT_SIZE, "Монстру нанесено %d урона. Он оглушён и пропустил удар.", damage);
        return;
    }

    const char *monster_status = "";
    if (hero_effect == BLEED_EFFECT) {
        monster->bleed_damage = bleed_damage_from_attack(player->attack);
        monster->bleed_steps = BLEED_STEPS;
        monster_status = " У монстра кровотечение.";
    }

    player->current_hp -= counter_damage;
    player->stats.max_input = records(counter_damage, player->stats.max_input);
    const char *hero_status = "";
    if (monster_effect == BLEED_EFFECT && player->current_hp > 0) {
        start_player_bleeding(player, bleed_damage_from_attack(monster->attack));
        hero_status = " У героя кровотечение.";
    }

    snprintf(event, EVENT_TEXT_SIZE, "Монстру нанесено %d урона, HP %d/%d. Герой потерял %d HP.%s%s",
             damage, monster->hp, monster->max_hp, counter_damage, monster_status, hero_status);

}

int bleeding_step(Map *map, Player *player, const ItemCatalog *items,
                  enum BleedTurn turn, char event[EVENT_TEXT_SIZE]) {

    int bleed_now = player->bleed_part == BLEED_NECK ||
                    (turn == BLEED_ACTION && player->bleed_part == BLEED_ARM) ||
                    (turn == BLEED_MOVE && player->bleed_part == BLEED_LEG);
    if (player->bleed_steps > 0 && bleed_now) {
        int damage = calculate_damage(player->bleed_damage, 0, player->current_hp);
        player->current_hp -= damage;
        player->bleed_steps--;
        snprintf(event, EVENT_TEXT_SIZE, "Кровотечение отняло %d HP.", damage);
        if (player->current_hp == 0) {return 0;}
    }

    if (turn == BLEED_ACTION) {return 0;}

    int defeated = 0;
    char victory[EVENT_TEXT_SIZE];
    for (int i = 0; i < map->entity_count; i++) {
        Entity *monster = &map->entities[i];
        if (monster->hp <= 0 || monster->bleed_steps == 0) {continue;}

        monster->hp -= calculate_damage(monster->bleed_damage, 0, monster->hp);
        monster->bleed_steps--;
        if (monster->hp == 0) {
            reward_monster_victory(map, monster, player, items, victory);
            defeated++;
        }
    }

    if (defeated > 0) {
        size_t used = strlen(event);
        const char *separator = "";
        if (used > 0) {separator = " ";}
        if (defeated == 1) {snprintf(event + used, EVENT_TEXT_SIZE - used, "%s%s", separator, victory);}
        else {snprintf(event + used, EVENT_TEXT_SIZE - used, "%sОт кровотечения погибло монстров: %d. Получено %d золота.",
                       separator, defeated, defeated * MONSTER_GOLD_REWARD * map->floor);}
    }

    return defeated;

}
