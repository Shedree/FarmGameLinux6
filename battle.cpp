#include "battle.h"
#include "console.h"
#include "constants.h"
#include "items.h"
#include "inventory.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <thread>
#include <chrono>

using std::cout;
using std::string;

int calcDamage(int attack, int defense) {
    int dmg = attack - defense / 2;
    return dmg < 1 ? 1 : dmg;
}

static const char* monsterEncounterPhrase() {
    static const char* p[] = {
        "Из мрака — тварь.",
        "Тварь преграждает путь.",
        "Скрежет когтей во тьме.",
        "Холодный взгляд. Тварь.",
        "Что-то живое. И голодное."
    };
    return p[rand() % 5];
}

static void renderBattleScreen(Player* p, Entity* e, const string& lastMsg) {
    clearScreen();
    cout << "\n";
    cout << "============================================\n";
    cout << "                  БОЙ\n";
    cout << "============================================\n";
    cout << "  " << e->name << "\n";
    cout << "  --- Порождение тьмы ---\n\n";
    cout << "               ψ(｀∇´)ψ\n\n";
    cout << "  HP монстра: " << e->hp << "/" << e->max_hp << "\n";
    cout << "============================================\n";
    cout << "  [1] Атака\n";
    cout << "  [2] Бегство (75%)\n";
    cout << "============================================\n";
    cout << "  HP: " << p->hp << "/" << p->max_hp
         << " | Стамина: " << p->stamina << "/" << p->max_stamina << "\n";
    cout << "============================================\n";
    if (!lastMsg.empty()) cout << "  > " << lastMsg << "\n";
    cout << "\n  Действие: ";
}

static void renderVictoryScreen(Entity* e, int goldGained, const string& dropName) {
    clearScreen();
    cout << "\n";
    cout << "============================================\n";
    cout << "                 ПОБЕДА\n";
    cout << "============================================\n";
    cout << "  " << e->name << "\n";
    cout << "  --- Порождение тьмы ---\n\n";
    cout << "               [ мертв ]\n\n";
    cout << "  Вы победили!\n";
    cout << "  Золото: +" << goldGained << "\n";
    if (!dropName.empty()) cout << "  Трофей: " << dropName << "\n";
    cout << "============================================\n";
    cout << "\n  Возврат к карте...\n";
}

static void renderFleeScreen(Player* p) {
    clearScreen();
    cout << "\n";
    cout << "============================================\n";
    cout << "               БЕГСТВО\n";
    cout << "============================================\n\n";
    cout << "  Вы отступили во тьму.\n\n";
    cout << "  HP: " << p->hp << "/" << p->max_hp
         << " | Стамина: " << p->stamina << "/" << p->max_stamina << "\n";
    cout << "============================================\n";
    cout << "\n  Возврат к карте...\n";
}

static bool applyShield(Player* p, int& damage, string& msg) {
    if (p->hp < p->max_hp * SHIELD_HP_THRESHOLD_PERCENT / 100
        && !p->shield_used_this_floor) {
        p->shield_used_this_floor = true;
        damage = 0;
        msg = "Щит пробудился. Удар погашен.";
        return true;
    }
    return false;
}

bool battleLoop(Player* player, Map* map, Entity* e, int floor_depth,
                int& monsters_killed, string& event) {
    string lastMsg = monsterEncounterPhrase();

    while (true) {
        renderBattleScreen(player, e, lastMsg);

        std::string line;
        if (!std::getline(std::cin, line)) return false;
        if (line.empty()) continue;
        const int choice = line[0] - '0';

        if (choice == 1) {
            if (player->stamina < INTERACT_STAMINA_COST) {
                lastMsg = "Слишком устал. Нужен отдых.";
                continue;
            }
            player->stamina -= INTERACT_STAMINA_COST;

            int dmg = calcDamage(player->attack, e->defense);
            e->hp -= dmg;

            if (e->hp <= 0) {
                e->is_alive = 0;
                map->cells[e->y][e->x] = TILE_FLOOR;
                int gold = MONSTER_GOLD_BASE * floor_depth;
                player->gold += gold;
                monsters_killed++;

                string dropName;
                if (rand() % 100 < 30) {
                    int slot = emptySlot(player);
                    if (slot >= 0) {
                        int dropId = (rand() % 2 == 0) ? ID_diamond : ID_gold;
                        player->inventory[slot] = dropId;
                        dropName = getItemName(dropId);
                    }
                }

                renderVictoryScreen(e, gold, dropName);
                std::this_thread::sleep_for(std::chrono::seconds(3));
                return false;
            }

            int mdmg = calcDamage(e->attack, player->defense);
            string shieldMsg;
            if (applyShield(player, mdmg, shieldMsg))
                lastMsg = "Удар (" + std::to_string(dmg) + "). " + shieldMsg;
            else {
                player->hp -= mdmg;
                lastMsg = "Удар (" + std::to_string(dmg)
                        + "). Ответ: -" + std::to_string(mdmg) + " HP.";
            }

            if (player->hp <= 0) {
                lastMsg = "Тьма поглощает тебя.";
                return true;
            }
        }
        else if (choice == 2) {
            if (rand() % 100 < 75) {
                renderFleeScreen(player);
                std::this_thread::sleep_for(std::chrono::seconds(2));
                event = "Бегство удалось.";
                return false;
            }
            int mdmg = calcDamage(e->attack, player->defense);
            string shieldMsg;
            if (applyShield(player, mdmg, shieldMsg))
                lastMsg = "Бегство не удалось! " + shieldMsg;
            else {
                player->hp -= mdmg;
                lastMsg = "Бегство не удалось! Ответ: -"
                        + std::to_string(mdmg) + " HP.";
            }
            if (player->hp <= 0) {
                lastMsg = "Тьма поглощает тебя.";
                return true;
            }
        }
        else {
            lastMsg = "Неверный ввод. [1] Атака, [2] Бегство.";
        }
    }
}