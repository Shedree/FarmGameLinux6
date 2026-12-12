#include "entity.h"             // свой заголовок (структура Entity, enum, объявления функций)
#include <cstdlib>              // malloc, free, rand
#include <cstring>              // std::strncpy (копирование имени монстра)
#include <iostream>             // std::cout, родной

// ---- Случайное имя монстра, ооо да) ----
static const char* randomMonsterName() {
    static const char* names[] = {          // статический массив имён (создаётся один раз)
        "Тень бздны",                        // мое любимое
        "Пожиратель душа",
        "Шепотунский ужас",
        "Кровавый клыкун",                   // извините, я не смог удержаться
        "Ползучий полумрак",
        "Древний-предревний ужас",
        "Слепой, глухой и кривой охотник",
        "Ненасытный чорт"
    };
    return names[rand() % 8];                // случайное из 8 имён
}

// ---- Скалирование характеристик по глубине этажа (типо чем выше тем сильнее, обычно я не знаю такие умные слова но тут знаю) ----
static int monsterHp(int depth)     { return MONSTER_BASE_HP + (depth - 1) * MONSTER_SCALING_HP; }         // HP монстра растет с этажом
static int monsterAttack(int depth) { return MONSTER_BASE_ATTACK + (depth - 1) * MONSTER_SCALING_ATTACK; }  // атака монстра растет
static int monsterDefense(int depth){ return MONSTER_BASE_DEFENSE + (depth - 1) * MONSTER_SCALING_DEFENSE; }  // защита монстра растет
static int treeHp(int depth)        { return TREE_BASE_HP + (depth - 1) * RESOURCE_SCALING_HP; }            // прочность дерева растет
static int rockHp(int depth)        { return ROCK_BASE_HP + (depth - 1) * RESOURCE_SCALING_HP; }            // прочность камня...Верно! растет

// ---- Генерация массива сущностей на этаже ----
Entity* generateEntities(char** cells, int width, int height,
                         int floor_depth, int* out_count) {
    *out_count = 0;                                          // по умолчанию - 0 сущностей
    const int max_count = width * height;                    // максимум = площадь карты (больше не влезет)
    Entity* arr = (Entity*)malloc(max_count * sizeof(Entity));  // выделяем массив под все возможные клетки
    if (!arr) return nullptr;                                // malloc не смог - выходим

    int count = 0;                                           // фактический счетчик сущностей
    for (int y = 1; y < height - 1; y++) {                   // идем по внутренним строкам (без периметра)
        for (int x = 1; x < width - 1; x++) {                // и по внутренним столбцам
            if (cells[y][x] != TILE_FLOOR) continue;         // если клетка не пол - пропускаем
            if (rand() % 100 >= ENTITY_DENSITY_PERCENT) continue;  // 12% шанс, что тут что-то появится

            Entity e;                                        // создаем сущность на стеке
            e.x = x;                                         // координата X
            e.y = y;                                         // координата Y
            e.is_alive = 1;                                  // живая по умолчанию
            e.attack = 0;                                    // атака (0 у ресурсов)
            e.defense = 0;                                   // защита (0 у ресурсов)
            e.drop_item_id = -1;                             // что выпадет при разрушении (-1 = ничего)
            e.name[0] = '\0';                                // пустое имя по умолчанию

            const int roll = rand() % 100;                   // бросок кубика 0..99 для выбора типа
            if (roll < MONSTER_CHANCE_PERCENT) {             // 0..19 (20%) - монстр
                e.type    = ENT_MONSTER;                     // тип «монстр»
                e.symbol  = TILE_MONSTER;                    // символ 'M'
                e.max_hp  = monsterHp(floor_depth);          // HP с учетом этажа
                e.hp      = e.max_hp;                        // стартовое HP = максимум
                e.attack  = monsterAttack(floor_depth);      // атака с учетом этажа
                e.defense = monsterDefense(floor_depth);     // защита с учетом этажа
                std::strncpy(e.name, randomMonsterName(), 63);  // случайное имя
                e.name[63] = '\0';                           // гарантированный нуль-терминатор, типо что бы закончить строку, иначе коду пи
            } else if (roll < MONSTER_CHANCE_PERCENT + HEAL_CHANCE_PERCENT) {  // 20..29 (10%) - аптечка
                e.type   = ENT_HEAL;                         // тип «аптечка»
                e.symbol = TILE_HEAL;                        // символ '+'
                e.max_hp = e.hp = 0;                         // HP не нужно (одноразовая)
            } else if (roll < MONSTER_CHANCE_PERCENT + HEAL_CHANCE_PERCENT + 50) {  // 30..79 (50%) - дерево
                e.type   = ENT_TREE;                         // тип «дерево»
                e.symbol = TILE_TREE;                        // символ 'T'
                e.max_hp = treeHp(floor_depth);              // прочность с учетом этажа
                e.hp     = e.max_hp;                         // стартовая = максимум
                e.drop_item_id = ID_wood;                    // при разрушении выпадет «Дерево»
            } else {                                         // 80..99 (20%) - камень
                e.type   = ENT_ROCK;                         // тип «камень»
                e.symbol = TILE_ROCK;                        // символ 'R'
                e.max_hp = rockHp(floor_depth);              // прочность с учетом этажа
                e.hp     = e.max_hp;                         // стартовая = максимум
                e.drop_item_id = ID_stone;                   // при разрушении выпадет «Камень»
            }

            arr[count++] = e;                                // кладем сущность в массив
            cells[y][x] = e.symbol;                          // и рисуем ее символ на карте
        }
    }

    *out_count = count;                                      // сообщаем вызывающему, сколько получилось
    return arr;                                              // возвращаем массив
}

// ---- Освобождение массива сущностей, Добби свободен! ----
void freeEntities(Entity* entities) {
    if (!entities) return;                                   // nullptr - нечего освобождать
    std::cout << "Память массива сущностей по адресу "        // печатаем адрес для отладки (требование задания)
              << (void*)entities << " освобождена\n";
    free(entities);                                          // вернуть память в кучу
}

// ---- Поиск живой сущности на клетке (x, y) ----
Entity* findEntityAt(Entity* entities, int count, int x, int y) {
    if (!entities) return nullptr;                           // массива нет - выходим
    for (int i = 0; i < count; i++)                          // пробегаем по всем сущностям
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y)  // живая и на этой клетке?
            return &entities[i];                             // вернуть указатель на нее
    return nullptr;                                          // не нашли
}