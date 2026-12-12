#pragma once
#include "constants.h"

enum RelicEffect {
    RELIC_NONE = 0,
    RELIC_GREED_RING,
    RELIC_SPEED_BOOTS,
    RELIC_TROLL_STONE,
    RELIC_EFFECT_COUNT
};

struct Relic {
    int  effect;
    char name[RELIC_NAME_LEN];
    char description[RELIC_DESC_LEN];
};

struct Player {
    char  name[FARMER_NAME_LEN + 1];
    int   level;
    int   exp;
    int   exp_to_next;
    int   hp;
    int   max_hp;
    int   stamina;
    int   max_stamina;
    int   gold;
    int   attack;
    int   defense;
    int   x, y;
    int   inventory[INVENTORY_SIZE];
    Relic active_relic;
    bool  has_relic;
    bool  shield_used_this_floor;
};

Player*     createPlayer();
void        destroyPlayer(Player* p);
void        printPlayerCard(const Player* p, int day, int hour);

bool        gainExp(Player* p, int amount);   // true, если повысился уровень

Relic       makeRandomRelic();
const char* getRelicName(int effect);
const char* getRelicDescription(int effect);