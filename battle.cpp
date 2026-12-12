#include "battle.h"             
#include "console.h"            
#include "constants.h"          
#include "items.h"              
#include "inventory.h"          
#include "player.h"             // подключение всех модулей
#include <iostream>             
#include <string>               
#include <cstdlib>              
#include <thread>               
#include <chrono>               

using std::cout;                // сокращение для std::cout
using std::string;              // сокращение для std::string

// ---- Формула урона ----
int calcDamage(int attack, int defense) {
    int dmg = attack - defense / 2;     // урон = атака − половина защиты
    return dmg < 1 ? 1 : dmg;           // минимум 1 урона (нельзя пробить в 0)
}

// ---- Случайная фраза при встрече с монстром ----
static const char* monsterEncounterPhrase() {
    static const char* p[] = {          // массив фраз (5 вариантов)
        "Из мрака — появляется тварь.",
        "Тварь преграждает путь.",
        "Вы слышите скрежет когтей во тьме.",
        "Холодный взгляд. Оно готово к бою.",
        "Что-то возможно живое. И по виду   голодное."
    };
    return p[rand() % 5];               // вернуть случайную из 5
}

// ---- Отрисовка боевого экрана (JRPG-стиль) ----
static void renderBattleScreen(Player* p, Entity* e, const string& lastMsg) {
    clearScreen();                                                  
    cout << "\n";                                                   
    cout << "============================================\n";       
    cout << "                  БОЙ\n";                              
    cout << "============================================\n";       
    cout << "  " << e->name << "\n";                                
    cout << "  --- Порождение тьмы ---\n\n";                       
    cout << "               ψ(｀∇´)ψ\n\n";                          // ну тут короче типо Худ боя
    cout << "  HP монстра: " << e->hp << "/" << e->max_hp << "\n"; // и монстр был взят из интернета
    cout << "============================================\n";      // я не умею делать подобное
    cout << "  [1] Атака\n";                                       // ψ(｀∇´)ψ зато он кайфовый
    cout << "  [2] Бегство (75%)\n";                                
    cout << "============================================\n";       
    cout << "  Ур." << p->level << " (" << p->exp << "/" << p->exp_to_next << ")"  
         << " | HP: " << p->hp << "/" << p->max_hp                
         << " | Стамина: " << p->stamina << "/" << p->max_stamina << "\n";  
    cout << "============================================\n";       
    if (!lastMsg.empty()) cout << "  > " << lastMsg << "\n";        
    cout << "\n  Действие: ";                                       
}

// ---- Экран победы (висит 3 секунды) ---- потому что слишком много энтера! хватит это терпеть!
static void renderVictoryScreen(Entity* e, int goldGained, int expGained,
                                bool leveled, int newLevel, const string& dropName) {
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
    cout << "  Опыт: +" << expGained << "\n";                       
    if (!dropName.empty()) cout << "  Трофей: " << dropName << "\n";  
    if (leveled) {                                                  
        cout << "\n  *** УРОВЕНЬ ПОВЫШЕН ДО " << newLevel << " ***\n";  
        cout << "  Атака +" << LEVEL_ATTACK_BONUS                   
             << " | HP +" << LEVEL_HP_BONUS                         
             << " | Стамина +" << LEVEL_STAMINA_BONUS << "\n";      
    }
    cout << "============================================\n";       
    cout << "\n  Возврат к карте...\n";                             
}

// ---- Экран бегства (висит 2 секунды) ---- а уже было почему без энтера, смотрите выше!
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

// ---- Магический щит (вариант 8) ---- не спрашивайте откуда, меня попросили я сделал
static bool applyShield(Player* p, int& damage, string& msg) {
    if (p->hp < p->max_hp * SHIELD_HP_THRESHOLD_PERCENT / 100   // HP ниже 50% от максимума?
        && !p->shield_used_this_floor) {                        // и щит ещё не тратил на этом этаже?
        p->shield_used_this_floor = true;                       // отметить, что щит потрачен
        damage = 0;                                             // обнулить урон
        msg = "Щит пробудился, как и ваша надежда на выживание";                   // сообщение
        return true;                                            // сигнал «щит сработал»
    }
    return false;                                               // щит не сработал
}

