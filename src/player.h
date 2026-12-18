#ifndef PLAYER_H
#define PLAYER_H

#include <time.h>

#include "time.h"
#include "farmhouse.h"

#define MAX_SLOTS 10
#define ITEM_NAME_SIZE 64
#define PLAYER_NAME_SIZE 256
#define MAX_NICKNAME_LENGTH 32

#define START_GOLD 1000
#define MAX_HP 100
#define START_ATTACK 5
#define START_DEFENSE 2
#define MAX_STAMINA 100

enum ItemId {
    ITEM_EMPTY,
    ITEM_WOOD,
    ITEM_STONE,
    ITEM_SWORD,
    ITEM_GOLD,
    ITEM_IRON,
    ITEM_PICKAXE,
    ITEM_BUCKET,
    ITEM_WATER,
    ITEM_HOE,
    ITEM_COUNT
};

typedef struct ItemCatalog {
    char names[ITEM_COUNT][ITEM_NAME_SIZE];
} ItemCatalog;

enum BleedPart {
    BLEED_LEG,
    BLEED_NECK,
    BLEED_ARM,
    BLEED_PART_COUNT
};

typedef struct Stats {
    int count_steps;
    int count_trees;
    int count_rocks;
    int count_heals;
    int count_defeated;
    int max_output;
    int max_input;
    int max_floor;
    int has_floor_record;
    double best_floor_seconds;
    double total_play_seconds;
} Stats;

typedef struct Player {
    char name[PLAYER_NAME_SIZE];
    Farmhouse home;
    Stats stats;
    time_t play_time_updated_at;
    int gold;
    int max_hp;
    int current_hp;
    int attack;
    int defense;
    int max_stamina;
    int current_stamina;
    int stunned;
    enum BleedPart bleed_part;
    int bleed_damage;
    int bleed_steps;
    int inventory[MAX_SLOTS];
    int x;
    int y;
} Player;

typedef struct {
    Player player;
} Creature;

void player_nickname(Player *player);
int check_player(Player *player);
int check_creature(Creature *creature);
void *create_player(Player *player, Time *game_time);
Player *create_player_menu(Player *player, Time *time);
void player_description(const Player *player, const Time *time, const ItemCatalog *items);
int add_item(Player *player, int item_id);
void up_item(Player *player);
void null_slot(Player *player);
void print_find_the_greatest(const Player *player, const ItemCatalog *items);
void find_id_by_name(const Player *player, const ItemCatalog *items);
void update_play_time(Player *player);
void print_stats(Player *player);
void free_player(Player *player);
void spend_stamina(Player *player, int amount);

#endif
