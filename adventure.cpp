#include "adventure.h"          
#include "map.h"                
#include "entity.h"             
#include "battle.h"             
#include "console.h"            
#include "constants.h"          
#include "player.h"             
#include "inventory.h"          // Подключение всех модулей
#include "game_time.h"          
#include "diary.h"              
#include "items.h"              
#include <iostream>             
#include <string>               
#include <cctype>               
#include <cstdlib>              
#include <ctime>                

using std::cout;                // сокращение для std::cout
using std::string;              // сокращение для std::string

// ---- INPUT: только чтение клавиши, без изменений состояния ----
static char readAdventureInput() {
    cout << "Действие (W/A/S/D, Q на D): ";                       // ввод
    std::string line;                                              // переменная для ввода (ну типо сюда вводиться вводимое)
    if (!std::getline(std::cin, line)) return 'Q';                 // EOF - выходим как Q
    if (line.empty()) return '\0';                                 // пусто - «ничего»
    char c = (char)std::toupper((unsigned char)line[0]);           // первый символ в верхний регистр
    if (c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'Q') return c;  // валидная команда
    return '\0';                                                   // невалидная - «ничего»
}

// ---- RENDER: очистка экрана + HUD + карта + последнее событие, я устал... ----
static void renderFrame(Player* p, Map* m, int floor, int day, int hour,
                        const string& event) {
    clearScreen();                                                 // очистить экран
    cout << "\n=== БАШНЯ | День " << day << " | " << formatClock(hour) << " ===\n";  // шапка
    cout << "--- Ур." << p->level << " (" << p->exp << "/" << p->exp_to_next << ")"   // уровень и опыт
         << " | HP: " << p->hp << "/" << p->max_hp                                    // HP
         << " | Стамина: " << p->stamina << "/" << p->max_stamina                     // стамина
         << " | Атака: " << p->attack << " | Защита: " << p->defense                  // атака/защита
         << " | Золото: " << p->gold                                                  // золото
         << " | Этаж: " << floor << "/" << MAX_TOWER_FLOORS << " ---\n";              // этаж
    if (p->has_relic)                                              // если есть реликвия
        cout << "Реликвия: " << p->active_relic.name               // её название
             << " (" << p->active_relic.description << ")\n";      // и описание
    printMap(*m);                                                  // напечатать карту
    cout << "[Последнее событие]: " << event << "\n";              // строка «последнее событие»
    cout << "[Время: " << formatClock(hour) << "] ";               // приглашение с временем
}

// ---- Взаимодействие с ресурсом/аптечкой (монстры - в battle.cpp) ----
static void interactResourceOrHeal(Player* player, Map* map, Entity* e,
                                   string& event, int& resources_gathered) {
    if (player->stamina < INTERACT_STAMINA_COST) {                 // мало стамины
        event = "Слишком устал. Нужен отдых.";                     // сообщение
        return;                                                    // выходим
    }
    player->stamina -= INTERACT_STAMINA_COST;                      // тратим 2 стамины

    if (e->type == ENT_TREE || e->type == ENT_ROCK) {              // дерево или камень
        int dmg = calcDamage(player->attack, 0);                   // урон (защита ресурса = 0)
        e->hp -= dmg;                                              // вычитаем HP ресурса
        if (e->hp <= 0) {                                          // ресурс сломан
            e->is_alive = 0;                                       // помечаем мёртвым
            map->cells[e->y][e->x] = TILE_FLOOR;                   // на карте - пол
            int slot = emptySlot(player);                          // ищем свободный слот
            if (slot >= 0) {                                       // слот есть
                player->inventory[slot] = e->drop_item_id;         // кладём предмет
                event = "Добыто: " + string(getItemName(e->drop_item_id)) + "!";  // сообщение
                resources_gathered++;                              // +1 к счётчику ресурсов

                const int expGained = EXP_PER_RESOURCE;            // сколько опыта за ресурс
                const bool leveled = gainExp(player, expGained);   // начисляем опыт, проверяем левелап
                event += " +" + std::to_string(expGained) + " опыта.";  // дописать в сообщение
                if (leveled) {                                     // если уровень повысился
                    event += " *** УРОВЕНЬ " + std::to_string(player->level)  // сообщение о левелапе
                          + "! Атака +1, HP +5, Стамина +10. ***";
                }
            } else {                                               // слотов нет
                event = "Рюкзак полон! Ресурс потерян.";           // сообщение
            }
        } else {                                                   // ресурс ещё жив
            event = "Удар (" + std::to_string(dmg) + "). Осталось "  // сообщение об ударе
                  + std::to_string(e->hp) + "/" + std::to_string(e->max_hp) + " HP.";
        }
        return;                                                    // выходим
    }

    if (e->type == ENT_HEAL) {                                     // аптечка
        int healed_hp = HEAL_HP_AMOUNT;                            // сколько лечим
        if (player->hp + healed_hp > player->max_hp)               // если перелечим
            healed_hp = player->max_hp - player->hp;               // обрезаем
        player->hp += healed_hp;                                   // добавляем HP
        int healed_st = HEAL_STAMINA_AMOUNT;                       // сколько стамины
        if (player->stamina + healed_st > player->max_stamina)     // если перелечим
            healed_st = player->max_stamina - player->stamina;     // обрезаем
        player->stamina += healed_st;                              // добавляем стамину

        e->is_alive = 0;                                           // аптечка исчезает
        map->cells[map->heroY][map->heroX] = map->under_hero;      // вернуть то, что под @
        map->heroX = e->x;                                         // шаг на X аптечки
        map->heroY = e->y;                                         // шаг на Y аптечки
        map->cells[e->y][e->x] = TILE_HERO;                        // рисуем @... а это только 1/3... @ ЭТО ЖЕ УХО!
        map->under_hero = TILE_FLOOR;                              // под героем - пол, всмысле поверхность

        event = "Исцеление. +" + std::to_string(healed_hp) + " HP, +"  // сообщение о лечении, только наружные раны, душевные тут не умеют лечить
              + std::to_string(healed_st) + " стамины.";
    }
}

