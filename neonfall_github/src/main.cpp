// NEON FALL - Entrega 8: musica y ambiente
#include <SDL2/SDL.h>
#include <cstdarg>
#include <cstdio>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(d) _mkdir(d)
#else
#define MAKE_DIR(d) mkdir(d, 0777)
#endif
#include "ui.hpp"
#include "audio.hpp"

#ifdef NF_PS4
static const char* DIR = "/data/neonfall";
#else
static const char* DIR = "neonfall_data";
#endif

static FILE* g_log = nullptr;
static void logf_(const char* fmt, ...) {
    if (!g_log) return;
    va_list a; va_start(a, fmt); std::vfprintf(g_log, fmt, a); va_end(a);
    std::fputc('\n', g_log); std::fflush(g_log);
}

struct Save { uint32_t magic; float x, y, z; uint32_t flags; int hp, ammo, kits; uint32_t dead; int level; };
struct Pad { uint32_t magic; int button[7]; };  // saltar, agacharse, correr, usar, disparar, curar, pausa
static const uint32_t MAGIC = 0x4E463036;  // "NF06"

static void savePath(char* out, size_t n, const char* name) { std::snprintf(out, n, "%s/%s", DIR, name); }

static bool load(Save& s) {
    char p[128]; savePath(p, sizeof p, "save.bin");
    FILE* f = std::fopen(p, "rb");
    if (!f) return false;
    Save t; bool ok = std::fread(&t, sizeof t, 1, f) == 1 && t.magic == MAGIC;
    std::fclose(f);
    if (ok) s = t;
    return ok;
}
static void store(const Save& s) {
    char p[128]; savePath(p, sizeof p, "save.bin");
    FILE* f = std::fopen(p, "wb");
    bool ok = f && std::fwrite(&s, sizeof s, 1, f) == 1;
    if (f && std::fclose(f) != 0) ok = false;
    logf_("guardado %s", ok ? "OK" : "FALLO");
}
static int g_vol = 2;
static Synth g_synth;
static void beep(SDL_AudioDeviceID) { g_synth.sfx = 4800; }
// Mantiene unos 100 ms de audio en cola
static void feedAudio(SDL_AudioDeviceID dev) {
    if (!dev) return;
    static int16_t buf[1600 * 2];
    for (int i = 0; i < 3 && SDL_GetQueuedAudioSize(dev) < sizeof buf * 3; ++i) {
        g_synth.fill(buf, 1600, g_level, g_vol);
        SDL_QueueAudio(dev, buf, sizeof buf);
    }
}

