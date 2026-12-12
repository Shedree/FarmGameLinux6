#include "player.h"             
#include "console.h"            
#include "items.h"              
#include "game_time.h"          // formatClock
#include <iostream>             // std::cout
#include <cstring>              // std::strncpy, std::memset память строки и массивы
#include <cstdlib>              // malloc, free, std::rand, тупо работа с памятью

// ---- Название реликвии по её эффекту ----
const char* getRelicName(int effect) {
    switch (effect) {                                       // по коду эффекта
        case RELIC_GREED_RING:  return "Кольцо жадности";   // кольцо
        case RELIC_SPEED_BOOTS: return "Сапоги-скороходы";  // сапоги
        case RELIC_TROLL_STONE: return "Камень тролля";     // камень
        default:                return "Нет";               // нет реликвии
    }
}

// ---- Описание реликвии по её эффекту ----
const char* getRelicDescription(int effect) {
    switch (effect) {                                                               // по коду эффекта
        case RELIC_GREED_RING:  return "Удваивает золото за этаж, но шаг тратит 2 стамины";  // кольцо
        case RELIC_SPEED_BOOTS: return "Переход на этаж тратит 1 стамину вместо 5";  // сапоги
        case RELIC_TROLL_STONE: return "Восстанавливает 1 HP за шаг";               // камень
        default:                return "Нет реликвии";                              // нет реликвии
    }
}

// ---- Собрать структуру Relic по коду эффекта ----
static Relic makeRelic(int effect) {
    Relic r;                                                // локальная структура
    r.effect = effect;                                      // код эффекта
    std::strncpy(r.name, getRelicName(effect), RELIC_NAME_LEN - 1);           // скопировать название
    r.name[RELIC_NAME_LEN - 1] = '\0';                                        // гарантированный терминатор
    std::strncpy(r.description, getRelicDescription(effect), RELIC_DESC_LEN - 1);  // скопировать описание
    r.description[RELIC_DESC_LEN - 1] = '\0';                                 // гарантированный терминатор
    return r;                                               // вернуть готовую структуру
}

// ---- Случайная реликвия ----
Relic makeRandomRelic() {
    const int effect = RELIC_GREED_RING + (std::rand() % (RELIC_EFFECT_COUNT - 1));  // 1..3
    return makeRelic(effect);                               // собрать и вернуть
}

// ---- Начислить опыт, при необходимости повысить уровень ----
bool gainExp(Player* p, int amount) {
    if (!p || amount <= 0) return false;                    // защита: нет героя или опыт <= 0
    p->exp += amount;                                       // добавить опыт
    bool leveled = false;                                   // флаг: повысился ли уровень
    while (p->exp >= p->exp_to_next) {                      // пока хватает опыта на новый уровень
        p->exp -= p->exp_to_next;                           // вычесть стоимость уровня
        p->level++;                                         // уровень +1
        p->attack      += LEVEL_ATTACK_BONUS;               // бонус к атаке
        p->max_hp      += LEVEL_HP_BONUS;                   // бонус к макс HP
        p->max_stamina += LEVEL_STAMINA_BONUS;              // бонус к макс стамине
        p->hp          = p->max_hp;                         // HP восстановить полностью
        p->stamina     = p->max_stamina;                    // стамину восстановить полностью
        p->exp_to_next = LEVEL_EXP_BASE * p->level;         // следующий порог: level * 20
        leveled = true;                                     // отметили повышение
    }
    return leveled;                                         // вернули результат
}

