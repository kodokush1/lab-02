#include "utils.h"
#include "adventure.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>    // Библиотеки
#include <ctype.h>
#include <limits.h>

#define MAX_SCHEDULE_ROWS 13
#define NPC_TEXT_SIZE 256

typedef struct {
    char name[NPC_TEXT_SIZE];
    int start;
    int end;
    char location[NPC_TEXT_SIZE];
} NPC;

static int has_trailing_text(void) {
    int ch;
    int trailing_text = 0;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        if (!isspace(ch)) {trailing_text = 1;}
    }
    return trailing_text;
}

int input_check(void) {
    long long num;
    int result = scanf("%11lld", &num);
    int trailing_text = has_trailing_text();

    if (result != 1 || num < 0 || num > INT_MAX || trailing_text) {return INPUT_INVALID;}
    return (int)num;
}

int input_main_menu(void) {
    char key;
    if (scanf(" %c", &key) != 1) {return INPUT_INVALID;}
    int command;
    switch (toupper((unsigned char)key)) {
        case 'P': command = INPUT_STATS; break;
        case 'S': command = INPUT_SAVE; break;
        case 'L': command = INPUT_LOAD; break;
        default:
            ungetc((unsigned char)key, stdin);
            return input_check();
    }

    if (has_trailing_text()) {return INPUT_INVALID;}
    return command;
}

int input_inventory_check(int limit) {
    
    int num;
    do {
        num = input_check();
        if (num < 0 || num >= limit) {
            printf("Введите число от 0 до %d: ", limit - 1);
        }
    } while (num < 0 || num >= limit);

    return num;
    
}

//какая та шляпа чтобы считать количество символов и потом можно было пробелы ставить и там типа красиво
int utf8_len(char const *str) {
    
    int len = 0;

    while(*str) {
        if((*str & 0xC0) != 0x80) {
            len++;
        }
        str++;
    }
    return len;
    
}

//ПОДГРУЗКА ИМЕН ДЛЯ ИНВЕНТАРЯ
ItemCatalog load_items(void) {

    ItemCatalog items = {.names = {
        [ITEM_EMPTY] = "Пусто", [ITEM_WOOD] = "Дерево", [ITEM_STONE] = "Камень",
        [ITEM_SWORD] = "Меч", [ITEM_GOLD] = "Золото", [ITEM_IRON] = "Железо",
        [ITEM_PICKAXE] = "Кирка", [ITEM_BUCKET] = "Ведро", [ITEM_WATER] = "Вода",
        [ITEM_HOE] = "Мотыга"
    }};

    FILE *file_items = fopen("items.txt", "r");
    if (file_items == NULL) {
        printf("Файл items.txt недоступен. Загружены резервные названия.\n");
        return items;
    }

    char line[2 * ITEM_NAME_SIZE];
    while (fgets(line, sizeof line, file_items) != NULL) {
        long long id;
        char name[ITEM_NAME_SIZE];
        char extra;
        if (sscanf(line, "%11lld %63s %c", &id, name, &extra) == 2 && id >= 0 && id < ITEM_COUNT) {
            strcpy(items.names[id], name);
        }
    }

    fclose(file_items);
    return items;
    
}

//РАСПИСАНИЕ ЖИТЕЛЕЙ
static int load_input(NPC villagers[]) {

    FILE *f = fopen("input.txt", "r");
    if (f == NULL) {return 0;}

    int count = 0;
    char line[2 * NPC_TEXT_SIZE + 16];
    while (count < MAX_SCHEDULE_ROWS && fgets(line, sizeof line, f) != NULL) {
        NPC npc;
        if (sscanf(line, "%255[^;];%2d;%2d;%255[^\r\n]", npc.name, &npc.start, &npc.end, npc.location) == 4 &&
            npc.start >= 0 && npc.start < 24 && npc.end >= 0 && npc.end <= 24) {
            villagers[count++] = npc;
        }
    }

    fclose(f);
    return count;
    
}