// ---- Убрать @ с карты перед уходом на другой этаж ----
static void parkHero(Map* m) {
    if (!m || !m->cells) return;                                   // защита от nullptr
    if (isInside(*m, m->heroX, m->heroY) &&                        // координаты в пределах карты
        m->cells[m->heroY][m->heroX] == TILE_HERO)                 // и там @ (УХО)
        m->cells[m->heroY][m->heroX] = m->under_hero;              // вернуть under_hero
}

// ---- Найти клетку с заданным символом (лестницу) ----
static bool findTile(const Map& m, char tile, int& outX, int& outY) {
    for (int y = 0; y < m.height; y++)                             // по строкам
        for (int x = 0; x < m.width; x++)                          // по столбцам
            if (m.cells[y][x] == tile) { outX = x; outY = y; return true; }  // нашли
    return false;                                                  // не нашли
}

// ---- Поставить @ прямо на клетку лестницы ----
static void placeOnStair(Map* m, int sx, int sy, char type) {
    m->cells[sy][sx] = TILE_HERO;                                  // рисуем @ на лестнице
    m->heroX = sx;                                                 // координата X
    m->heroY = sy;                                                 // координата Y
    m->under_hero = type;                                          // под @ - лестница (D или U)
}

// ---- Сколько золота за подъём на этаж ----
static int floorGold(const Player* p, int floor) {
    int g = GOLD_PER_FLOOR_BASE * floor;                           // база * номер этажа
    if (p->has_relic && p->active_relic.effect == RELIC_GREED_RING) g *= 2;  // Кольцо - *2
    return g;                                                      // вернуть
}

// ---- Сколько стамины стоит переход на этаж ----
static int floorCost(const Player* p) {
    if (p->has_relic && p->active_relic.effect == RELIC_SPEED_BOOTS) return 1;  // Сапоги - 1
    return FLOOR_STAMINA_COST;                                     // иначе 5
}

// ---- Предложить реликвию (20% шанс) ----
static void offerRelic(Player* p) {
    if (rand() % 100 >= RELIC_FIND_CHANCE_PERCENT) return;         // не повезло - выход
    Relic r = makeRandomRelic();                                   // случайная реликвия
    cout << "\n=== Найдена реликвия: " << r.name << " ===\n";      // название
    cout << r.description << "\n";                                 // описание
    if (p->has_relic) cout << "Текущая: " << p->active_relic.name << "\n";  // текущая
    int choice = readInt(1, 2,                                     // спросить 1 или 2
        "1 - надеть (текущая пропадёт), 2 - продать за 25 золота: ");
    if (choice == 1) {                                             // надеть
        p->active_relic = r;                                       // заменить
        p->has_relic = true;                                       // флаг
        cout << "Вы надели: " << r.name << "\n";                   // сообщение
    } else {                                                       // продать
        p->gold += RELIC_SELL_PRICE;                               // +25 золота
        cout << "Продано за " << RELIC_SELL_PRICE << " золота.\n"; // сообщение
    }
}

