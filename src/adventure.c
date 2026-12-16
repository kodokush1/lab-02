#include "adventure.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

void create_hero(Adventure *adventure) {
    
    do {
        
        adventure->player->x = rand() % adventure->map.width;
        adventure->player->y = rand() % adventure->map.height;
        
    } while(adventure->map.cells[adventure->player->y][adventure->player->x] != '.');
    
}

void create_bonfire(Adventure *adventure) {
    
    do {
        
        adventure->bonfire.x = rand() % adventure->map.width;
        adventure->bonfire.y = rand() % adventure->map.height;
        
    } while(adventure->map.cells[adventure->bonfire.y][adventure->bonfire.x] != '.' ||
            (adventure->player->x == adventure->bonfire.x && adventure->player->y == adventure->bonfire.y));
    
    adventure->map.cells[adventure->bonfire.y][adventure->bonfire.x] = '^';
    
}

int move_hero(Adventure *adventure, char move_direction) {
    
    Stats *stats = &adventure->player->stats;
    int new_x = adventure->player->x;
    int new_y = adventure->player->y;
    
    if (move_direction == 'A') {new_x--;}
    else if (move_direction == 'D') {new_x++;}
    else if (move_direction == 'W') {new_y--;}
    else if (move_direction == 'S') {new_y++;}
    else {return 0;}
    
    if (new_y >= adventure->map.height || new_x >= adventure->map.width || new_x < 0 || new_y < 0) {return NEW_LOCATION;}
    
    char cell = adventure->map.cells[new_y][new_x];
    if (cell == 'T' || cell == 'R' || cell == 'M') {
        Entity *target = find_entity(&adventure->map, new_x, new_y);
        if (target == NULL) {return 0;}

        bleeding_step(&adventure->map, adventure->player, adventure->items, BLEED_ACTION, adventure->last_event);
        if (adventure->player->current_hp == 0) {return 0;}

        char action_event[EVENT_TEXT_SIZE];
        if (target->type == ENT_MONSTER) {
            fight_monster(&adventure->map, target, adventure->player, adventure->items, action_event);
            if (target->hp == 0) {
                adventure->monsters_defeated++;
                stats->count_defeated++;
            }
        }
        else {
            adventure->resources_collected += mine_resource(&adventure->map, target, adventure->player,
                                                           adventure->items, action_event);
        }

        size_t used = strlen(adventure->last_event);
        const char *separator = "";
        if (used > 0) {separator = " ";}
        snprintf(adventure->last_event + used, EVENT_TEXT_SIZE - used, "%s%s", separator, action_event);
        return 0;
    }

    if (cell != '.' && cell != '^' && cell != '+') {return 0;}
    
    adventure->player->x = new_x;
    adventure->player->y = new_y;
    stats->count_steps++;
    spend_stamina(adventure->player, 1);
    
    if (adventure->light.vision > 0) {adventure->light.vision--;}

    int defeated = bleeding_step(&adventure->map, adventure->player,
                                 adventure->items, BLEED_MOVE, adventure->last_event);
    adventure->monsters_defeated += defeated;
    stats->count_defeated += defeated;
    if (adventure->player->current_hp == 0) {return 0;}

    if (cell == '+') {
        Entity *heal = find_entity(&adventure->map, new_x, new_y);
        if (heal != NULL) {
            collect_heal(&adventure->map, heal, adventure->player, adventure->last_event);
            stats->count_heals++;
        }
    }

    if (cell == '^') {return BONFIRE;}
    
    return 0;
    
}

void print_map(Adventure *adventure) {
    
    for (int i = 0; i < adventure->map.height; i++) {
        for (int j = 0; j < adventure->map.width; j++) {
            
            int dx = adventure->light.x - j;
            int dy = adventure->light.y - i;
            
            if (i == adventure->player->y && j == adventure->player->x) {printf(" \x1B[32m*\x1B[0m"); continue;}
            if (dx * dx + dy * dy <= adventure->light.vision * adventure->light.vision * LIGHT_LEVEL
                && adventure->light.vision > 0) {printf(" %c", adventure->map.cells[i][j]); continue;}
            
            printf(" ?");
        }
        printf("\n");
    }
    const Player *player = adventure->player;
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00",
           player->current_hp, player->max_hp, player->current_stamina, player->max_stamina,
           player->gold, adventure->map.floor, adventure->time->current_hour);
    if (player->stunned) {printf(" | Оглушение");}
    if (player->bleed_steps > 0) {
        const char *parts[BLEED_PART_COUNT] = {
            [BLEED_LEG] = "нога",
            [BLEED_NECK] = "шея",
            [BLEED_ARM] = "рука"
        };
        printf(" | Кровотечение (%s, -%d HP, осталось: %d)",
               parts[player->bleed_part], player->bleed_damage, player->bleed_steps);
    }
    printf("\n");
    if (adventure->last_event[0] != '\0') {
        printf("Последнее событие| %s\n", adventure->last_event);
    }
    
}

