#include "farmhouse.h"
#include "player.h"
#include "utils.h"

#include <stdio.h>

Farmhouse create_home(enum HouseLevel level) {

    const Farmhouse homes[] = {
        {TENT, "Палатка", 200, 70, 0},
        {HUT, "Хижина", 300, 100, 0},
        {HOUSE, "Дом", 500, 100, 15},
        {MANSION, "Особняк", 0, 100, 30}
    };

    return homes[level];
}

void buy_home(Player *player) {

    if (player->home.level == MANSION) {printf("У вас уже особняк. Это максимальный уровень жилья.\n"); return;}

    int cost = player->home.upgrade_cost;
    
    if (player->gold < cost) {printf("Не хватает золота. Нужно %d, у вас %d.\n", cost, player->gold); return;}

    player->gold -= cost;
    player->home = create_home(player->home.level + 1);
    printf("Теперь ваш ночлег %s. Потрачено золота: %d.\n", player->home.name, cost);
    
}

void buy_damage(Player *player) {
    
    if (player->gold < 300) {printf("Не хватает золота.\n"); return;}
    
    player->gold -= 300;
    player->attack++;
    printf("Урон +1.\n");
    
}

void print_buy_home(Player *player) {

    printf("МАГАЗИН\n"
           "1.Улучшить дом\n"
           "2.Текущий ночлег\n"
           "3.Посмотреть все улучшения\n"
           "4.Заточить оружие\n");
    
    if (player->home.level != MANSION) {
        printf("Следующее улучшение ночлега стоит %d золота.\n", player->home.upgrade_cost);
    }

    switch (input_check()) {
        case 1:
            buy_home(player); break;
        case 2:
            printf("Текущий ночлег: %s.\n", player->home.name);
            break;
        case 3:
            for (enum HouseLevel level = TENT; level <= MANSION; level++) {
                Farmhouse home = create_home(level);
                printf("%s: комфорт %d%%, бонус стамины +%d.\n",
                       home.name, home.comfort, home.stamina_bonus);
            }
            break;
        case 4:
            buy_damage(player); break;
        default: printf("Такого пункта нет в меню!!!\n"); break;
    }
    
}
