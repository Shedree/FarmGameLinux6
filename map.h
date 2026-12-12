#pragma once
#include "entity.h"

struct Map {
    char**  cells;
    int     width;
    int     height;
    int     heroX;
    int     heroY;
    char    under_hero;
    int     floor;
    int     startX, startY;
    Entity* entities;
    int     entity_count;
};

Map*  createMap(int floor_num);
void  destroyMap(Map* m);

bool  isInside(const Map& m, int x, int y);
bool  isWalkable(const Map& m, int x, int y);
bool  findFreeCell(const Map& m, int& outX, int& outY);

void  printMap(const Map& m);
bool  moveHero(Map& m, int dx, int dy);