// ---- Создать персонажа (malloc + инициализация) ----
Player* createPlayer() {
    Player* p = (Player*)malloc(sizeof(Player));            // выделить память в куче
    if (!p) {                                               // malloc не смог
        std::cout << "Ошибка: не удалось выделить память под персонажа.\n";
        return nullptr;                                     // вернуть пустой указатель
    }
    std::memset(p, 0, sizeof(Player));                      // обнулить всю структуру

    readLine(p->name, FARMER_NAME_LEN + 1, "Введите имя вашего фермера: ");  // спросить имя
    if (p->name[0] == '\0') {                               // если имя пустое
        std::strncpy(p->name, "Безымянный фермер", FARMER_NAME_LEN);  // поставить дефолтное
        p->name[FARMER_NAME_LEN] = '\0';                    // гарантированный терминатор
    }

    p->level       = 1;                                     // стартовый уровень
    p->exp         = 0;                                     // опыт 0
    p->exp_to_next = LEVEL_EXP_BASE * p->level;             // порог до 2 уровня
    p->max_hp      = PLAYER_START_HP;                       // стартовое макс HP
    p->hp          = PLAYER_START_HP;                       // стартовое HP
    p->max_stamina = PLAYER_START_STAMINA;                  // стартовая макс стамина
    p->stamina     = PLAYER_START_STAMINA;                  // стартовая стамина
    p->gold        = PLAYER_START_GOLD;                     // стартовое золото
    p->attack      = PLAYER_START_ATTACK;                   // стартовая атака
    p->defense     = PLAYER_START_DEFENSE;                  // стартовая защита
    p->x = 0;                                               // координата X
    p->y = 0;                                               // координата Y

    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ID_nothing;  // все слоты пустые
    if (INVENTORY_SIZE > 4) {                               // если слотов хотя бы 5
        p->inventory[1] = ID_wood;                          // слот 1 - дерево
        p->inventory[2] = ID_stone;                         // слот 2 - камень
        p->inventory[3] = ID_seed;                          // слот 3 - семена
        p->inventory[4] = ID_iron;                          // слот 4 - железо
    }

    p->has_relic = false;                                   // реликвии нет
    p->active_relic.effect = RELIC_NONE;                    // эффект - "нет"
    p->active_relic.name[0] = '\0';                         // пустое имя реликвии
    p->active_relic.description[0] = '\0';                  // пустое описание
    p->shield_used_this_floor = false;                      // щит не использован на этаже

    return p;                                               // вернуть готового героя
}

// ---- Освободить память героя ----
void destroyPlayer(Player* p) {
    if (!p) return;                                         // nullptr - нечего освобождать
    std::cout << "Память структуры по адресу " << (void*)p << " освобождена\n";  // печать адреса
    free(p);                                                // вернуть память в кучу
}

// ---- Напечатать карточку персонажа ----
void printPlayerCard(const Player* p, int day, int hour) {
    if (!p) return;                                         // нет героя - выходим
    std::cout << "\n=== Карточка персонажа ===\n";          // заголовок
    std::cout << "Имя: " << p->name << "\n";                // имя
    std::cout << "Уровень: " << p->level                    // уровень
              << " (опыт " << p->exp << "/" << p->exp_to_next << ")\n";  // опыт
    std::cout << "HP: " << p->hp << "/" << p->max_hp << "\n";  // HP
    std::cout << "Выносливость: " << p->stamina << "/" << p->max_stamina << "\n";  // стамина
    std::cout << "Атака: " << p->attack << " | Защита: " << p->defense << "\n";   // атака и защита
    std::cout << "Золото: " << p->gold << "\n";             // золото
    std::cout << "Время: День " << day << ", " << formatClock(hour) << "\n";  // день и время
    if (p->has_relic)                                       // если есть реликвия
        std::cout << "Активная реликвия: " << p->active_relic.name  // её название
                  << " - " << p->active_relic.description << "\n";  // и описание
    else
        std::cout << "Активная реликвия: нет\n";            // иначе - "нет"
    std::cout << "Инвентарь:\n";                            // заголовок инвентаря
    for (int i = 0; i < INVENTORY_SIZE; i++) {              // по всем слотам
        std::cout << "  Слот " << i << ": [" << p->inventory[i] << "] - "  // номер и ID
                  << getItemName(p->inventory[i]) << "\n";  // название
    }
    std::cout << "==========================\n";           // нижняя рамка
}