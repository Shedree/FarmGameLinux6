#pragma once
#include "player.h"

void initInventory(Player* p);
void showInventory(const Player* p);
void placeItem(Player* p);
void dropItem(Player* p);
void auditResources(const Player* p);
void searchItemByName(const Player* p);
int  emptySlot(const Player* p);