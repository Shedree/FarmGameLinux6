#include "adventure.h"
#include "map.h"
#include "entity.h"
#include "console.h"
#include "constants.h"
#include "player.h"
#include "game_time.h"
#include "diary.h"
#include "items.h"
#include <iostream>
#include <string>
#include <cctype>
#include <cstdlib>
#include <ctime>

using std::cout;
using std::string;

// ---- Фразы (дарк-фэнтези, короткие, вариативные) ----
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

static const char* monsterSlainPhrase() {
    static const char* p[] = {
        "Тварь мертва. Тьма отступила.",
        "Последний вздох. Тварь повержена.",
        "Тишина. Труп у твоих ног.",
        "Тьма отпустила."
    };
    return p[rand() % 4];
}

static const char* shieldPhrase() {
    static const char* p[] = {
        "Щит пробудился. Удар погашен.",
        "Невидимый барьер гасит удар.",
        "Что-то хранит тебя. Удар — в никуда.",
        "Странная уверенность. Удар погашен."
    };
    return p[rand() % 4];
}

// ---- Утилиты ----
static bool isNightTime(int hour) {
    return hour >= HOUR_NIGHT_START && hour < REST_START_HOUR;
}

static void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static int calcDamage(int attack, int defense) {
    int dmg = attack - defense / 2;
    return dmg < 1 ? 1 : dmg;
}

static int emptySlot(const Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++)
        if (p->inventory[i] == ID_nothing) return i;
    return -1;
}

// ---- Ввод ----
static char readAdventureInput() {
    cout << "Действие (W/A/S/D, Q на D): ";
    std::string line;
    if (!std::getline(std::cin, line)) return 'Q';
    if (line.empty()) return '\0';
    char c = (char)std::toupper((unsigned char)line[0]);
    if (c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'Q') return c;
    return '\0';
}

// ---- Рендер ----
static void renderFrame(Player* p, Map* m, int floor, int day, int hour,
                        const string& event) {
    clearScreen();
    cout << "\n=== БАШНЯ | День " << day << " | " << formatClock(hour) << " ===\n";
    cout << "--- HP: " << p->hp << "/" << p->max_hp
         << " | Стамина: " << p->stamina << "/" << p->max_stamina
         << " | Атака: " << p->attack << " | Защита: " << p->defense
         << " | Золото: " << p->gold
         << " | Этаж: " << floor << "/" << MAX_TOWER_FLOORS << " ---\n";
    if (p->has_relic)
        cout << "Реликвия: " << p->active_relic.name
             << " (" << p->active_relic.description << ")\n";
    printMap(*m);
    cout << "[Последнее событие]: " << event << "\n";
    cout << "[Время: " << formatClock(hour) << "] ";
}

// ---- Взаимодействие ----
static bool interactWithEntity(Player* player, Map* map, Entity* e,
                               int floor_depth, string& event,
                               int& resources_gathered, int& monsters_killed) {
    // общий расход стамины на действие
    player->stamina -= INTERACT_STAMINA_COST;

    if (e->type == ENT_TREE || e->type == ENT_ROCK) {
        int dmg = calcDamage(player->attack, 0);
        e->hp -= dmg;
        if (e->hp <= 0) {
            e->is_alive = 0;
            map->cells[e->y][e->x] = TILE_FLOOR;
            int slot = emptySlot(player);
            if (slot >= 0) {
                player->inventory[slot] = e->drop_item_id;
                event = "Добыто: " + string(getItemName(e->drop_item_id)) + "!";
                resources_gathered++;
            } else {
                event = "Рюкзак полон! Ресурс потерян.";
            }
        } else {
            event = "Удар (" + std::to_string(dmg) + "). Осталось "
                  + std::to_string(e->hp) + " HP.";
        }
        return false;
    }

    if (e->type == ENT_HEAL) {
        int healed_hp = HEAL_HP_AMOUNT;
        if (player->hp + healed_hp > player->max_hp)
            healed_hp = player->max_hp - player->hp;
        player->hp += healed_hp;
        int healed_st = HEAL_STAMINA_AMOUNT;
        if (player->stamina + healed_st > player->max_stamina)
            healed_st = player->max_stamina - player->stamina;
        player->stamina += healed_st;

        e->is_alive = 0;
        // герой шагает на клетку аптечки
        map->cells[map->heroY][map->heroX] = map->under_hero;
        map->heroX = e->x;
        map->heroY = e->y;
        map->cells[e->y][e->x] = TILE_HERO;
        map->under_hero = TILE_FLOOR;

        event = "Исцеление. +" + std::to_string(healed_hp) + " HP, +"
              + std::to_string(healed_st) + " стамины.";
        return false;
    }

    if (e->type == ENT_MONSTER) {
        event = monsterEncounterPhrase();
        while (e->hp > 0 && player->hp > 0) {
            // удар героя
            int dmg = calcDamage(player->attack, e->defense);
            e->hp -= dmg;
            if (e->hp <= 0) break;

            // удар монстра
            int mdmg = calcDamage(e->attack, player->defense);
            if (player->hp < player->max_hp * SHIELD_HP_THRESHOLD_PERCENT / 100
                && !player->shield_used_this_floor) {
                player->shield_used_this_floor = true;
                mdmg = 0;
                event += " " + string(shieldPhrase());
            }
            player->hp -= mdmg;
            if (player->hp <= 0) {
                event += " Тьма поглощает тебя.";
                return true;   // faint
            }
        }
        if (e->hp <= 0) {
            e->is_alive = 0;
            map->cells[e->y][e->x] = TILE_FLOOR;
            int gold = MONSTER_GOLD_BASE * floor_depth;
            player->gold += gold;
            monsters_killed++;
            event = monsterSlainPhrase();
            event += " +" + std::to_string(gold) + " золота.";
        }
        return false;
    }

    return false;
}

