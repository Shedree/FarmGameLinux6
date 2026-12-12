#include "entity.h"
#include <cstdlib>
#include <cstring>
#include <iostream>

static const char* randomMonsterName() {
    static const char* names[] = {
        "Тень бездны",
        "Пожиратель душ",
        "Шепчущий ужас",
        "Кровавый клык",
        "Ползучий мрак",
        "Древний ужас",
        "Слепой охотник",
        "Ненасытный"
    };
    return names[rand() % 8];
}

static int monsterHp(int depth)     { return MONSTER_BASE_HP + (depth - 1) * MONSTER_SCALING_HP; }
static int monsterAttack(int depth) { return MONSTER_BASE_ATTACK + (depth - 1) * MONSTER_SCALING_ATTACK; }
static int monsterDefense(int depth){ return MONSTER_BASE_DEFENSE + (depth - 1) * MONSTER_SCALING_DEFENSE; }
static int treeHp(int depth)        { return TREE_BASE_HP + (depth - 1) * RESOURCE_SCALING_HP; }
static int rockHp(int depth)        { return ROCK_BASE_HP + (depth - 1) * RESOURCE_SCALING_HP; }

Entity* generateEntities(char** cells, int width, int height,
                         int floor_depth, int* out_count) {
    *out_count = 0;
    const int max_count = width * height;
    Entity* arr = (Entity*)malloc(max_count * sizeof(Entity));
    if (!arr) return nullptr;

    int count = 0;
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            if (cells[y][x] != TILE_FLOOR) continue;
            if (rand() % 100 >= ENTITY_DENSITY_PERCENT) continue;

            Entity e;
            e.x = x;
            e.y = y;
            e.is_alive = 1;
            e.attack = 0;
            e.defense = 0;
            e.drop_item_id = -1;
            e.name[0] = '\0';

            const int roll = rand() % 100;
            if (roll < MONSTER_CHANCE_PERCENT) {
                e.type    = ENT_MONSTER;
                e.symbol  = TILE_MONSTER;
                e.max_hp  = monsterHp(floor_depth);
                e.hp      = e.max_hp;
                e.attack  = monsterAttack(floor_depth);
                e.defense = monsterDefense(floor_depth);
                std::strncpy(e.name, randomMonsterName(), 63);
                e.name[63] = '\0';
            } else if (roll < MONSTER_CHANCE_PERCENT + HEAL_CHANCE_PERCENT) {
                e.type   = ENT_HEAL;
                e.symbol = TILE_HEAL;
                e.max_hp = e.hp = 0;
            } else if (roll < MONSTER_CHANCE_PERCENT + HEAL_CHANCE_PERCENT + 50) {
                e.type   = ENT_TREE;
                e.symbol = TILE_TREE;
                e.max_hp = treeHp(floor_depth);
                e.hp     = e.max_hp;
                e.drop_item_id = ID_wood;
            } else {
                e.type   = ENT_ROCK;
                e.symbol = TILE_ROCK;
                e.max_hp = rockHp(floor_depth);
                e.hp     = e.max_hp;
                e.drop_item_id = ID_stone;
            }

            arr[count++] = e;
            cells[y][x] = e.symbol;
        }
    }

    *out_count = count;
    return arr;
}

void freeEntities(Entity* entities) {
    if (!entities) return;
    std::cout << "Память массива сущностей по адресу "
              << (void*)entities << " освобождена\n";
    free(entities);
}

Entity* findEntityAt(Entity* entities, int count, int x, int y) {
    if (!entities) return nullptr;
    for (int i = 0; i < count; i++)
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y)
            return &entities[i];
    return nullptr;
}