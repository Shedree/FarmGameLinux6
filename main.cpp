#include <cstring>
#include <iostream>
#include "constants.h"
#include "console.h"
#include "items.h"
#include "player.h"
#include "inventory.h"
#include "game_time.h"
#include "diary.h"
#include "parser.h"
#include "adventure.h"

#ifdef _WIN32
#include <windows.h>
#endif

using std::cout;

static bool ensurePlayer(const Player* player) {
    if (!player) {
        cout << "Сначала создайте персонажа (пункт 1).\n";
        return false;
    }
    return true;
}

static void menuTime(Player* player, int& day, int& hour) {
    while (true) {
        cout << "\n--- Время: [1] посмотреть часы [2] подождать [3] лечь спать [0] назад ---\n";
        const int c = readInt(0, 3, "Действие: ");
        if (c == 0) return;

        if (c == 1) {
            printTime(day, hour);
        } else if (c == 2) {
            if (hour == HOUR_NIGHT_START) {
                cout << "Уже 02:00 — фермер должен спать. Идите спать.\n";
                continue;
            }
            const int hours_to_2am = (hour < HOUR_NIGHT_START)
                ? (HOUR_NIGHT_START - hour)
                : (HOURS_IN_DAY - hour + HOUR_NIGHT_START);
            if (hours_to_2am <= 1) {
                cout << "Уже почти 02:00 — ждать нельзя. Идите спать.\n";
                continue;
            }
            const int max_wait = hours_to_2am - 1;
            const int h = readInt(1, max_wait, "Сколько часов ждать? ");
            advanceTime(day, hour, h);
            printTime(day, hour);
        } else if (c == 3) {
            day++;
            hour = REST_START_HOUR;
            player->hp      = player->max_hp;
            player->stamina = player->max_stamina;
            cout << "Вы спали. День " << day << ", " << formatClock(hour) << ".\n";
            cout << "HP и выносливость восстановлены.\n";
        }
    }
}

static void menuInventory(Player* player) {
    while (true) {
        cout << "\n--- Инвентарь: [1] показать [2] положить [3] выбросить "
                "[4] ревизия [5] поиск [0] назад ---\n";
        const int c = readInt(0, 5, "Действие: ");
        if (c == 0) return;
        if (c == 1) showInventory(player);
        if (c == 2) placeItem(player);
        if (c == 3) dropItem(player);
        if (c == 4) auditResources(player);
        if (c == 5) searchItemByName(player);
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    loadItemNames();

    Player* player = nullptr;
    int current_day  = 1;
    int current_hour = 8;
    int choice;

    do {
        cout << "\n=== Ферма";
        if (player) cout << " " << player->name;
        cout << " | День " << current_day << " | " << formatClock(current_hour) << " ===\n";
        cout << "1. Создать / пересоздать персонажа\n";
        cout << "2. Карточка персонажа\n";
        cout << "3. Время            [посмотреть / подождать / лечь спать]\n";
        cout << "4. Инвентарь        [показать / положить / выбросить / ревизия / поиск]\n";
        cout << "5. Дневник\n";
        cout << "6. Парсер input.txt\n";
        cout << "7. Приключение\n";
        cout << "0. Выход\n";

        choice = readInt(0, 7, "Выберите действие: ");

        switch (choice) {
        case 0:
            cout << "Выход. До свидания";
            if (player) cout << ", " << player->name;
            cout << "!\n";
            break;
        case 1: {
            if (player) {
                const int ans = readInt(0, 1,
                    "Персонаж уже существует. Удалить и создать заново? (1 - да, 0 - нет): ");
                if (!ans) break;
                destroyPlayer(player);
                player = nullptr;
            }
            player = createPlayer();
            if (player)
                cout << "Персонаж \"" << player->name << "\" создан.\n";
            break;
        }
        case 2:
            if (!ensurePlayer(player)) break;
            printPlayerCard(player, current_day, current_hour);
            break;
        case 3:
            if (!ensurePlayer(player)) break;
            menuTime(player, current_day, current_hour);
            break;
        case 4:
            if (!ensurePlayer(player)) break;
            menuInventory(player);
            break;
        case 5:
            if (!ensurePlayer(player)) break;
            writeDiary(player, current_day, current_hour);
            break;
        case 6:
            parseConfig();
            break;
        case 7:
            if (!ensurePlayer(player)) break;
            runAdventure(player, current_day, current_hour);
            break;
        }
    } while (choice != 0);

    if (player) destroyPlayer(player);
    return 0;
}