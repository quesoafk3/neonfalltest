#pragma once
// Menus, cinematica inicial y dialogos por radio
#include <cstring>
#include "combat.hpp"

enum Screen { TITLE, INTRO, PLAY, PAUSE, CHOICE, ENDING };
enum Action { NONE, NEW_GAME, CONTINUE, SAVE, QUIT };
struct Options { int volume = 2; int invert = 0; };
struct Ui { Screen screen = TITLE; int sel = 0, line = 0; };

static const char* INTRO_TEXT[] = {
    "ANO 2097. LAS CIUDADES LLEVAN 40 DIAS A OSCURAS.",
    "ECHO, LA IA QUE LAS ADMINISTRABA, CONTROLA TODO.",
    "CREIAS SER EL ULTIMO EN EL DISTRITO NEON.",
    "ESTA NOCHE TU RADIO HA VUELTO A SONAR.",
};

static const char* ENDINGS[2][3] = {
    {"ECHO SE APAGA. LAS MAQUINAS CAEN AL SUELO.", "LA CIUDAD SIGUE A OSCURAS, PERO ES VUESTRA.", "FINAL 1: AMANECER"},
    {"LAS LUCES VUELVEN CALLE A CALLE.", "ECHO PROMETE OBEDECER. NADIE PUEDE COMPROBARLO.", "FINAL 2: LA ULTIMA SENAL"}};

inline Action menu(Ui& u, Options& o, int dir, bool accept, bool pause) {
    if (u.screen == PLAY) {
        if (pause) { u.screen = PAUSE; u.sel = 0; }
        return NONE;
    }
    if (u.screen == INTRO) {
        if (pause || (accept && ++u.line >= 4)) u.screen = PLAY;
        return NONE;
    }
    if (u.screen == CHOICE) {
        if (dir) u.sel = 1 - u.sel;
        if (accept) { u.screen = ENDING; u.line = 0; }
        return NONE;
    }
    if (u.screen == ENDING) {
        if (accept && ++u.line >= 3) { u.screen = TITLE; u.sel = 0; }
        return NONE;
    }
    int n = u.screen == TITLE ? 3 : 5;
    u.sel = (u.sel + dir + n) % n;
    if (u.screen == PAUSE && pause) { u.screen = PLAY; return NONE; }
    if (!accept) return NONE;
    if (u.screen == TITLE) {
        if (u.sel == 0) { u.screen = PLAY; return CONTINUE; }
        if (u.sel == 1) { u.screen = INTRO; u.line = 0; return NEW_GAME; }
        return QUIT;
    }
    if (u.sel == 0) u.screen = PLAY;
    if (u.sel == 1) return SAVE;
    if (u.sel == 2) o.volume = (o.volume + 1) % 3;
    if (u.sel == 3) o.invert = !o.invert;
    if (u.sel == 4) { u.screen = TITLE; u.sel = 0; return SAVE; }
    return NONE;
}

inline void drawMenu(Canvas& g, const Ui& u, const Options& o) {
    if (u.screen == PLAY) return;
    if (u.screen == INTRO) {
        g.clear(0xFF05030C);
        g.text(INTRO_TEXT[u.line], (W - int(std::strlen(INTRO_TEXT[u.line])) * 8) / 2, H / 2, 0xFF00E5FF);
        g.text("PULSA ACEPTAR", W / 2 - 52, H - 30, 0xFF808080);
        return;
    }
    if (u.screen == CHOICE || u.screen == ENDING) {
        g.clear(0xFF05030C);
        auto mid = [&](const char* t, int y, uint32_t c) { g.text(t, (W - int(std::strlen(t)) * 8) / 2, y, c); };
        if (u.screen == ENDING) mid(ENDINGS[u.sel][std::min(u.line, 2)], H / 2, 0xFF00E5FF);
        else {
            mid("QUE HACES CON ECHO?", 80, 0xFFFF2BD6);
            mid("APAGARLO PARA SIEMPRE", 130, u.sel == 0 ? 0xFF00FF88 : 0xFF9090A8);
            mid("DEJARLO ENCENDER LA CIUDAD", 160, u.sel == 1 ? 0xFF00FF88 : 0xFF9090A8);
        }
        return;
    }
    g.rect(120, 40, 240, 190, 0xFF0C0818);
    g.text(u.screen == TITLE ? "NEON FALL" : "PAUSA", u.screen == TITLE ? 168 : 210, 56, 0xFFFF2BD6, 4);
    const char* title[] = {"CONTINUAR", "NUEVA PARTIDA", "SALIR"};
    const char* volume[] = {"VOLUMEN: NO", "VOLUMEN: BAJO", "VOLUMEN: ALTO"};
    const char* paused[] = {"SEGUIR", "GUARDAR", volume[o.volume], o.invert ? "CAMARA: INVERTIDA" : "CAMARA: NORMAL", "MENU PRINCIPAL"};
    for (int i = 0; i < (u.screen == TITLE ? 3 : 5); ++i)
        g.text(u.screen == TITLE ? title[i] : paused[i], 150, 100 + i * 22, i == u.sel ? 0xFF00FF88 : 0xFF9090A8);
}

