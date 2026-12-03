#include "player.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
//ПРОВЕРКА ВЫДЕЛЕНИЯ ПАМЯТИ
int check_memory(const void *memory) {
    
    if (memory == NULL) { printf("Ошибка выделения памяти\n"); return 0; }
    return 1;
    
}

int check_player(Player *player) {
    
    if (player == NULL) {printf("Персонаж не создан\n"); return 1;}
    return 0;
    
}

//ВВОД НИКНЕЙМА
void player_nickname(Player *player) {
    do {
        printf("Введите никнейм[до 32 символов]: ");
        if (scanf("%255s", player->name) != 1) {
            return;
        }
    } while (utf8_len(player->name) > 32);
}

void *create_player(Player *player, Time *time) {
    
    free(player);
    player = malloc(sizeof *player);
    
    if (check_memory(player) == 0) { return NULL; }

    player_nickname(player);
    player->gold = START_GOLD;
    player->max_hp = MAX_HP;
    player->current_hp = MAX_HP;
    player->max_stamina = MAX_STAMINA;
    player->current_stamina = MAX_STAMINA;
    time->current_day = 1;
    time->current_hour = 8;
    
    return player;
    
}

Player *create_player_menu(Player *player, Time *time) {

    if (player != NULL) {
        printf("Персонаж уже создан. Хотите пересоздать? [1.да] [2.НЕТ]\n");
        if (input_check() != 1) {return player;}
    }

    return create_player(player, time);
}

void player_description(Player *player, Time *time) {
    
    printf("HP: %i/%i|ST: %i/%i|GOLD: %i/n|DAY: %i|HOUR: %i\n", player->current_hp, player->max_hp, player->current_stamina, player->max_stamina, player->gold,
           time->current_day, time->current_hour);
    
}

void free_player(Player *player) {

}
void spend_stamina(Player *player, int amount) {
    
    player->current_stamina -= amount;
    if (player->current_stamina <= 0) { player->current_stamina = 0;}
    
}
