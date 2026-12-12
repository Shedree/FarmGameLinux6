#pragma once

constexpr int MAX_ITEMS       = 10;
constexpr int INVENTORY_SIZE  = 10;
constexpr int HOURS_IN_DAY    = 24;
constexpr int MAX_NAME_LEN    = 64;
constexpr int FARMER_NAME_LEN = 64;
constexpr int MAX_WORK_HOURS  = 8;
constexpr int INPUT_FLUSH_LIMIT = 10000;

constexpr int ID_nothing = 0;
constexpr int ID_wood    = 1;
constexpr int ID_stone   = 2;
constexpr int ID_seed    = 3;
constexpr int ID_iron    = 4;
constexpr int ID_bread   = 5;
constexpr int ID_gold    = 6;
constexpr int ID_diamond = 7;
constexpr int ID_coal    = 8;
constexpr int ID_torch   = 9;

constexpr int MAP_MIN_SIZE         = 5;
constexpr int MAP_MAX_SIZE         = 30;
constexpr int OBSTACLE_PERCENT_MIN = 15;
constexpr int OBSTACLE_PERCENT_MAX = 30;
constexpr int MAX_GENERATION_TRIES = 1000;

constexpr char TILE_WALL      = '#';
constexpr char TILE_FLOOR     = '.';
constexpr char TILE_TREE      = 'T';
constexpr char TILE_ROCK      = 'R';
constexpr char TILE_HERO      = '@';
constexpr char TILE_HEAL      = '+';
constexpr char TILE_MONSTER   = 'M';

constexpr char TILE_WIND_UP    = '^';
constexpr char TILE_WIND_DOWN  = 'v';
constexpr char TILE_WIND_LEFT  = '<';
constexpr char TILE_WIND_RIGHT = '>';
constexpr int  WIND_PUSH_DIST  = 3;
constexpr int  WIND_PERCENT    = 10;

constexpr char TILE_STAIRS_UP   = 'U';
constexpr char TILE_STAIRS_DOWN = 'D';
constexpr int  MAX_TOWER_FLOORS = 10;

constexpr int MENU_ITEMS_COUNT = 10;

constexpr int PLAYER_START_HP      = 100;
constexpr int PLAYER_START_STAMINA = 50;
constexpr int PLAYER_START_GOLD    = 0;
constexpr int PLAYER_START_ATTACK  = 5;
constexpr int PLAYER_START_DEFENSE = 2;

constexpr int RELIC_FIND_CHANCE_PERCENT = 20;
constexpr int RELIC_SELL_PRICE          = 25;
constexpr int RELIC_NAME_LEN            = 64;
constexpr int RELIC_DESC_LEN            = 128;

constexpr int GOLD_PER_FLOOR_BASE = 10;
constexpr int FLOOR_STAMINA_COST  = 5;
constexpr int STEP_STAMINA_COST   = 1;
constexpr int INTERACT_STAMINA_COST = 2;
constexpr int HOUR_NIGHT_START    = 2;
constexpr int REST_START_HOUR     = 8;

// ---- Сущности (ЛР6) ----
constexpr int ENTITY_DENSITY_PERCENT = 12;
constexpr int MONSTER_CHANCE_PERCENT = 20;
constexpr int HEAL_CHANCE_PERCENT    = 10;

constexpr int TREE_BASE_HP        = 10;
constexpr int ROCK_BASE_HP        = 15;
constexpr int RESOURCE_SCALING_HP = 3;

constexpr int MONSTER_BASE_HP      = 20;
constexpr int MONSTER_BASE_ATTACK  = 4;
constexpr int MONSTER_BASE_DEFENSE = 1;
constexpr int MONSTER_SCALING_HP      = 6;
constexpr int MONSTER_SCALING_ATTACK  = 2;
constexpr int MONSTER_SCALING_DEFENSE = 1;
constexpr int MONSTER_GOLD_BASE    = 15;

constexpr int HEAL_HP_AMOUNT      = 20;
constexpr int HEAL_STAMINA_AMOUNT = 10;

constexpr int SHIELD_HP_THRESHOLD_PERCENT = 50;

// ---- Уровни и опыт ----
constexpr int LEVEL_EXP_BASE         = 20;   // level * 20 — нужно на следующий
constexpr int LEVEL_ATTACK_BONUS     = 1;
constexpr int LEVEL_HP_BONUS         = 5;
constexpr int LEVEL_STAMINA_BONUS    = 10;
constexpr int EXP_PER_RESOURCE       = 5;
constexpr int EXP_PER_MONSTER        = 15;