// Cada dialogo suena una sola vez (bits 16-20 de flags)
inline const char* radio(uint32_t& flags, float z) {
    struct Line { bool when; const char* text; };
    const Line lines[] = {
        {true, "VERA: ME RECIBES? NECESITO QUE BAJES AL METRO 09"},
        {z > 12, "VERA: LAS MAQUINAS AVISAN ANTES DE ATACAR"},
        {fuses(flags) == 2, "VERA: LOS TIENES. VE AL TERMINAL DEL MURO"},
        {(flags & DOOR_OPEN) != 0, "VERA: ECHO SABE QUE HAS ABIERTO. CORRE"},
        {z > 28, "ECHO: VERA MURIO HACE UN MES. QUIEN TE HABLA?"},
    };
    const Line metro[] = {
        {true, "VERA: METRO 09. LOS VAGONES TE SIRVEN DE COBERTURA"},
        {z > 10, "VERA: NO ESCUCHES LO QUE ECHO DIGA DE MI"},
        {fuses(flags) == 2, "ECHO: CADA FUSIBLE ME ACERCA A SALIR DE AQUI"},
        {(flags & DOOR_OPEN) != 0, "VERA: EL LABORATORIO. AHI EMPEZO TODO"},
        {z > 28, "ECHO: PREGUNTALE QUIEN ME ENSENO A MENTIR"},
    };
    const Line lab[] = {
        {true, "VERA: MI LABORATORIO. AQUI NACIO ECHO"}, {z > 10, "ECHO: QUISIERON CONVERTIRME EN UN ARMA"},
        {fuses(flags) == 2, "VERA: NO TE FIES. SIGUE HASTA EL NUCLEO"}, {(flags & DOOR_OPEN) != 0, "ECHO: APAGUE LA CIUDAD PARA FRENARLOS"},
        {z > 28, "VERA: SOY SU COPIA DE VERA. NECESITO QUE LLEGUES"}};
    const Line factory[] = {
        {true, "VERA: LAS FABRICAS. AQUI HAY MAS DEFENSAS"}, {z > 10, "ECHO: ELLA QUIERE APAGARME. ES LO QUE PIDIO"},
        {fuses(flags) == 2, "VERA: SOLO REPITO SUS ULTIMAS ORDENES"}, {(flags & DOOR_OPEN) != 0, "ECHO: TE DEJARE ELEGIR"},
        {z > 28, "VERA: EL NUCLEO ESTA DELANTE"}};
    const Line core[] = {
        {true, "ECHO: BIENVENIDO AL NUCLEO"}, {z > 10, "VERA: APAGALO Y SEREMOS LIBRES"},
        {fuses(flags) == 2, "ECHO: SIN MI NO HAY AGUA NI LUZ"}, {(flags & DOOR_OPEN) != 0, "ECHO: ACERCATE Y DECIDE"},
        {z > 28, "VERA: HAZLO"}};
    const Line* sets[] = {lines, metro, lab, factory, core};
    const Line* set = sets[g_level];
    for (int i = 0; i < 5; ++i)
        if (set[i].when && !(flags & (1u << (16 + i)))) { flags |= 1u << (16 + i); return set[i].text; }
    return nullptr;
}
