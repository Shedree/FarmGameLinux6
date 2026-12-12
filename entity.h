#pragma once
#include "constants.h"

enum EntityType {
    ENT_NONE = 0,
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

struct Entity {
    EntityType type;
    char symbol;
    int  x, y;
    int  hp, max_hp;
    int  attack;
    int  defense;
    int  drop_item_id;
    int  is_alive;
    char name[64];
};

Entity* generateEntities(char** cells, int width, int height,
                         int floor_depth, int* out_count);
void    freeEntities(Entity* entities);
Entity* findEntityAt(Entity* entities, int count, int x, int y);