static int is_at_location(const NPC *npc, int hour) {

    if (npc->start > npc->end) {return hour >= npc->start || hour < npc->end;}

    return hour >= npc->start && hour < npc->end;
    
}

void check_village(const Time *time) {

    NPC villagers[MAX_SCHEDULE_ROWS];
    int count = load_input(villagers);
    FILE *f = fopen("output.txt", "w");
    if (f == NULL) {printf("Ошибка при открытии файла\n"); return;}

    fprintf(f, "Время: %i:00\n", time->current_hour);

    if (count == 0) {
        printf("Расписание недоступно. Проверьте input.txt.\n");
        fprintf(f, "Расписание недоступно.\n");
    }

    for (int i = 0; i < count; i++) {

        int duplicate = 0;
        for (int k = 0; k < i; k++) {
            if (strcmp(villagers[i].name, villagers[k].name) == 0) {duplicate = 1;}
        }
        if (duplicate) {continue;}

        const char *location = "Спит дома";
        for (int j = 0; j < count; j++) {
            if (strcmp(villagers[i].name, villagers[j].name) == 0 && is_at_location(&villagers[j], time->current_hour)) {
                location = villagers[j].location;
            }
        }

        int space = 22 - utf8_len(villagers[i].name);
        fprintf(f, "%s", villagers[i].name);
        for (int j = 0; j < space; j++) {fprintf(f, " ");}
        fprintf(f, "[%s]\n", location);
    }

    fclose(f);
    
}

//ДНЕВНИК
void diary(const Player *player, const Time *time, const ItemCatalog *items) {
  
    FILE *file_diary = fopen("diary.txt", "a");
    if (file_diary == NULL) { printf("Ошибка при открытии файла\n"); return; }
    
    int space = 32 - utf8_len(player->name);
    fprintf(file_diary, "┌────────────────────────────────┐\n");
    printf("┌────────────────────────────────┐\n");
    fprintf(file_diary, "│%s", player->name);
    printf("│%s", player->name);
    for(int i = 0; i < space; i ++) { fprintf(file_diary, " "); printf(" "); }
    fprintf(file_diary, "│ %d День/%d:00\n", time->current_day, time->current_hour);
    printf("│ %d День/%d:00\n", time->current_day, time->current_hour);
    fprintf(file_diary, "├────────────────────────────────┤\n");
    printf("├────────────────────────────────┤\n");
    
    for(int i = 0; i < MAX_SLOTS; i ++){
        const char *name = items->names[player->inventory[i]];
        space = 22 - utf8_len(name);
        fprintf(file_diary, "│ Слот[%d]: %s", i, name);
        printf("│ Слот[%d]: %s", i, name);
        for(int j = 0; j < space; j++) { fprintf(file_diary, " "); printf(" "); }
        fprintf(file_diary, "│\n");
        printf("│\n");
    }
    fprintf(file_diary, "└────────────────────────────────┘\n");
    printf("└────────────────────────────────┘\n");
    fclose(file_diary);
    
}

void diary_adventure(const Adventure *adventure, const char *result) {

    FILE *file_diary = fopen("diary.txt", "a");
    if (file_diary == NULL) { printf("Не удалось открыть diary.txt для отчёта о походе.\n"); return;}

    int written = fprintf(file_diary,
                          "Поход героя %s | День: %d | Время: %02d:00 | Этаж: %d"
                          " | Ресурсов добыто: %d | Монстров побеждено: %d | Итог: %s\n",
                          adventure->player->name, adventure->time->current_day,
                          adventure->time->current_hour, adventure->map.floor,
                          adventure->resources_collected, adventure->monsters_defeated, result);

    if (fclose(file_diary) != 0 || written < 0) {printf("Не удалось записать отчёт о походе в diary.txt.\n");}

}

int records(int current, int max) {

    if (current > max) { return current; }
    return max;

}