// ---- Главный цикл боя. true = герой пал (faint), false = победа/бегство ---- и ваще не японское рпг, мм, не-а
bool battleLoop(Player* player, Map* map, Entity* e, int floor_depth,
                int& monsters_killed, string& event) {
    string lastMsg = monsterEncounterPhrase();                  // стартовое сообщение — фраза встречи

    while (true) {                                              // бесконечный цикл до победы/бегства/смерти
        renderBattleScreen(player, e, lastMsg);                 // нарисовать кадр

        std::string line;                                       // буфер ввода
        if (!std::getline(std::cin, line)) return false;        // EOF — выйти как «победа» (не обморок)
        if (line.empty()) continue;                             // пусто — снова к вводу
        const int choice = line[0] - '0';                       // первый символ → цифра (0..9)

        if (choice == 1) {                                      // ---- АТАКА ----
            if (player->stamina < INTERACT_STAMINA_COST) {      // мало стамины
                lastMsg = "Слишком устал. Нужен отдых.";        // сообщение
                continue;                                       // пропустить ход
            }
            player->stamina -= INTERACT_STAMINA_COST;           // −2 стамины за удар, стамина не бесплатна

            int dmg = calcDamage(player->attack, e->defense);   // урон героя по монстру, туда его
            e->hp -= dmg;                                       // вычесть HP монстра

            if (e->hp <= 0) {                                   // ---- МОНСТР УМЕР ----
                e->is_alive = 0;                                // пометить мёртвым (всмысле показать что мертв!)
                map->cells[e->y][e->x] = TILE_FLOOR;            // на карте — пол
                int gold = MONSTER_GOLD_BASE * floor_depth;     // золото = база × этаж
                player->gold += gold;                           // начислить
                monsters_killed++;                              // +1 к счётчику для дневника

                const int expGained = EXP_PER_MONSTER;          // сколько опыта за монстра
                const bool leveled = gainExp(player, expGained);  // начислить опыт, проверить левелап

                string dropName;                                // название трофея (пусто = нет)
                if (rand() % 100 < 30) {                        // 30% шанс трофея (не голова монстра)
                    int slot = emptySlot(player);               // свободный слот
                    if (slot >= 0) {                            // есть куда положить
                        int dropId = (rand() % 2 == 0) ? ID_diamond : ID_gold;  // 50/50 алмазы/золото
                        player->inventory[slot] = dropId;       // положить в рюкзак
                        dropName = getItemName(dropId);         // запомнить название для экрана
                    }
                }

                renderVictoryScreen(e, gold, expGained, leveled, player->level, dropName);  // экран победы
                std::this_thread::sleep_for(std::chrono::seconds(3));  // пауза 3 сек, что бы не втыкал
                return false;                                   // победа (не обморок, радуйся)
            }

            int mdmg = calcDamage(e->attack, player->defense);  // контратака монстра
            string shieldMsg;                                   // текст про щит
            if (applyShield(player, mdmg, shieldMsg))           // щит сработал?)
                lastMsg = "Удар (" + std::to_string(dmg) + "). " + shieldMsg;  // сообщение с щитом, будь доволен
            else {                                              // щита нет — обычный урон
                player->hp -= mdmg;                             // вычесть HP героя, неприятно
                lastMsg = "Удар (" + std::to_string(dmg)        // сообщение: урон героя, приятно
                        + "). Ответ: -" + std::to_string(mdmg) + " HP.";  // + ответ монстра
            }

            if (player->hp <= 0) {                              // герой умер, крест не дали су...
                lastMsg = "Тьма поглощает тебя.";               // сообщение не тентакли, скажи спасибо игрок
                return true;                                    // обморок...да, героя точно доставили в целостности и сохранности
            }
        }
        else if (choice == 2) {                                 // ---- БЕГСТВО ----
            if (rand() % 100 < 75) {                            // 75% шанс успеха, ЭТО ГЭМБЛ
                renderFleeScreen(player);                       // экран бегства, радуйся
                std::this_thread::sleep_for(std::chrono::seconds(2));  // пауза 2 сек, помним)
                event = "Бегство удалось.";                     // сообщение в «последнее событие» карты
                return false;                                   // выйти из боя (не обморок, приятно)
            }
            int mdmg = calcDamage(e->attack, player->defense);  // провал — монстр бьёт
            string shieldMsg;                                   // текст про щит
            if (applyShield(player, mdmg, shieldMsg))           // щит сработал?
                lastMsg = "Бегство не удалось! " + shieldMsg;   // сообщение
            else {                                              // обычный урон
                player->hp -= mdmg;                             // вычесть HP
                lastMsg = "Бегство не удалось! Ответ: -"        // сообщение (on board, pictureboard by linkin park, да это моя любимая группа, а у кого еще будут такие комментарии? не думаю что они сильно мешают и что возможно за это мне снизят балл, но если снизят, я бы хотел узнать до этого и убрать этот коммент, баллы дороже пасхалки на группу...)
                        + std::to_string(mdmg) + " HP.";
            }
            if (player->hp <= 0) {                              // герой умер, жалко
                lastMsg = "Тьма поглощает тебя.";               // сообщение
                return true;                                    // обморок
            }
        }
        else {                                                  // ---- НЕВЕРНЫЙ ВВОД ----
            lastMsg = "Неверный ввод. [1] Атака, [2] Бегство.";  // подсказка...там всего 2 варианта...как?..
        }
    }
}