void new_location(Adventure *adventure, char key) {
    
    Stats *stats = &adventure->player->stats;
    time_t floor_finished_at = time(NULL);
    int width = (rand() % MAX_MAP) + MIN_MAP;
    int height = (rand() % MAX_MAP) + MIN_MAP;
    
    Map next = {0};
    
    if (create_map(&next, height, width) == 0) {printf("Ошибка выделения памяти\n"); return;}
    
    next.floor = adventure->map.floor + 1;
    generate_map(&next);

    int new_x = width / 2;
    int new_y = height / 2;
    if (key == 'W') {new_y = height - 1;}
    else if (key == 'A') {new_x = width - 1;}
    else if (key == 'S') {new_y = 0;}
    else if (key == 'D') {new_x = 0;}

    next.cells[new_y][new_x] = '.';
    if (!generate_entities(&next)) {
        printf("Не удалось создать массив сущностей.\n");
        free_map(&next);
        return;
    }

    int defeated = bleeding_step(&adventure->map, adventure->player,
                                 adventure->items, BLEED_MOVE, adventure->last_event);
    adventure->monsters_defeated += defeated;
    stats->count_defeated += defeated;
    if (adventure->player->current_hp == 0) {
        free_map(&next);
        return;
    }

    printf("Вы все дальше от дома....\n");
    adventure->light.vision = 0;
    free_map(&adventure->map);
    adventure->map = next;
    adventure->player->x = new_x;
    adventure->player->y = new_y;
    create_bonfire(adventure);

    spend_stamina(adventure->player, 5);
    time_skip(adventure->time, 1);
    stats->max_floor = records(adventure->map.floor, stats->max_floor);
    stats->count_steps++;

    if (adventure->floor_started_at != (time_t)-1 && floor_finished_at != (time_t)-1) {
        double seconds = difftime(floor_finished_at, adventure->floor_started_at);
        if (seconds >= 0 && (!stats->has_floor_record || seconds < stats->best_floor_seconds)) {
            stats->best_floor_seconds = seconds;
            stats->has_floor_record = 1;
        }
    }
    adventure->floor_started_at = time(NULL);

    int reward = GOLD_MULTIPLIER * adventure->map.floor;
    adventure->player->gold += reward;
    printf("Награда за этаж %d: %d золота.\n", adventure->map.floor, reward);
    
}

void evacuation(Adventure *adventure) {

    int rescue_cost = adventure->player->gold / 2;
    adventure->player->gold -= rescue_cost;
    printf("Вы потеряли сознание. Спасатели доставили вас домой и забрали %d золота.\n", rescue_cost);
    
}

void game(Player *player, Time *game_time, const ItemCatalog *items) {

    if (player->current_stamina <= 0) {printf("У вас нет сил для похода.\n"); return;}
    if (game_time->current_hour == CURFEW_HOUR) {printf("Уже %02d:00. Пора отдыхать.\n", CURFEW_HOUR); return;}

    Adventure adventure = {0};
    adventure.player = player;
    adventure.time = game_time;
    adventure.items = items;
    
    int width = (rand() % MAX_MAP) + MIN_MAP;
    int height = (rand() % MAX_MAP) + MIN_MAP;
    char key = ' ';
    int result = 0;

    adventure.light.vision = 0;

    if (create_map(&adventure.map, height, width) == 0) {printf("Ошибка выделения памяти"); return;}
    adventure.map.floor = 1;
    generate_map(&adventure.map);
    create_hero(&adventure);
    create_bonfire(&adventure);
    if (!generate_entities(&adventure.map)) {
        printf("Не удалось создать массив сущностей.\n");
        free_map(&adventure.map);
        return;
    }

    player->stats.max_floor = records(adventure.map.floor, player->stats.max_floor);
    adventure.floor_started_at = time(NULL);

    while(1) {
        
        printf("\033[2J\033[J");
        
        print_map(&adventure);
        if (result == BONFIRE) {printf("Вы чувствуете тепло костра...\n");}
        
        if (scanf(" %c", &key) != 1) {break;}
        key = toupper((unsigned char)key);

        if (key == 'R') {adventure.light.vision = 5; adventure.light.x = adventure.player->x; adventure.light.y = adventure.player->y; continue;}
        if (key == 'Q') {

            if (adventure.player->x == adventure.bonfire.x &&
                adventure.player->y == adventure.bonfire.y) {

                printf("Вас клонит в сон...\n");
                diary_adventure(&adventure, "Возвращение у костра");
                break;

            }

            printf("Слишком страшно спать...\n");
            continue;

        }

        adventure.last_event[0] = '\0';
        player->stunned = 0;
        result = move_hero(&adventure, key);

        if (result == NEW_LOCATION) {new_location(&adventure, key);}
        int fainted = player->current_hp <= 0 || player->current_stamina <= 0;
        if (fainted || game_time->current_hour == CURFEW_HOUR) {
            if (adventure.last_event[0] != '\0') {
                printf("Последнее событие: %s\n", adventure.last_event);
            }
            evacuation(&adventure);
            diary_adventure(&adventure, "Эвакуация");
            if (fainted) {
                rest(game_time, player);
                printf("Вы очнулись дома на следующее утро.\n");
            }
            break;
        }

    }
    player->stunned = 0;
    player->bleed_damage = 0;
    player->bleed_steps = 0;
    free_map(&adventure.map);
    
}
