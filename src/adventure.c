#include "adventure.h"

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
    
    if (adventure->player->current_stamina <= 0) {return EMPTY_STAMINA;}
    
    if (new_y >= adventure->map.height || new_x >= adventure->map.width || new_x < 0 || new_y < 0) {spend_stamina(adventure->player, 5);
        time_skip(adventure->time, 1); return NEW_LOCATION;}
    
    if (adventure->map.cells[new_y][new_x] != '.' && adventure->map.cells[new_y][new_x] != '^') {return 0;}
    
    adventure->player->x = new_x;
    adventure->player->y = new_y;
    spend_stamina(adventure->player, 1);
    
    if (adventure->light.vision > 0) {adventure->light.vision--;}
    
    if (adventure->map.cells[new_y][new_x] == '^') {return BONFIRE;}
    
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
    player_description(adventure->player, adventure->time);
}

void new_location(Adventure *adventure, char key) {
    
    int width = (rand() % MAX_MAP) + MIN_MAP;
    int height = (rand() % MAX_MAP) + MIN_MAP;
    
    Map next = {0};
    
    if (create_map(&next, height, width) == 0) {printf("Ошибка выделения памяти\n"); return;}
    
    printf("Вы все дальше от дома....\n");

    adventure->light.vision = 0;
    free_map(&adventure->map);
    adventure->map = next;

    adventure->floors++;
    
    generate_map(&adventure->map);

    if (key == 'W') {adventure->player->x = width / 2; adventure->player->y = height - 1;}
    else if (key == 'A') {adventure->player->x = width - 1; adventure->player->y = height / 2;}
    else if (key == 'S') {adventure->player->x = width / 2; adventure->player->y = 0;}
    else if (key == 'D') {adventure->player->x = 0; adventure->player->y = height / 2;}

    adventure->map.cells[adventure->player->y][adventure->player->x] = '.';

    create_bonfire(adventure);
}


void game(Player *player, Time *time) {

    Adventure adventure = {0};
    adventure.player = player;
    adventure.time = time;
    
    int width = (rand() % MAX_MAP) + MIN_MAP;
    int height = (rand() % MAX_MAP) + MIN_MAP;
    char key = ' ';
    int result = 0;

    adventure.light.vision = 0;
    adventure.floors = 1;

    if (create_map(&adventure.map, height, width) == 0) {printf("Ошибка выделения памяти"); return;}
    generate_map(&adventure.map);
    create_hero(&adventure);
    create_bonfire(&adventure);

    while(1) {
        
        printf("\033[2J\033[J");
        
        print_map(&adventure);
        printf("Расстояние до дома: бесконечность и %i\n", adventure.floors);
        if (result == BONFIRE) {printf("Вы чувствуете тепло костра...\n");}
        
        scanf(" %c", &key);
        key = toupper(key);

        if (key == 'R') {adventure.light.vision = 5; adventure.light.x = adventure.player->x; adventure.light.y = adventure.player->y; continue;}
        if (key == 'Q') {

            if (adventure.player->x == adventure.bonfire.x &&
                adventure.player->y == adventure.bonfire.y) {

                printf("Вас клонит в сон...\n");
                break;

            }

            printf("Слишком страшно спать...\n");
            continue;

        }

        result = move_hero(&adventure, key);

        if (result == NEW_LOCATION) {new_location(&adventure, key);}
        if (result == EMPTY_STAMINA) {printf("Вы слишком устали...\n"); break;}

    }
    free_map(&adventure.map);
}
