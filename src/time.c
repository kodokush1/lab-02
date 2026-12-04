#include "time.h"
#include "player.h"
#include "utils.h"

#include <stdio.h>

#define HOURS_PER_DAY 24

//ПУНКТ 1 ТЕКУЩЕЕ ВРЕМЯ
void print_current_time(Time *time) {
    
    printf("Текущее время: День: %d, %d:00\n", time->current_day, time->current_hour);
    
}

//ПРОПУСК ВРЕМЕНИ
void time_skip(Time *time, int hour_add) {
    
    if (hour_add < 1) {return;}
    time->current_hour = time->current_hour + hour_add;
    while (time->current_hour >= HOURS_PER_DAY) { time->current_hour = time->current_hour - HOURS_PER_DAY; time->current_day += 1; }
    
}

//ПУНКТ 2 ПРОПУСК ВРЕМЕНИ
void print_time_skip(Time *time) {
    
    printf("Как долго вы будете ждать?[до %02d:00]\n", CURFEW_HOUR);
    
    int add_hour = input_check();
    if (add_hour < 1) {
        printf("Введите целое число часов от 1.\n");
        return;
    }

    int max_wait = CURFEW_HOUR - time->current_hour;
    if (max_wait < 0) {max_wait += HOURS_PER_DAY;}
    if (add_hour > max_wait) {
        printf("Недопустимое время! Ночью вам нужно спать\n");
        return;
    }
    
    time_skip(time, add_hour);
    
}

//ОТДЫХ
void rest(Time *time, Player *player) {
    
    time->current_day++;
    time->current_hour = 8;
    
    player->current_hp = player->max_hp;
    player->current_stamina = player->max_stamina * player->home.comfort / 100 + player->home.stamina_bonus;
    
}

//ПУНКТ 3 ОТДЫХ
void print_rest(Time *time, Player *player) {
    
    printf("Вы отдохнули...\n");
    rest(time, player);
    
}
void time_menu(Time *time, Player *player){
    
    printf("Управление временем\n"
           "1.Посмотреть на часы\n"
           "2.Пропустить время\n"
           "3.Отдых\n"
           "4.Назад\n");
    
    switch (input_check()) {
        case 1:
            print_current_time(time);
            break;
        case 2:
            print_time_skip(time);
            break;
        case 3:
            print_rest(time, player);
            break;
        case 4:
            break;
        default: printf("Такого пункта в меню нет!!!\n"); break;
    }
    
}