// ---- Переход этажа ----
static void parkHero(Map* m) {
    if (!m || !m->cells) return;
    if (isInside(*m, m->heroX, m->heroY) &&
        m->cells[m->heroY][m->heroX] == TILE_HERO) {
        m->cells[m->heroY][m->heroX] = m->under_hero;
    }
}

static bool findTile(const Map& m, char tile, int& outX, int& outY) {
    for (int y = 0; y < m.height; y++)
        for (int x = 0; x < m.width; x++)
            if (m.cells[y][x] == tile) { outX = x; outY = y; return true; }
    return false;
}

static void placeOnStair(Map* m, int sx, int sy, char type) {
    m->cells[sy][sx] = TILE_HERO;
    m->heroX = sx;
    m->heroY = sy;
    m->under_hero = type;
}

static int floorGold(const Player* p, int floor) {
    int g = GOLD_PER_FLOOR_BASE * floor;
    if (p->has_relic && p->active_relic.effect == RELIC_GREED_RING) g *= 2;
    return g;
}

static int floorCost(const Player* p) {
    if (p->has_relic && p->active_relic.effect == RELIC_SPEED_BOOTS) return 1;
    return FLOOR_STAMINA_COST;
}

static void offerRelic(Player* p) {
    if (rand() % 100 >= RELIC_FIND_CHANCE_PERCENT) return;
    Relic r = makeRandomRelic();
    cout << "\n=== Найдена реликвия: " << r.name << " ===\n";
    cout << r.description << "\n";
    if (p->has_relic) cout << "Текущая: " << p->active_relic.name << "\n";
    int choice = readInt(1, 2,
        "1 - надеть (текущая пропадёт), 2 - продать за 25 золота: ");
    if (choice == 1) {
        p->active_relic = r;
        p->has_relic = true;
        cout << "Вы надели: " << r.name << "\n";
    } else {
        p->gold += RELIC_SELL_PRICE;
        cout << "Продано за " << RELIC_SELL_PRICE << " золота.\n";
    }
}

static bool handleFloorTransition(Player* player, Map** floors,
                                  int& currentFloor, int& day, int& hour,
                                  bool going_up) {
    int newFloor = going_up ? currentFloor + 1 : currentFloor - 1;
    bool isNewFloor = (floors[newFloor - 1] == nullptr);

    player->stamina -= floorCost(player);
    advanceTime(day, hour, 1);

    if (going_up && isNewFloor) {
        int g = floorGold(player, newFloor);
        player->gold += g;
        cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << newFloor << "/" << MAX_TOWER_FLOORS << " <<<\n";
        cout << "Награда: +" << g << " золота\n";
    } else if (going_up) {
        cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << newFloor << " (уже был — без награды) <<<\n";
    } else {
        cout << "\n<<< СПУСК НА ЭТАЖ " << newFloor << " >>>\n";
    }

    if (player->stamina <= 0) { cout << "Стамина на нуле!\n"; return true; }
    if (isNightTime(hour))   { cout << "Ночь. Пора спать.\n"; return true; }

    parkHero(floors[currentFloor - 1]);

    if (isNewFloor) {
        floors[newFloor - 1] = createMap(newFloor);
        if (!floors[newFloor - 1]) { cout << "Ошибка генерации.\n"; return true; }
    }

    Map* nxt = floors[newFloor - 1];
    if (going_up) {
        placeOnStair(nxt, nxt->startX, nxt->startY, TILE_STAIRS_DOWN);
    } else {
        int ux, uy;
        if (findTile(*nxt, TILE_STAIRS_UP, ux, uy))
            placeOnStair(nxt, ux, uy, TILE_STAIRS_UP);
        else
            placeOnStair(nxt, nxt->startX, nxt->startY, TILE_STAIRS_DOWN);
    }

    currentFloor = newFloor;
    player->x = nxt->heroX;
    player->y = nxt->heroY;
    player->shield_used_this_floor = false;   // сброс щита на новом этаже

    if (going_up && isNewFloor) offerRelic(player);
    return false;
}

