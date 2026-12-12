#include "inventory.h"
#include "constants.h"
#include "console.h"
#include "items.h"
#include <iostream>

void initInventory(Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ID_nothing;
    if (INVENTORY_SIZE > 4) {
        p->inventory[1] = ID_wood;
        p->inventory[2] = ID_stone;
        p->inventory[3] = ID_seed;
        p->inventory[4] = ID_iron;
    }
}

void showInventory(const Player* p) {
    std::cout << "\n--- Инвентарь " << p->name << " ---\n";
    for (int i = 0; i < INVENTORY_SIZE; i++)
        std::cout << "Слот " << i << ": [" << p->inventory[i] << "] - "
                  << getItemName(p->inventory[i]) << "\n";
}

void placeItem(Player* p) {
    const int slot = readInt(0, INVENTORY_SIZE - 1, "Введите номер слота (0-9): ");
    const int id   = readInt(0, MAX_ITEMS - 1, "Введите ID предмета (0-9): ");
    p->inventory[slot] = id;
    std::cout << "В слот " << slot << " помещен: " << getItemName(id) << "\n";
}

void dropItem(Player* p) {
    const int slot = readInt(0, INVENTORY_SIZE - 1,
        "Введите номер слота (0-9), чтобы очистить: ");
    p->inventory[slot] = ID_nothing;
    std::cout << "Слот " << slot << " очищен.\n";
}

void auditResources(const Player* p) {
    const int target = readInt(0, MAX_ITEMS - 1, "Введите ID предмета: ");
    int total = 0;
    std::cout << getItemName(target) << " (ID " << target << ") в слотах: ";
    for (int i = 0; i < INVENTORY_SIZE; i++)
        if (p->inventory[i] == target) { std::cout << i << " "; total++; }
    if (!total) std::cout << "отсутствует";
    std::cout << "\nКоличество: " << total << "\n";
}

void searchItemByName(const Player* p) {
    char query[MAX_NAME_LEN];
    readLine(query, MAX_NAME_LEN, "Введите название предмета: ");
    const int id = findItemIdByName(query);
    if (id < 0) { std::cout << "Не найден.\n"; return; }
    bool any = false;
    std::cout << "\"" << query << "\" (ID " << id << ") в слотах: ";
    for (int i = 0; i < INVENTORY_SIZE; i++)
        if (p->inventory[i] == id) { std::cout << i << " "; any = true; }
    if (!any) std::cout << "отсутствует";
    std::cout << "\n";
}

int emptySlot(const Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++)
        if (p->inventory[i] == ID_nothing) return i;
    return -1;
}