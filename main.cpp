#include <cstring>              // функции для работы со строками
#include <iostream>             // std::cout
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
#include <windows.h>            // (только для Windows)
#endif

using std::cout;                // сокращение: cout вместо std::cout

// ---- Проверка: создан ли персонаж ----
static bool ensurePlayer(const Player* player) {
    if (!player) {                                          // указатель пустой
        cout << "Сначала создайте персонажа (пункт 1).\n";  // подсказка игроку
        return false;                                       // сигнал "не создан"
    }
    return true;                                            // персонаж есть
}

// ---- Подменю "Время": часы, ожидание, сон ----
static void menuTime(Player* player, int& day, int& hour) {
    while (true) {                                          // цикл до выхода (0)
        cout << "\n--- Время: [1] посмотреть часы [2] подождать [3] лечь спать [0] назад ---\n";
        const int c = readInt(0, 3, "Действие: ");          // спросить действие
        if (c == 0) return;                                 // выход из подменю

        if (c == 1) {                                       // [1] посмотреть часы
            printTime(day, hour);                           // напечатать "День N, HH:00"
        } else if (c == 2) {                                // [2] подождать
            if (hour == HOUR_NIGHT_START) {                 // уже 02:00
                cout << "Уже 02:00 - фермер должен спать. Идите спать.\n";
                continue;
            }
            const int hours_to_2am = (hour < HOUR_NIGHT_START)
                ? (HOUR_NIGHT_START - hour)                 // еще до полуночи
                : (HOURS_IN_DAY - hour + HOUR_NIGHT_START); // уже после полуночи
            if (hours_to_2am <= 1) {                        // ждать некуда
                cout << "Уже почти 02:00 - ждать нельзя. Идите спать.\n";
                continue;
            }
            const int max_wait = hours_to_2am - 1;          // максимум, сколько можно ждать
            const int h = readInt(1, max_wait, "Сколько часов ждать? ");
            advanceTime(day, hour, h);                      // сдвинуть время на h часов
            printTime(day, hour);                           // показать новое время
        } else if (c == 3) {                                // [3] лечь спать
            day++;                                          // следующий день
            hour = REST_START_HOUR;                         // встаем в 8:00
            player->hp      = player->max_hp;               // HP на максимум
            player->stamina = player->max_stamina;          // стамина на максимум
            cout << "Вы спали. День " << day << ", " << formatClock(hour) << ".\n";
            cout << "HP и выносливость восстановлены.\n";
        }
    }
}

// ---- Подменю "Инвентарь" ----
static void menuInventory(Player* player) {
    while (true) {                                          // цикл до выхода (0)
        cout << "\n--- Инвентарь: [1] показать [2] положить [3] выбросить "
                "[4] ревизия [5] поиск [0] назад ---\n";
        const int c = readInt(0, 5, "Действие: ");          // спросить действие
        if (c == 0) return;                                 // выход
        if (c == 1) showInventory(player);                  // [1] показать
        if (c == 2) placeItem(player);                      // [2] положить
        if (c == 3) dropItem(player);                       // [3] выбросить
        if (c == 4) auditResources(player);                 // [4] ревизия
        if (c == 5) searchItemByName(player);               // [5] поиск
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);                                    // кодовая страница ввода (UTF-8)
    SetConsoleOutputCP(65001);                              // кодовая страница вывода (UTF-8)
#endif

    loadItemNames();                                        // загрузить названия предметов из items.txt

    Player* player = nullptr;                               // указатель на героя (пока пустой)
    int current_day  = 1;                                   // текущий день
    int current_hour = 8;                                   // текущий час (8:00)
    int choice;                                             // выбор пункта меню

    do {
        cout << "\n=== Ферма";                              // заголовок меню
        if (player) cout << " " << player->name;            // если есть герой - его имя
        cout << " | День " << current_day << " | " << formatClock(current_hour) << " ===\n";
        cout << "1. Создать / пересоздать персонажа\n";     // пункты меню
        cout << "2. Карточка персонажа\n";
        cout << "3. Время            [посмотреть / подождать / лечь спать]\n";
        cout << "4. Инвентарь        [показать / положить / выбросить / ревизия / поиск]\n";
        cout << "5. Дневник\n";
        cout << "6. Парсер input.txt\n";
        cout << "7. Приключение\n";
        cout << "0. Выход\n";

        choice = readInt(0, 7, "Выберите действие: ");      // спросить пункт (0..7)

        switch (choice) {
        case 0:                                             // [0] выход
            cout << "Выход. До свидания";
            if (player) cout << ", " << player->name;       // попрощаться по имени
            cout << "!\n";
            break;
        case 1: {                                           // [1] создать/пересоздать
            if (player) {                                   // если уже есть
                const int ans = readInt(0, 1,
                    "Персонаж уже существует. Удалить и создать заново? (1 - да, 0 - нет): ");
                if (!ans) break;                            // отказались - не выходим из меню
                destroyPlayer(player);                      // освободить старого
                player = nullptr;                           // обнулить указатель
            }
            player = createPlayer();                        // создать нового
            if (player)
                cout << "Персонаж \"" << player->name << "\" создан.\n";
            break;
        }
        case 2:                                             // [2] карточка
            if (!ensurePlayer(player)) break;               // нужен герой
            printPlayerCard(player, current_day, current_hour);
            break;
        case 3:                                             // [3] время
            if (!ensurePlayer(player)) break;
            menuTime(player, current_day, current_hour);    // войти в подменю
            break;
        case 4:                                             // [4] инвентарь
            if (!ensurePlayer(player)) break;
            menuInventory(player);                          // войти в подменю
            break;
        case 5:                                             // [5] дневник
            if (!ensurePlayer(player)) break;
            writeDiary(player, current_day, current_hour);  // записать в diary.txt
            break;
        case 6:                                             // [6] парсер
            parseConfig();                                  // разобрать input.txt
            break;
        case 7:                                             // [7] приключение
            if (!ensurePlayer(player)) break;
            runAdventure(player, current_day, current_hour); // запустить приключение
            break;
        }
    } while (choice != 0);                                  // цикл, пока не выбран выход

    if (player) destroyPlayer(player);                      // освободить героя перед выходом
    return 0;                                               // успешное завершение
}