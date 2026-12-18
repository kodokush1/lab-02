#include "player.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        printf("Введите никнейм[до %d символов]: ", MAX_NICKNAME_LENGTH);
        if (scanf("%255s", player->name) != 1) {
            return;
        }
    } while (utf8_len(player->name) > MAX_NICKNAME_LENGTH);
}

void *create_player(Player *player, Time *game_time) {
    
    free_player(player);
    player = calloc(1, sizeof *player);
    
    if (check_memory(player) == 0) { return NULL; }

    const int starting_inventory[MAX_SLOTS] = {
        ITEM_EMPTY, ITEM_IRON, ITEM_STONE, ITEM_WOOD, ITEM_EMPTY,
        ITEM_IRON, ITEM_EMPTY, ITEM_WOOD, ITEM_WATER, ITEM_STONE
    };
    memcpy(player->inventory, starting_inventory, sizeof player->inventory);

    player_nickname(player);
    player->home = create_home(TENT);
    player->gold = START_GOLD;
    player->max_hp = MAX_HP;
    player->current_hp = MAX_HP;
    player->attack = START_ATTACK;
    player->defense = START_DEFENSE;
    player->max_stamina = MAX_STAMINA;
    player->current_stamina = MAX_STAMINA;
    game_time->current_day = 1;
    game_time->current_hour = 8;
    player->play_time_updated_at = time(NULL);
    
    return player;
    
}

Player *create_player_menu(Player *player, Time *time) {

    if (player != NULL) {
        printf("Персонаж уже создан. Хотите пересоздать? [1.да] [2.НЕТ]\n");
        if (input_check() != 1) {return player;}
    }

    return create_player(player, time);
}

static void print_inventory(const Player *player, const ItemCatalog *items) {

    for (int slot = 0; slot < MAX_SLOTS; slot++) {
        int id = player->inventory[slot];
        printf("Слот[%d]: (%d) (%s)\n", slot, id, items->names[id]);
    }
}

void player_description(const Player *player, const Time *time, const ItemCatalog *items) {

    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | День: %d | Время: %02d:00\n",
           player->current_hp, player->max_hp, player->current_stamina, player->max_stamina,
           player->gold, time->current_day, time->current_hour);
    print_inventory(player, items);
}

int add_item(Player *player, int item_id) {

    if (item_id <= ITEM_EMPTY || item_id >= ITEM_COUNT) {return 0;}

    for (int slot = 0; slot < MAX_SLOTS; slot++) {
        if (player->inventory[slot] == ITEM_EMPTY) {
            player->inventory[slot] = item_id;
            return 1;
        }
    }

    return 0;
    
}

void up_item(Player *player) {

    printf("Введите номер слота (0-%d):\n", MAX_SLOTS - 1);
    int slot = input_inventory_check(MAX_SLOTS);
    printf("Введите ID предмета (0-%d):\n", ITEM_COUNT - 1);
    player->inventory[slot] = input_inventory_check(ITEM_COUNT);
    
}

void null_slot(Player *player) {

    printf("Введите номер слота [0-%d]\n", MAX_SLOTS - 1);
    int slot = input_inventory_check(MAX_SLOTS);
    player->inventory[slot] = ITEM_EMPTY;
    
}

void print_find_the_greatest(const Player *player, const ItemCatalog *items) {

    int counts[ITEM_COUNT] = {0};
    for (int slot = 0; slot < MAX_SLOTS; slot++) {
        int id = player->inventory[slot];
        if (id != ITEM_EMPTY) {counts[id]++;}
    }

    int favorite = ITEM_EMPTY;
    for (int id = ITEM_EMPTY + 1; id < ITEM_COUNT; id++) {
        if (counts[id] > counts[favorite]) {favorite = id;}
    }

    if (favorite == ITEM_EMPTY) {
        printf("Инвентарь пуст\n");
    }
    else {
        printf("Любимый ресурс: %s | ID: %d | Слотов: %d\n",
               items->names[favorite], favorite, counts[favorite]);
    }
    
}

void find_id_by_name(const Player *player, const ItemCatalog *items) {

    char item_name[ITEM_NAME_SIZE];
    printf("Введите название искомого предмета: ");
    if (scanf("%63s", item_name) != 1) {
        printf("Ошибка ввода\n");
        return;
    }

    int id = INPUT_INVALID;
    for (int i = 0; i < ITEM_COUNT; i++) {
        if (strcmp(item_name, items->names[i]) == 0) {
            id = i;
            break;
        }
    }

    if (id == INPUT_INVALID) {
        printf("Такого предмета не существует\n");
        return;
    }

    int found = 0;
    for (int slot = 0; slot < MAX_SLOTS; slot++) {
        if (player->inventory[slot] == id) {
            if (!found) {printf("Предмет лежит в слотах: ");}
            printf("%d ", slot);
            found = 1;
        }
    }

    if (found) {printf("\n");}
    else {printf("Предмет не найден в инвентаре\n");}
    
}

void update_play_time(Player *player) {

    time_t now = time(NULL);
    if (now != (time_t)-1) {
        if (player->play_time_updated_at != (time_t)-1 && now >= player->play_time_updated_at) {
            player->stats.total_play_seconds += difftime(now, player->play_time_updated_at);
        }
        player->play_time_updated_at = now;
    }

}

void print_stats(Player *player) {

    update_play_time(player);
    const Stats *stats = &player->stats;
    printf("Статистика героя %s\n"
           "Шаги: %d | Дерево: %d | Камень: %d | Аптечки: %d\n"
           "Победы: %d | Максимальный этаж: %d\n"
           "Макс. нанесённый урон: %d | Макс. полученный урон: %d\n",
           player->name, stats->count_steps, stats->count_trees, stats->count_rocks,
           stats->count_heals, stats->count_defeated, stats->max_floor,
           stats->max_output, stats->max_input);
    if (stats->has_floor_record) {printf("Рекорд этажа: %.0f сек.\n", stats->best_floor_seconds);}
    else {printf("Рекорд этажа: пока нет.\n");}
    printf("Общее время в игре: %.0f сек.\n", stats->total_play_seconds);

}

void free_player(Player *player) {

    if (player == NULL) {return;}

    print_stats(player);
    printf("Память структуры по адресу %p освобождена\n", (void *)player);
    free(player);
    
}

void spend_stamina(Player *player, int amount) {
    
    player->current_stamina -= amount;
    if (player->current_stamina <= 0) { player->current_stamina = 0;}
    
}
