#include <stdio.h>
#include <stdlib.h>
#include <string.h>    // Библиотеки
#include <time.h>
#include <ctype.h>

#include "adventure.h"
#include "player.h"
#include "time.h"
#include "utils.h"
#include "save.h"

//МЭЙН
int main(int argc, char *argv[]) {
     
    Adventure adventure = {0};
    Time game_time = {.current_hour = 8, .current_day = 1};
    ItemCatalog items = load_items();
    time_t launched_at = time(NULL);
    srand((unsigned int)launched_at);

    if (argc > 1) {
        adventure.player = load_player(NULL, &game_time, argv[1]);
    }
    
    while(1){
        
        printf("Привет, %s\n"
               "1.Создать персонажа/пересоздать персонажа\n"
               "2.Карточка персонажа\n"
               "3.Управление временем\n"
               "4.Поднять предмет\n"
               "5.Обнуление слота\n"
               "6.Любимый ресурс\n"
               "7.Поиск предмета в рюкзаке\n"
               "8.Записать состояние в дневник\n"
               "9.Расписание жителей деревни\n"
               "10.Отправиться в приключение\n"
               "11.Магазин\n"
               "12.Испытание дня\n"
               "S.Сохранить персонажа\n"
               "L.Загрузить персонажа\n"
               "P.Показать статистику\n"
               "0.Завершить программу\n", adventure.player != NULL ? adventure.player->name : "???");
        
        switch(input_main_menu()) {
                
            case 1 :
                adventure.player = create_player_menu(adventure.player, &game_time);
                break;
            case 2 :
                if (check_player(adventure.player)) {break;}
                player_description(adventure.player, &game_time, &items); break;
            case 3 :
                if (check_player(adventure.player)) {break;}
                time_menu(&game_time, adventure.player); break;
            case 4 :
                if (check_player(adventure.player)) {break;}
                up_item(adventure.player); break;
            case 5 :
                if (check_player(adventure.player)) {break;}
                null_slot(adventure.player); break;
            case 6 :
                if (check_player(adventure.player)) {break;}
                print_find_the_greatest(adventure.player, &items); break;
            case 7:
                if (check_player(adventure.player)) {break;}
                find_id_by_name(adventure.player, &items); break;
            case 8:
                if (check_player(adventure.player)) {break;}
                diary(adventure.player, &game_time, &items); break;
            case 9:
                if (check_player(adventure.player)) {break;}
                check_village(&game_time); break;
            case 10:
                if (check_player(adventure.player)) {break;}
                game(adventure.player, &game_time, &items); break;
            case 11:
                if (check_player(adventure.player)) {break;}
                print_buy_home(adventure.player); break;
            case 12:
                if (check_player(adventure.player)) {break;}
                daily_game(adventure.player, &items, launched_at); break;
            case INPUT_SAVE:
                if (check_player(adventure.player)) {break;}
                save_player(adventure.player, &game_time); break;
            case INPUT_LOAD:
                adventure.player = load_player(adventure.player, &game_time, SAVE_FILE); break;
            case INPUT_STATS:
                if (check_player(adventure.player)) {break;}
                print_stats(adventure.player); break;
            case 0 :
                free_player(adventure.player);
                return 0;
            case 123321:
                if (check_player(adventure.player)) {break;}
                adventure.player->gold = 999999; break;
            default: printf("Нет такого пункта!!!\n"); break;
            case INPUT_INVALID: printf("Введите номер пункта или S, L, P.\n"); break;
                
        }
    }
}
