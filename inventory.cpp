#include "inventory.h"          // свой заголовок (объявления функций инвентаря)
#include "constants.h"          // константы: INVENTORY_SIZE, ID_nothing, MAX_ITEMS
#include "console.h"            // readInt, readLine, учимся читать!
#include "items.h"              // getItemName, findItemIdByName, учимся взять предмет и найти предмет!
#include <iostream>             // std::cout, наше любимое

// ---- Заполнить инвентарь стартовым набором, привет набору новичка ----
void initInventory(Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ID_nothing;  // все слоты пустые
    if (INVENTORY_SIZE > 4) {                                   // если слотов хотя бы 5
        p->inventory[1] = ID_wood;                              // слот 1 - дерево
        p->inventory[2] = ID_stone;                             // слот 2 - камень
        p->inventory[3] = ID_seed;                              // слот 3 - семена
        p->inventory[4] = ID_iron;                              // слот 4 - железо
    }
}

// ---- Показать инвентарь, выворачивай карманы! ----
void showInventory(const Player* p) {
    std::cout << "\n--- Инвентарь " << p->name << " ---\n";     // заголовок с именем
    for (int i = 0; i < INVENTORY_SIZE; i++)                    // по всем слотам
        std::cout << "Слот " << i << ": [" << p->inventory[i] << "] - "  // номер слота и ID
                  << getItemName(p->inventory[i]) << "\n";      // название по ID
}

// ---- Положить предмет в слот, украсть у вора - не преступление! ----
void placeItem(Player* p) {
    const int slot = readInt(0, INVENTORY_SIZE - 1, "Введите номер слота (0-9): ");  // спросить слот, они умеют говорить?!
    const int id   = readInt(0, MAX_ITEMS - 1, "Введите ID предмета (0-9): ");       // спросить ID
    p->inventory[slot] = id;                                    // записать ID в слот
    std::cout << "В слот " << slot << " помещен: " << getItemName(id) << "\n";  // сообщение
}

// ---- Очистить слот ----
void dropItem(Player* p) {
    const int slot = readInt(0, INVENTORY_SIZE - 1,
        "Введите номер слота (0-9), чтобы очистить: ");         // спросить слот
    p->inventory[slot] = ID_nothing;                            // обнулить слот
    std::cout << "Слот " << slot << " очищен.\n";               // сообщение
}

// ---- Ревизия: сколько предметов с заданным ID ----
void auditResources(const Player* p) {
    const int target = readInt(0, MAX_ITEMS - 1, "Введите ID предмета: ");  // спросить ID
    int total = 0;                                              // счетчик найденных
    std::cout << getItemName(target) << " (ID " << target << ") в слотах: ";  // заголовок
    for (int i = 0; i < INVENTORY_SIZE; i++)                    // по всем слотам
        if (p->inventory[i] == target) { std::cout << i << " "; total++; }  // совпало - напечатать номер
    if (!total) std::cout << "отсутствует";                     // ни одного не нашли
    std::cout << "\nКоличество: " << total << "\n";             // итог
}

// ---- Поиск по названию ----
void searchItemByName(const Player* p) {
    char query[MAX_NAME_LEN];                                   // буфер под название
    readLine(query, MAX_NAME_LEN, "Введите название предмета: ");  // спросить название
    const int id = findItemIdByName(query);                     // найти ID по имени
    if (id < 0) { std::cout << "Не найден.\n"; return; }        // такого предмета нет
    bool any = false;                                           // флаг "нашли хоть один"
    std::cout << "\"" << query << "\" (ID " << id << ") в слотах: ";  // заголовок
    for (int i = 0; i < INVENTORY_SIZE; i++)                    // по всем слотам
        if (p->inventory[i] == id) { std::cout << i << " "; any = true; }  // совпало - номер
    if (!any) std::cout << "отсутствует";                       // ни одного
    std::cout << "\n";                                          // перевод строки
}

// ---- Найти первый свободный слот. -1 = нет места ----
int emptySlot(const Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++)                    // по всем слотам
        if (p->inventory[i] == ID_nothing) return i;            // пустой - вернуть индекс
    return -1;                                                  // свободных нет
}