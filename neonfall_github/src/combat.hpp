#pragma once
#include "game.hpp"

struct Enemy { float x, z, homeX, homeZ; int hp; float cool; bool drone; };
struct Combat {
    int hp = 100, ammo = 12, kits = 1;
    uint32_t dead = 0;
    float hurt = 0, shot = 0, fireWait = 0;
    V3 from{0, 0, 0}, to{0, 0, 0};
    Enemy e[5];
    Combat() { reset(); }
    void reset() {
        const Enemy init[LEVELS][5] = {
            {{-4, 11, -4, 11, 3, 0, false}, {5, 15, 5, 15, 2, 0, true}, {-4, 22, -4, 22, 3, 0, false},
             {4, 30, 4, 30, 2, 0, true}, {-3, 34, -3, 34, 4, 0, false}},
            {{-8, 11, -8, 11, 4, 0, false}, {1, 13, 1, 13, 3, 0, true}, {8, 19, 8, 19, 4, 0, false},
             {-5, 22, -5, 22, 3, 0, true}, {2, 33, 2, 33, 5, 0, false}},
            {{-3, 12, -3, 12, 4, 0, false}, {3, 13, 3, 13, 4, 0, true}, {-8, 22, -8, 22, 4, 0, false},
             {6, 22, 6, 22, 4, 0, true}, {0, 30, 0, 30, 5, 0, false}},
            {{-3, 12, -3, 12, 5, 0, false}, {3, 13, 3, 13, 4, 0, true}, {-8, 22, -8, 22, 5, 0, false},
             {6, 22, 6, 22, 4, 0, true}, {0, 30, 0, 30, 6, 0, false}},
            {{-3, 12, -3, 12, 5, 0, false}, {3, 13, 3, 13, 5, 0, true}, {-8, 22, -8, 22, 5, 0, false},
             {6, 22, 6, 22, 5, 0, true}, {0, 30, 0, 30, 12, 0, false}}};
        for (int i = 0; i < 5; ++i) e[i] = init[g_level][i];
    }
    bool alive(int i) const { return !(dead & (1u << i)); }
};

// Linea de vision: muestrea el segmento contra los bloques
inline bool visible(float ax, float az, float bx, float bz, const std::vector<Block>& blocks) {
    for (int s = 1; s < 40; ++s) {
        float x = ax + (bx - ax) * s / 40, z = az + (bz - az) * s / 40;
        for (const Block& b : blocks)
            if (b.h > 1.3f && std::fabs(x - b.x) < b.hx && std::fabs(z - b.z) < b.hz) return false;
    }
    return true;
}

// Disparo con ayuda de punteria: el enemigo visible mas cercano delante de la camara
inline bool shoot(Combat& c, Player& p, uint32_t flags) {
    if (c.ammo <= 0 || c.fireWait > 0) return false;
    --c.ammo; c.fireWait = .35f; c.shot = .1f;
    auto blocks = solids(flags);
    float fx = std::sin(p.camYaw), fz = std::cos(p.camYaw), best = 13;
    int target = -1;
    for (int i = 0; i < 5; ++i) {
        if (!c.alive(i)) continue;
        float dx = c.e[i].x - p.x, dz = c.e[i].z - p.z, d = std::hypot(dx, dz);
        if (d < best && (dx * fx + dz * fz) / (d + .001f) > .85f && visible(p.x, p.z, c.e[i].x, c.e[i].z, blocks)) {
            best = d; target = i;
        }
    }
    c.from = {p.x, p.y + 1.1f, p.z};
    c.to = {p.x + fx * 12, p.y + 1.1f, p.z + fz * 12};
    p.yaw = p.camYaw;
    if (target >= 0) {
        Enemy& e = c.e[target];
        c.to = {e.x, e.drone ? 1.7f : 1.f, e.z};
        p.yaw = std::atan2(e.x - p.x, e.z - p.z);
        if (--e.hp <= 0) c.dead |= 1u << target;
    }
    return true;
}

inline bool heal(Combat& c) {
    if (c.kits <= 0 || c.hp >= 100) return false;
    --c.kits; c.hp = std::min(100, c.hp + 50);
    return true;
}

