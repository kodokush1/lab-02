#ifndef FARMHOUSE_H
#define FARMHOUSE_H

struct Player;

enum HouseLevel {
    TENT,
    HUT,
    HOUSE,
    MANSION
};

typedef struct Farmhouse {
    enum HouseLevel level;
    const char *name;
    int upgrade_cost;
    int comfort;
    int stamina_bonus;
} Farmhouse;

Farmhouse create_home(enum HouseLevel level);
void print_buy_home(struct Player *player);

#endif
