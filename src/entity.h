#ifndef ENTITY_H
#define ENTITY_H

struct Map;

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

#endif
