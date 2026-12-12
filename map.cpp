#include "map.h"
#include "entity.h"
#include "constants.h"
#include <cstdlib>
#include <iostream>
#include <vector>
#include <queue>
#include <utility>

static bool allocateCells(Map* m, int w, int h) {
    m->cells = (char**)malloc(h * sizeof(char*));
    if (!m->cells) return false;
    for (int i = 0; i < h; i++) {
        m->cells[i] = (char*)malloc(w * sizeof(char));
        if (!m->cells[i]) {
            for (int k = 0; k < i; k++) free(m->cells[k]);
            free(m->cells);
            m->cells = nullptr;
            return false;
        }
    }
    m->width = w;
    m->height = h;
    return true;
}

bool isInside(const Map& m, int x, int y) {
    return x >= 0 && x < m.width && y >= 0 && y < m.height;
}

// T и R больше не стены — они сущности. Стены только '#'.
bool isWalkable(const Map& m, int x, int y) {
    if (!isInside(m, x, y)) return false;
    return m.cells[y][x] != TILE_WALL;
}

bool findFreeCell(const Map& m, int& outX, int& outY) {
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) {
        int x = rand() % m.width;
        int y = rand() % m.height;
        if (m.cells[y][x] == TILE_FLOOR) { outX = x; outY = y; return true; }
    }
    for (int y = 1; y < m.height - 1; y++)
        for (int x = 1; x < m.width - 1; x++)
            if (m.cells[y][x] == TILE_FLOOR) { outX = x; outY = y; return true; }
    return false;
}

static std::vector<std::pair<int,int>> reachableFrom(const Map& m, int sx, int sy) {
    std::vector<std::pair<int,int>> out;
    std::vector<std::vector<bool>> visited(m.height, std::vector<bool>(m.width, false));
    std::queue<std::pair<int,int>> q;
    q.push({sx, sy});
    visited[sy][sx] = true;
    static const int dx[] = { 0, 0, -1, 1 };
    static const int dy[] = { -1, 1, 0, 0 };
    while (!q.empty()) {
        auto [cx, cy] = q.front(); q.pop();
        out.push_back({cx, cy});
        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < 0 || nx >= m.width || ny < 0 || ny >= m.height) continue;
            if (visited[ny][nx]) continue;
            if (m.cells[ny][nx] == TILE_WALL) continue;
            visited[ny][nx] = true;
            q.push({nx, ny});
        }
    }
    return out;
}

static bool generateContents(Map* m) {
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) {
        // периметр + пол
        for (int y = 0; y < m->height; y++) {
            for (int x = 0; x < m->width; x++) {
                if (x == 0 || y == 0 || x == m->width - 1 || y == m->height - 1)
                    m->cells[y][x] = TILE_WALL;
                else
                    m->cells[y][x] = TILE_FLOOR;
            }
        }

        // ветер
        for (int y = 1; y < m->height - 1; y++) {
            for (int x = 1; x < m->width - 1; x++) {
                if (m->cells[y][x] != TILE_FLOOR) continue;
                if (rand() % 100 >= WIND_PERCENT) continue;
                switch (rand() % 4) {
                    case 0: m->cells[y][x] = TILE_WIND_UP;    break;
                    case 1: m->cells[y][x] = TILE_WIND_DOWN;  break;
                    case 2: m->cells[y][x] = TILE_WIND_LEFT;  break;
                    case 3: m->cells[y][x] = TILE_WIND_RIGHT; break;
                }
            }
        }

        // D
        int hx, hy;
        if (!findFreeCell(*m, hx, hy)) continue;
        m->cells[hy][hx] = TILE_STAIRS_DOWN;
        m->startX = hx;
        m->startY = hy;
        m->heroX  = hx;
        m->heroY  = hy;
        m->under_hero = TILE_STAIRS_DOWN;

        // U — только в достижимой от D клетке
        auto reach = reachableFrom(*m, hx, hy);
        if (reach.size() < 3) continue;

        std::vector<std::pair<int,int>> candidates;
        for (auto& p : reach) {
            if (p.first == hx && p.second == hy) continue;
            if (m->cells[p.second][p.first] == TILE_FLOOR)
                candidates.push_back(p);
        }
        if (candidates.empty()) {
            for (auto& p : reach) {
                if (p.first == hx && p.second == hy) continue;
                candidates.push_back(p);
            }
        }
        if (candidates.empty()) continue;

        auto u = candidates[rand() % candidates.size()];
        m->cells[u.second][u.first] = TILE_STAIRS_UP;
        return true;
    }
    return false;
}