// Devuelve true si el jugador ha caido
inline bool updateEnemies(Combat& c, const Player& p, float dt, uint32_t flags) {
    c.hurt = std::max(0.f, c.hurt - dt);
    c.shot = std::max(0.f, c.shot - dt);
    c.fireWait = std::max(0.f, c.fireWait - dt);
    auto blocks = solids(flags);
    for (int i = 0; i < 5; ++i) {
        if (!c.alive(i)) continue;
        Enemy& e = c.e[i];
        e.cool = std::max(0.f, e.cool - dt);
        float dx = p.x - e.x, dz = p.z - e.z, d = std::hypot(dx, dz);
        bool sees = d < 9 && visible(e.x, e.z, p.x, p.z, blocks);
        float range = e.drone ? 5.f : 1.3f;
        float tx = sees ? p.x : e.homeX, tz = sees ? p.z : e.homeZ;
        float mx = tx - e.x, mz = tz - e.z, md = std::hypot(mx, mz);
        if (md > (sees ? range : .2f)) {
            float v = (e.drone ? 2.4f : 1.8f) * dt / md;
            bool fx = true, fz = true;
            for (const Block& b : blocks) {
                if (hits(e.x + mx * v, e.z, b)) fx = false;
                if (hits(e.x, e.z + mz * v, b)) fz = false;
            }
            if (fx) e.x += mx * v;
            if (fz) e.z += mz * v;
        }
        bool reach = sees && d <= range + .1f && (e.drone || p.y < 1.6f);
        if (!reach) e.cool = std::max(e.cool, .6f);  // tiempo de aviso antes de atacar
        else if (e.cool <= 0) {
            c.hp -= e.drone ? 8 : 15;
            c.hurt = .3f;
            e.cool = e.drone ? 1.6f : 1.2f;
        }
    }
    return c.hp <= 0;
}

inline void drawCombat(Canvas& g, const Combat& c, int frame) {
    for (int i = 0; i < 5; ++i) {
        if (!c.alive(i)) continue;
        const Enemy& e = c.e[i];
        uint32_t eye = e.cool > 0 && e.cool < .4f ? 0xFFFFFFFF : 0xFFFF2020;
        if (e.drone) {
            float y = 1.5f + std::sin(frame * .12f + i) * .15f;
            g.box({e.x, y, e.z}, .35f, .25f, .35f, frame * .02f, 0xFF8890A0);
            g.box({e.x, y - .12f, e.z}, .12f, .12f, .12f, 0, eye);
        } else {
            g.box({e.x, 0, e.z}, .3f, .6f, .25f, 0, 0xFF505868);
            g.box({e.x, .6f, e.z}, .45f, .7f, .3f, 0, 0xFF9098A8);
            g.box({e.x, 1.3f, e.z}, .22f, .3f, .22f, 0, eye);
        }
    }
    if (c.shot > 0)
        for (int i = 1; i <= 12; ++i) {
            float t = i / 12.f;
            g.box({c.from.x + (c.to.x - c.from.x) * t, c.from.y + (c.to.y - c.from.y) * t,
                   c.from.z + (c.to.z - c.from.z) * t}, .04f, .08f, .04f, 0, 0xFF00FFFF);
        }
}
inline void drawHud(Canvas& g, const Combat& c) {
    g.rect(W - 112, 8, 104, 10, 0xFF402030);
    g.rect(W - 110, 10, std::max(c.hp, 0), 6, c.hp > 35 ? 0xFF00FF88 : 0xFFFF3040);
    g.text("BALAS", W - 110, 24, 0xFFFFFFFF); g.number(c.ammo, W - 40, 22, 0xFFFFFFFF);
    g.text("BOTIQUIN", W - 110, 48, 0xFFFFFFFF); g.number(c.kits, W - 24, 46, 0xFFFFFFFF);
    if (c.hurt > 0) { g.rect(0, 0, W, 4, 0xFFFF2030); g.rect(0, H - 4, W, 4, 0xFFFF2030); }
}