// ---- Главный цикл ----
void runAdventure(Player* player, int& day, int& hour) {
    if (!player) { cout << "Сначала создайте персонажа.\n"; return; }
    if (player->stamina <= 0) { cout << "Стамина на нуле. Отдохните.\n"; return; }
    if (isNightTime(hour))    { cout << "Ночью не ходят. Ложитесь спать.\n"; return; }

    std::srand((unsigned)std::time(nullptr));

    Map* floors[MAX_TOWER_FLOORS] = {};
    int currentFloor = 1;
    floors[0] = createMap(1);
    if (!floors[0]) { cout << "Не удалось создать карту.\n"; return; }

    placeOnStair(floors[0], floors[0]->startX, floors[0]->startY, TILE_STAIRS_DOWN);
    player->x = floors[0]->heroX;
    player->y = floors[0]->heroY;
    player->shield_used_this_floor = false;

    string last_event = "Вы вошли в башню.";
    int resources_gathered = 0;
    int monsters_killed = 0;

    cout << "\n=== ПРИКЛЮЧЕНИЕ НАЧАЛОСЬ ===\n";
    cout << "W/A/S/D — шаг или взаимодействие (2 стамины).\n";
    cout << "U — подъём, Q на D — выход/спуск.\n";
    cout << "Нажмите Enter...";
    std::string dummy; std::getline(std::cin, dummy);

    bool faint = false;
    bool gameEnded = false;

    while (!faint && !gameEnded) {
        Map* cur = floors[currentFloor - 1];
        renderFrame(player, cur, currentFloor, day, hour, last_event);

        // ---- INPUT ----
        char cmd = readAdventureInput();
        if (cmd == '\0') continue;

        // ---- UPDATE ----
        if (cmd == 'Q') {
            if (cur->under_hero == TILE_STAIRS_DOWN) {
                if (currentFloor == 1) {
                    cout << "\nВозвращаемся на ферму...\n";
                    gameEnded = true;
                } else {
                    faint = handleFloorTransition(player, floors, currentFloor,
                                                  day, hour, false);
                }
            } else {
                last_event = "Q работает только на D.";
            }
            continue;
        }

        int dx = 0, dy = 0;
        switch (cmd) {
            case 'W': dy = -1; break;
            case 'S': dy =  1; break;
            case 'A': dx = -1; break;
            case 'D': dx =  1; break;
        }

        int nx = cur->heroX + dx;
        int ny = cur->heroY + dy;

        Entity* e = findEntityAt(cur->entities, cur->entity_count, nx, ny);
        if (e && e->is_alive) {
            bool faint_now = interactWithEntity(player, cur, e, currentFloor,
                                                last_event,
                                                resources_gathered, monsters_killed);
            if (faint_now) { faint = true; break; }
            if (player->stamina <= 0) {
                last_event = "Стамина на нуле.";
                faint = true;
                break;
            }
            continue;
        }

        // шаг
        bool stepped = moveHero(*cur, dx, dy);
        if (stepped) {
            int cost = STEP_STAMINA_COST;
            if (player->has_relic && player->active_relic.effect == RELIC_GREED_RING)
                cost *= 2;
            player->stamina -= cost;
            if (player->has_relic && player->active_relic.effect == RELIC_TROLL_STONE) {
                if (player->hp < player->max_hp) player->hp++;
            }
            player->x = cur->heroX;
            player->y = cur->heroY;
            last_event = "Шаг.";

            if (player->stamina <= 0) {
                last_event = "Стамина на нуле.";
                faint = true;
                break;
            }
            if (cur->under_hero == TILE_STAIRS_UP) {
                if (currentFloor >= MAX_TOWER_FLOORS) {
                    last_event = "Максимальная высота башни.";
                } else {
                    faint = handleFloorTransition(player, floors, currentFloor,
                                                  day, hour, true);
                }
            }
        }
    }

    if (faint) {
        cout << "\n!!! Обморок !!!\n";
        cout << "Спасатели доставили домой. −50% золота.\n";
        player->gold /= 2;
        cout << "Осталось золота: " << player->gold << "\n";
    } else {
        cout << "\nВы вернулись домой. Золото при вас.\n";
    }

    // отчёт в дневник
    appendAdventureReport(day, hour, currentFloor,
                          resources_gathered, monsters_killed);

    for (int i = 0; i < MAX_TOWER_FLOORS; i++)
        if (floors[i]) destroyMap(floors[i]);

    cout << "\nНажмите Enter для возврата в меню...";
    std::string wait; std::getline(std::cin, wait);
}