int main(int, char**) {
    MAKE_DIR(DIR);
    char p[128]; savePath(p, sizeof p, "log.txt");
    g_log = std::fopen(p, "w");
    logf_("inicio");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0) { logf_("SDL_Init: %s", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("NEON FALL", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
#ifdef NF_PS4
                                       1920, 1080, 0);
#else
                                       1280, 720, 0);
#endif
    SDL_Surface* screen = win ? SDL_GetWindowSurface(win) : nullptr;
    if (!screen) { logf_("video: %s", SDL_GetError()); return 1; }
    logf_("video OK %dx%d", screen->w, screen->h);

    SDL_AudioDeviceID audio = 0;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        SDL_AudioSpec want{}; want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
        audio = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    }
    if (audio) SDL_PauseAudioDevice(audio, 0);
    logf_("audio %s", audio ? "OK" : SDL_GetError());

    SDL_Joystick* pad = SDL_NumJoysticks() > 0 ? SDL_JoystickOpen(0) : nullptr;
    logf_("mando %s", pad ? SDL_JoystickName(pad) : "no detectado");

    Canvas canvas;
    SDL_Surface* low = SDL_CreateRGBSurfaceFrom(canvas.px.data(), W, H, 32, W * 4,
                                                0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    Player player;
    Save s{MAGIC, 0.f, 0.f, 0.f, 0, 100, 12, 1, 0, 0};
    Combat fight;
    uint32_t flags = 0;
    const char* msg = "";
    int msgTime = 0;
    if (load(s)) { player.x = s.x; player.y = s.y; player.z = s.z; flags = s.flags; fight.hp = s.hp; fight.ammo = s.ammo; fight.kits = s.kits; fight.dead = s.dead;
        g_level = s.level >= 0 && s.level < LEVELS ? s.level : 0; fight.reset(); }

    // Asignacion de botones: se pide la primera vez con mando
    char cp[128]; savePath(cp, sizeof cp, "controls.bin");
    Pad map{MAGIC, {-1, -1, -1, -1, -1, -1, -1}};
    if (FILE* f = std::fopen(cp, "rb")) {
        Pad t; if (std::fread(&t, sizeof t, 1, f) == 1 && t.magic == MAGIC) map = t;
        std::fclose(f);
    }
    int step = (!pad || map.button[6] >= 0) ? 7 : 0;
    Ui ui;
    Options opt;
    char op[128]; savePath(op, sizeof op, "config.bin");
    if (FILE* f = std::fopen(op, "rb")) {
        Options t;
        if (std::fread(&t, sizeof t, 1, f) == 1 && t.volume >= 0 && t.volume < 3) opt = t;
        std::fclose(f);
    }
    int held = 0;

    bool run = low != nullptr;
    int frame = 0, fps = 0, shown = 0;
    Uint32 second = SDL_GetTicks();
    while (run) {
        Uint32 start = SDL_GetTicks();
        bool jump = false, use = false, fire = false, cure = false, accept = false, pause = false;
        int dir = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                if (e.key.keysym.sym == SDLK_ESCAPE) pause = true;
                if (e.key.keysym.sym == SDLK_SPACE) jump = accept = true;
                if (e.key.keysym.sym == SDLK_RETURN) accept = true;
                if (e.key.keysym.sym == SDLK_UP) dir = -1;
                if (e.key.keysym.sym == SDLK_DOWN) dir = 1;
                if (e.key.keysym.sym == SDLK_e) use = true;
                if (e.key.keysym.sym == SDLK_f) fire = true;
                if (e.key.keysym.sym == SDLK_q) cure = true;
            }
            if (e.type != SDL_JOYBUTTONDOWN) continue;
            int n = e.jbutton.button;
            logf_("boton %d", n);
            if (step < 7) {
                bool used = false;
                for (int i = 0; i < step; ++i) used = used || n == map.button[i];
                if (used) continue;
                map.button[step++] = n;
                beep(audio);
                if (step == 7)
                    if (FILE* f = std::fopen(cp, "wb")) { std::fwrite(&map, sizeof map, 1, f); std::fclose(f); }
            } else if (n == map.button[0]) jump = accept = true;
            else if (n == map.button[6]) pause = true;
            else if (n == map.button[3]) use = true;
            else if (n == map.button[4]) fire = true;
            else if (n == map.button[5]) cure = true;
        }
        const Uint8* k = SDL_GetKeyboardState(nullptr);
        Input in;
        in.mx = float(k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A]);
        in.my = float(k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S]);
        in.cx = float(k[SDL_SCANCODE_RIGHT] - k[SDL_SCANCODE_LEFT]);
        in.cy = float(k[SDL_SCANCODE_UP] - k[SDL_SCANCODE_DOWN]);
        in.crouch = k[SDL_SCANCODE_C];
        in.run = k[SDL_SCANCODE_LSHIFT];
        in.jump = jump && ui.screen == PLAY;
        if (pad) {
            auto axis = [pad](int i) { float v = SDL_JoystickGetAxis(pad, i) / 32767.f; return std::fabs(v) > .2f ? v : 0.f; };
            if (axis(0) != 0 || axis(1) != 0) { in.mx = axis(0); in.my = -axis(1); }
            if (axis(2) != 0 || axis(3) != 0) { in.cx = axis(2); in.cy = axis(3); }
            if (step == 7 && map.button[6] >= 0) {
                in.crouch = in.crouch || SDL_JoystickGetButton(pad, map.button[1]);
                in.run = in.run || SDL_JoystickGetButton(pad, map.button[2]);
            }
        }
        if (pad) {
            float v = SDL_JoystickGetAxis(pad, 1) / 32767.f;
            int now = v < -.5f ? -1 : v > .5f ? 1 : 0;
            if (now != 0 && now != held) dir = now;
            held = now;
        }
        if (opt.invert) in.cy = -in.cy;
        Screen before = ui.screen;
        Action act = step == 7 ? menu(ui, opt, dir, accept, pause) : NONE;
        if (before != PLAY) { in.jump = false; use = fire = cure = false; }
        if (act == NEW_GAME) { player = Player(); flags = 0; g_level = 0; fight = Combat(); msgTime = 0; }
        if (act == QUIT) run = false;
        if (before == PAUSE && accept) {
            if (FILE* f = std::fopen(op, "wb")) { std::fwrite(&opt, sizeof opt, 1, f); std::fclose(f); }
        }
        g_vol = opt.volume;
        bool playing = step == 7 && ui.screen == PLAY;
        if (playing) {
            update(player, in, 1.f / 30, flags);
            if ((flags & FINISHED) && g_level + 1 < LEVELS) {  // siguiente zona
                ++g_level; flags = 0; player = Player(); fight.dead = 0; fight.reset(); msgTime = 0; store(s);
            }
            if (msgTime <= 0)
                if (const char* line = radio(flags, player.z)) { msg = line; msgTime = 150; }
        }
        if (playing && g_level == LEVELS - 1 && (flags & FINISHED)) { ui.screen = CHOICE; ui.sel = 0; playing = false; }
        int item = nearItem(player.x, player.z, flags);
        if (playing && use && item >= 0) {
            msg = interact(item, flags); msgTime = 150; beep(audio);
            if (item == 5 || item == 6) fight.ammo += 12;
            if (item == 7) ++fight.kits;
        }
        if (playing) {
            if (fire && shoot(fight, player, flags)) beep(audio);
            if (cure && heal(fight)) beep(audio);
            if (updateEnemies(fight, player, 1.f / 30, flags)) {
                player = Player(); fight.hp = 100; fight.ammo = std::max(fight.ammo, 12); fight.reset();
                msg = "HAS CAIDO. VUELVES AL INICIO"; msgTime = 150;
            }
        }
        s = {MAGIC, player.x, player.y, player.z, flags, fight.hp, fight.ammo, fight.kits, fight.dead, g_level};
        if (act == SAVE || act == NEW_GAME || (playing && (frame % 300 == 299 || (use && item >= 0)))) store(s);

        feedAudio(audio);
        drawScene(canvas, player, frame, flags);
        drawCombat(canvas, fight, frame);
        drawHud(canvas, fight);
        canvas.number(shown, 8, 8, 0xFF00FF88);
        canvas.text(objective(flags), 8, H - 16, 0xFF00E5FF);
        if (item >= 0) canvas.text("PULSA USAR", W / 2 - 40, H - 48, 0xFFFFFFFF);
        if (msgTime > 0 && playing) { --msgTime; canvas.text(msg, 8, 36, 0xFFFFE000); }
        if (step == 7) drawMenu(canvas, ui, opt);
        if (step < 7) canvas.number(step + 1, W / 2 - 5, 40, 0xFFFFFFFF);
        SDL_BlitScaled(low, nullptr, screen, nullptr);
        SDL_UpdateWindowSurface(win);

        ++frame; ++fps;
        if (SDL_GetTicks() - second >= 1000) { shown = fps; logf_("fps %d", fps); fps = 0; second = SDL_GetTicks(); }
        Uint32 used = SDL_GetTicks() - start;
        if (used < 33) SDL_Delay(33 - used);
    }
    store(s);
    SDL_FreeSurface(low);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_Quit();
    if (g_log) std::fclose(g_log);
    return 0;
}