// ---- Переход на другой этаж. true = прервать приключение ----
static bool handleFloorTransition(Player* player, Map** floors,
                                  int& currentFloor, int& day, int& hour,
                                  bool going_up) {
    int newFloor = going_up ? currentFloor + 1 : currentFloor - 1; // куда переходим
    bool isNew = (floors[newFloor - 1] == nullptr);                // этаж ещё не создан?

    player->stamina -= floorCost(player);                          // тратим стамину
    advanceTime(day, hour, 1);                                     // +1 час

    if (going_up && isNew) {                                       // подъём на новый этаж
        int g = floorGold(player, newFloor);                       // сколько золота
        player->gold += g;                                         // начисляем
        cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << newFloor << "/" << MAX_TOWER_FLOORS << " <<<\n";  // сообщение
        cout << "Награда: +" << g << " золота\n";                  // сообщение о награде
    } else if (going_up) {                                         // подъём на пройденный
        cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << newFloor << " (уже был — без награды) <<<\n";  // сообщение
    } else {                                                       // спуск
        cout << "\n<<< СПУСК НА ЭТАЖ " << newFloor << " >>>\n";    // сообщение
    }

    if (player->stamina <= 0) { cout << "Стамина на нуле!\n"; return true; }  // обморок
    if (isNightTime(hour))   { cout << "Ночь. Пора спать.\n"; return true; }   // обморок

    parkHero(floors[currentFloor - 1]);                            // убрать @ со старого этажа

    if (isNew) {                                                   // новый этаж
        floors[newFloor - 1] = createMap(newFloor);                // генерим
        if (!floors[newFloor - 1]) { cout << "Ошибка генерации.\n"; return true; }  // фейл, (это фиаско братан)
    }

    Map* nxt = floors[newFloor - 1];                               // указатель на новый этаж
    if (going_up) {                                                // поднимаемся
        placeOnStair(nxt, nxt->startX, nxt->startY, TILE_STAIRS_DOWN);  // @ на D
    } else {                                                       // спускаемся
        int ux, uy;                                                // координаты U
        if (findTile(*nxt, TILE_STAIRS_UP, ux, uy))                // U есть
            placeOnStair(nxt, ux, uy, TILE_STAIRS_UP);             // @ на U
        else                                                       // U нет
            placeOnStair(nxt, nxt->startX, nxt->startY, TILE_STAIRS_DOWN);  // @ на D
    }

    currentFloor = newFloor;                                       // обновить текущий этаж
    player->x = nxt->heroX;                                        // синхронизировать X
    player->y = nxt->heroY;                                        // синхронизировать Y
    player->shield_used_this_floor = false;                        // сброс щита
    if (going_up && isNew) offerRelic(player);                     // шанс реликвии
    return false;                                                  // приключение продолжается
}

