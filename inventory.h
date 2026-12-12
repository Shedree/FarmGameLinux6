#pragma once                    // защита от двойного включения заголовка, не надоело?

#include "player.h"             // структура Player (нужна для Player* в объявлениях)

void initInventory(Player* p);              // заполнить инвентарь стартовым набором
void showInventory(const Player* p);        // напечатать содержимое инвентаря
void placeItem(Player* p);                  // положить предмет в слот (спрашивает слот и ID)
void dropItem(Player* p);                   // очистить слот (спрашивает номер)
void auditResources(const Player* p);       // ревизия: сколько предметов с заданным ID
void searchItemByName(const Player* p);     // поиск предмета по названию
int  emptySlot(const Player* p);            // первый свободный слот, или -1 если места нет