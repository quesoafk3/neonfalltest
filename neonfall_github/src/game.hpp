#pragma once
#include "render.hpp"

struct Player {
    float x = 0, y = 0, z = 0, vy = 0, yaw = 0, step = 0, camYaw = 0, camPitch = .35f;
    bool crouch = false, ground = true;
};
struct Input { float mx = 0, my = 0, cx = 0, cy = 0; bool jump = false, crouch = false, run = false; };
struct Block { float x, z, hx, hz, h; uint32_t col; };

#include "levels.hpp"
constexpr uint32_t DOOR_OPEN = 1u << 8, FINISHED = 1u << 9;

inline int fuses(uint32_t f) { return int(f & 1) + int((f >> 1) & 1); }

// Devuelve el indice del objeto al alcance, o -1
inline int nearItem(float x, float z, uint32_t flags) {
    for (int i = 0; i < 8; ++i)
        if ((i == 4 || !(flags & (1u << i))) && std::hypot(x - ITEMS[g_level][i].x, z - ITEMS[g_level][i].z) < 1.4f) return i;
    return -1;
}
inline const char* interact(int i, uint32_t& flags) {
    if (i < 2) { flags |= 1u << i; return "FUSIBLE RECOGIDO"; }
    if (i == 5 || i == 6) { flags |= 1u << i; return "MUNICION RECOGIDA"; }
    if (i == 7) { flags |= 1u << i; return "BOTIQUIN RECOGIDO"; }
    if (i == 2 || i == 3) {
        static const char* logs[5][2] = {
            {"GRABACION 1: ECHO APAGO LA CIUDAD A PROPOSITO", "GRABACION 2: LA SENAL SALE DE DEBAJO DEL METRO"},
            {"GRABACION 3: VERA DIRIGIA EL PROYECTO ECHO", "GRABACION 4: ECHO GUARDA COPIAS DE VOCES"},
            {"INFORME: ECHO DETECTO UNA ORDEN DE ARMARLA", "INFORME: VERA PIDIO APAGARLO TODO"},
            {"REGISTRO: LAS FABRICAS YA NO OBEDECEN A NADIE", "REGISTRO: ECHO MANTIENE VIVOS LOS HOSPITALES"},
            {"VERA: SI OYES ESTO ES UNA COPIA DE MI VOZ", "ECHO: APAGAME Y TODO VOLVERA A OSCURAS"}};
        flags |= 1u << i;
        return logs[g_level][i - 2];
    }
    if (flags & DOOR_OPEN) return "TERMINAL: PUERTA ABIERTA";
    if (fuses(flags) < 2) return "TERMINAL: SIN ENERGIA. FALTAN FUSIBLES";
    flags |= DOOR_OPEN;
    return "TERMINAL: ENERGIA OK. PUERTA ABIERTA";
}
inline const char* objective(uint32_t f) {
    if (f & FINISHED) return "ZONA SUPERADA";
    if (f & DOOR_OPEN) return "CRUZA LA PUERTA";
    return fuses(f) < 2 ? "BUSCA 2 FUSIBLES" : "USA EL TERMINAL";
}

inline bool hits(float x, float z, const Block& b) {
    return std::fabs(x - b.x) < b.hx + .3f && std::fabs(z - b.z) < b.hz + .3f;
}

inline std::vector<Block> solids(uint32_t flags) {
    std::vector<Block> blocks;
    auto add = [&](const Block* f, const Block* l) { blocks.insert(blocks.end(), f, l); };
    switch (g_level) {
        case 0: add(std::begin(WORLD), std::end(WORLD)); add(std::begin(EXTRA), std::end(EXTRA)); break;
        case 1: add(std::begin(METRO), std::end(METRO)); break;
        case 2: add(std::begin(LAB), std::end(LAB)); break;
        case 3: add(std::begin(FACTORY), std::end(FACTORY)); break;
        default: add(std::begin(CORE), std::end(CORE));
    }
    if (!(flags & DOOR_OPEN)) blocks.push_back(DOOR);
    return blocks;
}
inline void update(Player& p, const Input& in, float dt, uint32_t& flags) {
    auto blocks = solids(flags);
    p.camYaw += in.cx * 2.4f * dt;
    p.camPitch = std::min(std::max(p.camPitch + in.cy * 1.5f * dt, .05f), 1.1f);
    float mx = in.mx, my = in.my, len = std::sqrt(mx * mx + my * my);
    if (len > 1) { mx /= len; my /= len; len = 1; }
    p.crouch = in.crouch && p.ground;
    float speed = p.crouch ? 1.6f : in.run ? 6.f : 3.2f;
    // Movimiento relativo a la camara
    float dx = (mx * std::cos(p.camYaw) + my * std::sin(p.camYaw)) * speed * dt;
    float dz = (my * std::cos(p.camYaw) - mx * std::sin(p.camYaw)) * speed * dt;
    if (len > 0) { p.yaw = std::atan2(dx, dz); p.step += speed * len * dt * 3; }
    else p.step = 0;
    for (const Block& b : blocks) if (p.y < b.h - .01f && hits(p.x + dx, p.z, b)) dx = 0;
    p.x = std::min(std::max(p.x + dx, -12.f), 12.f);
    for (const Block& b : blocks) if (p.y < b.h - .01f && hits(p.x, p.z + dz, b)) dz = 0;
    p.z = std::min(std::max(p.z + dz, -4.f), 38.f);
    if ((flags & DOOR_OPEN) && p.z > 32) flags |= FINISHED;

    if (in.jump && p.ground) p.vy = 6.f;
    p.vy -= 15.f * dt;
    float floor = 0;
    for (const Block& b : blocks) if (hits(p.x, p.z, b) && p.y >= b.h - .01f) floor = std::max(floor, b.h);
    p.y += p.vy * dt;
    p.ground = p.y <= floor;
    if (p.ground) { p.y = floor; p.vy = 0; }
}

