#include "player.h"
#include "console.h"
#include "items.h"
#include "game_time.h"
#include <iostream>
#include <cstring>
#include <cstdlib>

const char* getRelicName(int effect) {
    switch (effect) {
        case RELIC_GREED_RING:  return "Кольцо жадности";
        case RELIC_SPEED_BOOTS: return "Сапоги-скороходы";
        case RELIC_TROLL_STONE: return "Камень тролля";
        default:                return "Нет";
    }
}

const char* getRelicDescription(int effect) {
    switch (effect) {
        case RELIC_GREED_RING:  return "Удваивает золото за этаж, но шаг тратит 2 стамины";
        case RELIC_SPEED_BOOTS: return "Переход на этаж тратит 1 стамину вместо 5";
        case RELIC_TROLL_STONE: return "Восстанавливает 1 HP за шаг";
        default:                return "Нет реликвии";
    }
}

static Relic makeRelic(int effect) {
    Relic r;
    r.effect = effect;
    std::strncpy(r.name, getRelicName(effect), RELIC_NAME_LEN - 1);
    r.name[RELIC_NAME_LEN - 1] = '\0';
    std::strncpy(r.description, getRelicDescription(effect), RELIC_DESC_LEN - 1);
    r.description[RELIC_DESC_LEN - 1] = '\0';
    return r;
}

Relic makeRandomRelic() {
    const int effect = RELIC_GREED_RING + (std::rand() % (RELIC_EFFECT_COUNT - 1));
    return makeRelic(effect);
}

Player* createPlayer() {
    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) {
        std::cout << "Ошибка: не удалось выделить память под персонажа.\n";
        return nullptr;
    }
    std::memset(p, 0, sizeof(Player));

    readLine(p->name, FARMER_NAME_LEN + 1, "Введите имя вашего фермера: ");
    if (p->name[0] == '\0') {
        std::strncpy(p->name, "Безымянный фермер", FARMER_NAME_LEN);
        p->name[FARMER_NAME_LEN] = '\0';
    }

    p->max_hp      = PLAYER_START_HP;
    p->hp          = PLAYER_START_HP;
    p->max_stamina = PLAYER_START_STAMINA;
    p->stamina     = PLAYER_START_STAMINA;
    p->gold        = PLAYER_START_GOLD;
    p->attack      = PLAYER_START_ATTACK;
    p->defense     = PLAYER_START_DEFENSE;
    p->x = 0;
    p->y = 0;

    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ID_nothing;
    if (INVENTORY_SIZE > 4) {
        p->inventory[1] = ID_wood;
        p->inventory[2] = ID_stone;
        p->inventory[3] = ID_seed;
        p->inventory[4] = ID_iron;
    }

    p->has_relic = false;
    p->active_relic.effect = RELIC_NONE;
    p->active_relic.name[0] = '\0';
    p->active_relic.description[0] = '\0';
    p->shield_used_this_floor = false;

    return p;
}

void destroyPlayer(Player* p) {
    if (!p) return;
    std::cout << "Память структуры по адресу " << (void*)p << " освобождена\n";
    free(p);
}

void printPlayerCard(const Player* p, int day, int hour) {
    if (!p) return;
    std::cout << "\n=== Карточка персонажа ===\n";
    std::cout << "Имя: " << p->name << "\n";
    std::cout << "HP: " << p->hp << "/" << p->max_hp << "\n";
    std::cout << "Выносливость: " << p->stamina << "/" << p->max_stamina << "\n";
    std::cout << "Атака: " << p->attack << " | Защита: " << p->defense << "\n";
    std::cout << "Золото: " << p->gold << "\n";
    std::cout << "Время: День " << day << ", " << formatClock(hour) << "\n";
    if (p->has_relic)
        std::cout << "Активная реликвия: " << p->active_relic.name
                  << " — " << p->active_relic.description << "\n";
    else
        std::cout << "Активная реликвия: нет\n";
    std::cout << "Инвентарь:\n";
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        std::cout << "  Слот " << i << ": [" << p->inventory[i] << "] - "
                  << getItemName(p->inventory[i]) << "\n";
    }
    std::cout << "==========================\n";
}