#define _POSIX_C_SOURCE 200809L

#include "save.h"
#include "utils.h"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SAVE_HEADER "LAB02 1"

int write_profile(FILE *file, const Player *player, const Time *game_time) {
    const Stats *stats = &player->stats;

    if (fprintf(file, "%s\n%s\n%d %d %d\n%d %d %d %d %d %d %d\n",
                SAVE_HEADER, player->name, game_time->current_day, game_time->current_hour,
                (int)player->home.level, player->gold, player->current_hp, player->max_hp,
                player->attack, player->defense, player->current_stamina, player->max_stamina) < 0) {
        return 0;
    }

    for (int i = 0; i < MAX_SLOTS; i++) {
        if (fprintf(file, "%d ", player->inventory[i]) < 0) {return 0;}
    }

    return fprintf(file, "\n%d %d %d %d %d %d %d %d %d\n%.17g %.17g\n",
                   stats->count_steps, stats->count_trees, stats->count_rocks, stats->count_heals,
                   stats->count_defeated, stats->max_output, stats->max_input, stats->max_floor,
                   stats->has_floor_record, stats->best_floor_seconds, stats->total_play_seconds) >= 0;
}

void save_player(Player *player, const Time *game_time) {
    char temp_path[] = SAVE_FILE ".tmp.XXXXXX";
    int de = mkstemp(temp_path);
    if (de == -1) {printf("Не удалось создать файл сохранения.\n"); return;}

    FILE *file = fdopen(de, "w");
    if (file == NULL) {
        close(de);
        remove(temp_path);
        printf("Не удалось открыть файл сохранения для записи.\n");
        return;
    }

    update_play_time(player);
    int written = write_profile(file, player, game_time);
    int closed = fclose(file);
    if (!written || closed != 0 || rename(temp_path, SAVE_FILE) != 0) {
        remove(temp_path);
        printf("Не удалось записать %s.\n", SAVE_FILE);
        return;
    }

    printf("Персонаж сохранён в %s.\n", SAVE_FILE);
}

int read_line(FILE *file, char *line, int capacity) {
    if (fgets(line, capacity, file) == NULL) {return 0;}

    char *end = strchr(line, '\n');
    if (end == NULL) {return 0;}
    if (end > line && end[-1] == '\r') {end--;}
    *end = '\0';
    return 1;
}

int read_integer(FILE *file, int *field) {
    long long value;
    if (fscanf(file, "%11lld", &value) != 1 || value < 0 || value > INT_MAX) {return 0;}

    int sep = fgetc(file);
    if (sep != EOF && !isspace(sep)) {return 0;}

    *field = (int)value;
    return 1;
}

int read_seconds(FILE *file, double *field) {
    char text[32];
    if (fscanf(file, " %31[0123456789.eE+-]", text) != 1) {return 0;}

    int separator = fgetc(file);
    if (separator != EOF && !isspace(separator)) {return 0;}

    char *end;
    double value = strtod(text, &end);
    if (end == text || *end != '\0' || !isfinite(value) || text[0] == '-') {return 0;}

    *field = value;
    return 1;
}

int read_profile(FILE *file, Player *player, Time *game_time) {
    
    char header[sizeof SAVE_HEADER + 2];
    char name[PLAYER_NAME_SIZE + 2];
    if (!read_line(file, header, sizeof header) || strcmp(header, SAVE_HEADER) != 0 ||
        !read_line(file, name, sizeof name) || name[0] == '\0' ||
        strlen(name) >= sizeof player->name || utf8_len(name) > MAX_NICKNAME_LENGTH) {
        return 0;
    }

    for (const char *ch = name; *ch; ch++) {
        if (isspace((unsigned char)*ch) || iscntrl((unsigned char)*ch)) {return 0;}
    }

    // Игровое время и уровень дома.
    int level;
    if (!read_integer(file, &game_time->current_day) ||
        !read_integer(file, &game_time->current_hour) ||
        !read_integer(file, &level)) {
        return 0;
    }

    // Характеристики героя.
    if (!read_integer(file, &player->gold) ||
        !read_integer(file, &player->current_hp) ||
        !read_integer(file, &player->max_hp) ||
        !read_integer(file, &player->attack) ||
        !read_integer(file, &player->defense) ||
        !read_integer(file, &player->current_stamina) ||
        !read_integer(file, &player->max_stamina)) {
        return 0;
    }

    // Инвентарь.
    for (int i = 0; i < MAX_SLOTS; i++) {
        if (!read_integer(file, &player->inventory[i]) || player->inventory[i] >= ITEM_COUNT) {
            return 0;
        }
    }

    // Статистика героя и время игры.
    Stats *stats = &player->stats;
    if (!read_integer(file, &stats->count_steps) ||
        !read_integer(file, &stats->count_trees) ||
        !read_integer(file, &stats->count_rocks) ||
        !read_integer(file, &stats->count_heals) ||
        !read_integer(file, &stats->count_defeated) ||
        !read_integer(file, &stats->max_output) ||
        !read_integer(file, &stats->max_input) ||
        !read_integer(file, &stats->max_floor) ||
        !read_integer(file, &stats->has_floor_record) ||
        !read_seconds(file, &stats->best_floor_seconds) ||
        !read_seconds(file, &stats->total_play_seconds)) {
        return 0;
    }

    char extra;
    if (fscanf(file, " %c", &extra) != EOF || ferror(file)) {return 0;}

    if (game_time->current_day < 1 || game_time->current_hour >= HOURS_PER_DAY ||
        level < TENT || level > MANSION || player->attack == 0 ||
        player->max_hp == 0 || player->current_hp > player->max_hp ||
        player->max_stamina == 0 || player->max_stamina > INT_MAX / 100 ||
        stats->has_floor_record > 1) {return 0;}

    player->home = create_home(level);
    if (player->current_stamina > player->max_stamina + player->home.stamina_bonus) {return 0;}

    strcpy(player->name, name);
    return 1;
    
}

Player *load_player(Player *current, Time *game_time, const char *path) {
    
    FILE *file = fopen(path, "r");
    if (file == NULL) {printf("Не удалось открыть сохранение %s.\n", path); return current;}

    Player *loaded = calloc(1, sizeof *loaded);
    if (loaded == NULL) {
        fclose(file);
        printf("Не хватило памяти для загрузки героя.\n");
        return current;
    }

    Time saved_time = {0};
    int valid = read_profile(file, loaded, &saved_time);
    int closed = fclose(file);
    if (!valid || closed != 0) {
        free(loaded);
        printf("Файл сохранения %s повреждён.\n", path);
        return current;
    }

    free_player(current);
    loaded->play_time_updated_at = time(NULL);
    *game_time = saved_time;
    printf("Персонаж %s загружен из %s.\n", loaded->name, path);
    return loaded;
    
}
