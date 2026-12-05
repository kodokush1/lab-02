#ifndef ENTITY_H
#define ENTITY_H

#define EVENT_TEXT_SIZE 512
#define TREE_HP 10
#define ROCK_HP 15
#define ENTITY_STAT_GROWTH 20
#define MINING_STAMINA_COST 2
#define HEAL_HP 30
#define HEAL_STAMINA 20

#define MONSTER_HP 15
#define MONSTER_ATTACK 6
#define MONSTER_DEFENSE 5
#define FIGHT_STAMINA_COST 2
#define MONSTER_GOLD_REWARD 20
#define MONSTER_DROP_CHANCE 25

#define STUN_CHANCE 15
#define BLEED_CHANCE 15
#define BLEED_DAMAGE_PERCENT 30
#define BLEED_STEPS 3
#define NECK_BLEED_MULTIPLIER 10
#define TREE_BLEED_CHANCE 30
#define TREE_BLEED_DAMAGE 3

struct Map;
struct Player;
struct ItemCatalog;

enum EntityType {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

enum CombatEffect {
    NO_EFFECT,
    STUN_EFFECT,
    BLEED_EFFECT
};

enum BleedTurn {
    BLEED_MOVE,
    BLEED_ACTION
};

typedef struct Entity {
    enum EntityType type;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int bleed_damage;
    int bleed_steps;
} Entity;

int generate_entities(struct Map *map);
void free_entities(struct Map *map);
Entity *find_entity(struct Map *map, int x, int y);
int mine_resource(struct Map *map, Entity *resource, struct Player *player,
                   const struct ItemCatalog *items, char event[EVENT_TEXT_SIZE]);
void collect_heal(struct Map *map, Entity *heal, struct Player *player, char event[EVENT_TEXT_SIZE]);
void fight_monster(struct Map *map, Entity *monster, struct Player *player,
                   const struct ItemCatalog *items, char event[EVENT_TEXT_SIZE]);

int bleeding_step(struct Map *map, struct Player *player, const struct ItemCatalog *items,
                  enum BleedTurn turn, char event[EVENT_TEXT_SIZE]);

#endif
