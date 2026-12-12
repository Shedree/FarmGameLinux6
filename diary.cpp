#include "diary.h"
#include "constants.h"
#include "console.h"
#include "items.h"
#include <fstream>
#include <iostream>

void writeDiary(const Player* p, int day, int hour) {
    std::ofstream f("diary.txt", std::ios::app);
    if (!f.is_open()) {
        std::cout << "Ошибка: diary.txt не открыт.\n";
        return;
    }
    f << "=== Запись в дневнике ===\n"
      << "Фермер: " << p->name << "\n"
      << "Время: День " << day << ", " << formatClock(hour) << "\n"
      << "HP: " << p->hp << "/" << p->max_hp << "\n"
      << "Выносливость: " << p->stamina << "/" << p->max_stamina << "\n"
      << "Золото: " << p->gold << "\n";
    if (p->has_relic)
        f << "Реликвия: " << p->active_relic.name
          << " — " << p->active_relic.description << "\n";
    f << "Инвентарь:\n";
    for (int i = 0; i < INVENTORY_SIZE; i++)
        f << "  Слот " << i << ": [" << p->inventory[i] << "] - "
          << getItemName(p->inventory[i]) << "\n";
    f << "=========================\n\n";
    std::cout << "Состояние успешно записано в diary.txt\n";
}

void appendAdventureReport(int day, int hour, int floor,
                           int resources, int monsters) {
    std::ofstream f("diary.txt", std::ios::app);
    if (!f.is_open()) return;
    f << "=== Отчёт о вылазке ===\n"
      << "Время: День " << day << ", " << formatClock(hour) << "\n"
      << "Достигнут этаж: " << floor << "\n"
      << "Ресурсов добыто: " << resources << "\n"
      << "Монстров повержено: " << monsters << "\n"
      << "=========================\n\n";
}