inline void drawScene(Canvas& g, const Player& p, int frame, uint32_t flags) {
    g.camera({p.x, p.y + 1.4f, p.z}, p.camYaw, p.camPitch, 4.5f);
    g.clear(0xFF140A28);
    for (int z = -4; z < 39; ++z)
        for (int x = -12; x < 12; ++x)
            if (std::fabs(x - p.x) < 16 && std::fabs(z - p.z) < 18)
            g.quad({x + .03f, 0, z + .03f}, {x + .97f, 0, z + .03f}, {x + .97f, 0, z + .97f},
                   {x + .03f, 0, z + .97f}, ((x + z) & 1) ? 0xFF1B2A55 : 0xFF2A1B55);
    if (g_level == 0) for (const Block& b : WORLD) {
        g.box({b.x, 0, b.z}, b.hx, b.h, b.hz, 0, b.col);
        g.box({b.x, b.h - .12f, b.z}, b.hx + .02f, .1f, b.hz + .02f, 0, 0xFFFF2BD6);  // neon
    }
    auto block = [&](const Block& b) { g.box({b.x, 0, b.z}, b.hx, b.h, b.hz, 0, b.col); };
    if (g_level == 0) { for (const Block& b : EXTRA) block(b); }
    else { for (const Block& b : solids(DOOR_OPEN)) block(b); }
    if (!(flags & DOOR_OPEN)) block(DOOR);
    for (int i = 0; i < 8; ++i) {
        if (i == 4) g.box({ITEMS[g_level][i].x, 0, ITEMS[g_level][i].z}, .4f, 1.1f, .25f, 0, ITEMS[g_level][i].col);
        else if (!(flags & (1u << i)))
            g.box({ITEMS[g_level][i].x, .5f + std::sin(frame * .1f) * .1f, ITEMS[g_level][i].z}, .18f, .36f, .18f, frame * .05f, ITEMS[g_level][i].col);
    }
    // Protagonista
    float c = std::cos(p.yaw), s = std::sin(p.yaw), swing = std::sin(p.step) * .25f;
    float leg = p.crouch ? .35f : .7f;
    auto part = [&](float side, float fwd, float up, float hx, float h, float hz, uint32_t col) {
        g.box({p.x + side * c + fwd * s, p.y + up, p.z - side * s + fwd * c}, hx, h, hz, p.yaw, col);
    };
    part(-.14f, swing, 0, .1f, leg, .1f, 0xFF506080);
    part(.14f, -swing, 0, .1f, leg, .1f, 0xFF506080);
    part(0, 0, leg, .27f, .65f, .16f, 0xFF2A8090);
    part(-.37f, -swing * .7f, leg + .05f, .08f, .58f, .09f, 0xFF2A8090);
    part(.37f, swing * .7f, leg + .05f, .08f, .58f, .09f, 0xFF2A8090);
    part(0, 0, leg + .68f, .17f, .32f, .17f, 0xFFE0B090);
    part(0, .17f, leg + .8f, .14f, .07f, .02f, 0xFF00E5FF);  // visor

    for (int i = 0; i < 120 && g_level == 0; ++i)  // lluvia solo en la calle
        g.rect((i * 97) % W, (i * 53 + i * i * 17 + frame * 9) % H, 1, 7, 0xFF6688AA);
}