// ---- Главный цикл приключения ----
void runAdventure(Player* player, int& day, int& hour) {
    if (!player) { cout << "Сначала создайте персонажа.\n"; return; }  // нет героя
    if (player->stamina <= 0) { cout << "Стамина на нуле. Отдохните.\n"; return; }  // нет стамины
    if (isNightTime(hour))    { cout << "Ночью не ходят. Ложитесь спать.\n"; return; }  // ночь

    std::srand((unsigned)std::time(nullptr));                      // сид рандома (не из мультика)
    Map* floors[MAX_TOWER_FLOORS] = {};                            // массив из 10 указателей на Map (типо карта, мэп)
    int currentFloor = 1;                                          // начинаем с 1 этажа
    floors[0] = createMap(1);                                      // генерим 1-й этаж
    if (!floors[0]) { cout << "Не удалось создать карту.\n"; return; }  // фейл

    placeOnStair(floors[0], floors[0]->startX, floors[0]->startY, TILE_STAIRS_DOWN);  // @ на D
    player->x = floors[0]->heroX;                                  // координата X
    player->y = floors[0]->heroY;                                  // координата Y
    player->shield_used_this_floor = false;                        // сброс щита

    string last_event = "Вы вошли в башню.";                       // стартовое событие
    int resources_gathered = 0, monsters_killed = 0;               // счётчики для отчёта
    bool faint = false, gameEnded = false;                         // флаги обморока/выхода

    cout << "\n=== ПРИКЛЮЧЕНИЕ НАЧАЛОСЬ ===\n";                    // шапка
    cout << "W/A/S/D — шаг или взаимодействие (2 стамины).\n";     // подсказка
    cout << "U — подъём, Q на D — выход/спуск.\n";                 // подсказка
    cout << "Нажмите Enter...";                                    // пауза
    std::string dummy; std::getline(std::cin, dummy);              // ждём Enter

    while (!faint && !gameEnded) {                                 // главный цикл
        Map* cur = floors[currentFloor - 1];                       // текущий этаж
        renderFrame(player, cur, currentFloor, day, hour, last_event);  // RENDER

        char cmd = readAdventureInput();                           // INPUT
        if (cmd == '\0') continue;                                 // мусор - к вводу

        if (cmd == 'Q') {                                          // UPDATE: Q
            if (cur->under_hero == TILE_STAIRS_DOWN) {             // стоим на D
                if (currentFloor == 1) {                           // 1 этаж - выход
                    cout << "\nВозвращаемся на ферму...\n";        // сообщение
                    gameEnded = true;                              // флаг выхода
                } else {                                           // этаж > 1 - спуск
                    faint = handleFloorTransition(player, floors, currentFloor,
                                                  day, hour, false);  // спуск
                }
            } else {                                               // не на D
                last_event = "Q работает только на D.";            // сообщение
            }
            continue;                                              // к началу цикла
        }

        int dx = 0, dy = 0;                                        // сдвиг по X и Y
        switch (cmd) {                                             // направление
            case 'W': dy = -1; break;                              // вверх
            case 'S': dy =  1; break;                              // вниз
            case 'A': dx = -1; break;                              // влево
            case 'D': dx =  1; break;                              // вправо
        }

        int nx = cur->heroX + dx;                                  // целевая X
        int ny = cur->heroY + dy;                                  // целевая Y

        Entity* e = findEntityAt(cur->entities, cur->entity_count, nx, ny);  // сущность на клетке
        if (e && e->is_alive) {                                    // живая сущность
            if (e->type == ENT_MONSTER) {                          // монстр
                if (player->stamina < INTERACT_STAMINA_COST) {     // мало стамины
                    last_event = "Слишком устал. Нужен отдых.";    // сообщение
                    continue;                                      // пропуск хода
                }
                if (battleLoop(player, cur, e, currentFloor,       // бой
                               monsters_killed, last_event)) {
                    faint = true;                                  // проиграли
                    break;                                         // выход из цикла
                }
            } else {                                               // ресурс/аптечка 
                interactResourceOrHeal(player, cur, e, last_event, resources_gathered);  // взаимодействие (обычно F но тут только Press F мне, мне больно писать это)
            }
            if (player->stamina <= 0) {                            // стамина кончилась
                last_event = "Стамина на нуле.";                    // сообщение
                faint = true;                                      // обморок
                break;                                             // выход
            }
            continue;                                              // к началу цикла
        }

        if (moveHero(*cur, dx, dy)) {                              // шаг на пустую
            int cost = STEP_STAMINA_COST;                          // базовая цена = 1 
            if (player->has_relic && player->active_relic.effect == RELIC_GREED_RING)
                cost *= 2;                                         // Кольцо - *2
            player->stamina -= cost;                               // тратим (за деньги да!)
            if (player->has_relic && player->active_relic.effect == RELIC_TROLL_STONE) {
                if (player->hp < player->max_hp) player->hp++;     // Камень - +1 HP
            }
            player->x = cur->heroX;                                // синхронизируем X
            player->y = cur->heroY;                                // синхронизируем Y
            last_event = "Шаг.";                                   // сообщение

            if (player->stamina <= 0) {                            // стамина кончилась
                last_event = "Стамина на нуле.";                    // сообщение
                faint = true;                                      // обморок
                break;                                             // выход
            }
            if (cur->under_hero == TILE_STAIRS_UP) {               // наступил на U
                if (currentFloor >= MAX_TOWER_FLOORS)              // последний этаж
                    last_event = "Максимальная высота башни.";     // сообщение
                else                                               // иначе подъём, вставай на работу пора
                    faint = handleFloorTransition(player, floors, currentFloor,
                                                  day, hour, true);
            }
        }
    }

    if (faint) {                                                   // обморок
        cout << "\n!!! Обморок !!!\n";                             // сообщение
        cout << "Спасатели доставили домой. −50% золота.\n";       // сообщение
        player->gold /= 2;                                         // -50% золота...последствия...
        cout << "Осталось золота: " << player->gold << "\n";       // остаток
    } else {                                                       // штатный выход
        cout << "\nВы вернулись домой. Золото при вас.\n";         // сообщение
    }

    appendAdventureReport(day, hour, currentFloor, resources_gathered, monsters_killed);  // отчёт в diary.txt

    for (int i = 0; i < MAX_TOWER_FLOORS; i++)                     // по всем этажам
        if (floors[i]) destroyMap(floors[i]);                      // освободить

    cout << "\nНажмите Enter для возврата в меню...";              // пауза
    std::string wait; std::getline(std::cin, wait);                // ждём Enter
}