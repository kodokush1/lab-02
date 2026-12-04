#include "adventure.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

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

        if (target->type == ENT_MONSTER) {
            fight_monster(&adventure->map, target, adventure->player, adventure->items, adventure->last_event);
            if (target->hp == 0) {adventure->monsters_defeated++;}
        }
        else {
            adventure->resources_collected += mine_resource(&adventure->map, target, adventure->player,
                                                           adventure->items, adventure->last_event);
        }
        return 0;
    }

    if (cell != '.' && cell != '^' && cell != '+') {return 0;}
    
    adventure->player->x = new_x;
    adventure->player->y = new_y;
    spend_stamina(adventure->player, 1);
    
    if (adventure->light.vision > 0) {adventure->light.vision--;}
    
    if (cell == '+') {
        Entity *heal = find_entity(&adventure->map, new_x, new_y);
        if (heal != NULL) {
            collect_heal(&adventure->map, heal, adventure->player, adventure->last_event);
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
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           player->current_hp, player->max_hp, player->current_stamina, player->max_stamina,
           player->gold, adventure->map.floor, adventure->time->current_hour);
    if (adventure->last_event[0] != '\0') {
        printf("Последнее событие| %s\n", adventure->last_event);
    }
    
}

void new_location(Adventure *adventure, char key) {
    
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

    printf("Вы все дальше от дома....\n");
    adventure->light.vision = 0;
    free_map(&adventure->map);
    adventure->map = next;
    adventure->player->x = new_x;
    adventure->player->y = new_y;
    create_bonfire(adventure);

    spend_stamina(adventure->player, 5);
    time_skip(adventure->time, 1);

    int reward = GOLD_MULTIPLIER * adventure->map.floor;
    adventure->player->gold += reward;
    printf("Награда за этаж %d: %d золота.\n", adventure->map.floor, reward);
    
}

void evacuation(Adventure *adventure) {

    int rescue_cost = adventure->player->gold / 2;
    adventure->player->gold -= rescue_cost;
    printf("Вы потеряли сознание. Спасатели доставили вас домой и забрали %d золота.\n", rescue_cost);
    
}

void game(Player *player, Time *time, const ItemCatalog *items) {

    if (player->current_stamina <= 0) {printf("У вас нет сил для похода.\n"); return;}
    if (time->current_hour == CURFEW_HOUR) {printf("Уже %02d:00. Пора отдыхать.\n", CURFEW_HOUR); return;}

    Adventure adventure = {0};
    adventure.player = player;
    adventure.time = time;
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
        result = move_hero(&adventure, key);

        if (result == NEW_LOCATION) {new_location(&adventure, key);}
        int fainted = player->current_hp <= 0 || player->current_stamina <= 0;
        if (fainted || time->current_hour == CURFEW_HOUR) {
            if (adventure.last_event[0] != '\0') {
                printf("Последнее событие: %s\n", adventure.last_event);
            }
            evacuation(&adventure);
            diary_adventure(&adventure, "Эвакуация");
            if (fainted) {
                rest(time, player);
                printf("Вы очнулись дома на следующее утро.\n");
            }
            break;
        }

    }
    free_map(&adventure.map);
    
}