Map* createMap(int floor_num) {
    Map* m = (Map*)malloc(sizeof(Map));
    if (!m) return nullptr;
    m->cells = nullptr;
    m->width = 0;
    m->height = 0;
    m->heroX = 0;
    m->heroY = 0;
    m->under_hero = TILE_FLOOR;
    m->floor = floor_num;
    m->startX = -1;
    m->startY = -1;
    m->entities = nullptr;
    m->entity_count = 0;

    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);

    if (!allocateCells(m, w, h)) { free(m); return nullptr; }
    if (!generateContents(m)) {
        for (int i = 0; i < m->height; i++) free(m->cells[i]);
        free(m->cells);
        free(m);
        return nullptr;
    }

    // сущности поверх карты (T/R/+ /M)
    m->entities = generateEntities(m->cells, m->width, m->height,
                                   floor_num, &m->entity_count);
    return m;
}

void destroyMap(Map* m) {
    if (!m) return;
    if (m->entities) freeEntities(m->entities);
    if (m->cells) {
        for (int i = 0; i < m->height; i++) free(m->cells[i]);
        free(m->cells);
    }
    std::cout << "Память структуры по адресу " << (void*)m << " освобождена\n";
    free(m);
}

void printMap(const Map& m) {
    if (!m.cells) { std::cout << "Карта пуста.\n"; return; }
    std::cout << "\n   ";
    for (int x = 0; x < m.width; x++)
        std::cout << (x < 10 ? x : x % 10) << " ";
    std::cout << "\n";
    for (int y = 0; y < m.height; y++) {
        if (y < 10) std::cout << y << "  ";
        else        std::cout << y << " ";
        for (int x = 0; x < m.width; x++)
            std::cout << m.cells[y][x] << " ";
        std::cout << "\n";
    }
}

static char stepHero(Map& m, int dx, int dy) {
    int nx = m.heroX + dx;
    int ny = m.heroY + dy;
    if (!isWalkable(m, nx, ny)) return '\0';
    char target = m.cells[ny][nx];
    m.cells[m.heroY][m.heroX] = m.under_hero;
    m.heroX = nx;
    m.heroY = ny;
    m.cells[ny][nx] = TILE_HERO;
    m.under_hero = target;
    return target;
}

static void applyWind(Map& m, char wind) {
    int dx = 0, dy = 0;
    int safety = 100;
    while (safety-- > 0) {
        dx = dy = 0;
        switch (wind) {
            case TILE_WIND_UP:    dy = -1; break;
            case TILE_WIND_DOWN:  dy =  1; break;
            case TILE_WIND_LEFT:  dx = -1; break;
            case TILE_WIND_RIGHT: dx =  1; break;
            default: return;
        }
        m.under_hero = TILE_FLOOR;
        for (int i = 0; i < WIND_PUSH_DIST; i++) {
            int nx = m.heroX + dx;
            int ny = m.heroY + dy;
            if (!isWalkable(m, nx, ny)) {
                std::cout << "Ветер ударяет в препятствие.\n";
                return;
            }
            char nextUnder = m.cells[ny][nx];
            m.cells[m.heroY][m.heroX] = m.under_hero;
            m.heroX = nx;
            m.heroY = ny;
            m.cells[ny][nx] = TILE_HERO;
            m.under_hero = nextUnder;
        }
        if (m.under_hero == TILE_WIND_UP    || m.under_hero == TILE_WIND_DOWN ||
            m.under_hero == TILE_WIND_LEFT  || m.under_hero == TILE_WIND_RIGHT) {
            wind = m.under_hero;
            continue;
        }
        break;
    }
}

bool moveHero(Map& m, int dx, int dy) {
    char landed = stepHero(m, dx, dy);
    if (landed == '\0') {
        std::cout << "Туда нельзя пройти.\n";
        return false;
    }
    applyWind(m, landed);
    return true;
}