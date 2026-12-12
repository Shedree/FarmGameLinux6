#pragma once
#include <string>
#include "player.h"
#include "map.h"
#include "entity.h"

int  calcDamage(int attack, int defense);

// true — герой упал и пал (обморок). false — победа или бегство.
bool battleLoop(Player* player, Map* map, Entity* e, int floor_depth,
                int& monsters_killed, std::string& event);