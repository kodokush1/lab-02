#ifndef ENTITY_H
#define ENTITY_H

#define EVENT_TEXT_SIZE 160

struct Map;
struct Player;
struct ItemCatalog;

enum EntityType {
    ENT_TREE,
    ENT_ROCK
};

typedef struct Entity {
    enum EntityType type;
    int x;
    int y;
    int hp;
    int drop_item_id;
} Entity;

int generate_entities(struct Map *map);
void free_entities(struct Map *map);
Entity *find_entity(struct Map *map, int x, int y);
void mine_resource(struct Map *map, Entity *resource, struct Player *player,
                   const struct ItemCatalog *items, char event[EVENT_TEXT_SIZE]);

#endif
