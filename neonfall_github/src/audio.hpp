#pragma once
// Sintetizador: fondo grave, melodia por zona, lluvia y efectos
#include <algorithm>
#include <cmath>
#include <cstdint>

struct Synth {
    double t = 0;        // muestras generadas
    int sfx = 0;         // muestras que quedan del efecto
    uint32_t seed = 1;
    float rain = 0;

    static float wave(double time, float hz) { return float(std::sin(std::fmod(time * hz, 1.0) * 6.283185307)); }

    // out: 'n' muestras estereo. zone 0-4, volume 0-2
    void fill(int16_t* out, int n, int zone, int volume) {
        const float root[5] = {55.f, 49.f, 65.4f, 43.7f, 58.3f};
        const int scale[8] = {0, 7, 12, 3, 10, 7, 15, 12};
        for (int i = 0; i < n; ++i, t += 1) {
            double s = t / 48000.0;
            float base = root[zone % 5];
            float v = .16f * wave(s, base) * (.75f + .25f * wave(s, .11f)) + .07f * wave(s, base * 1.498f);
            double beat = s * (zone >= 3 ? 3.5 : 2.5);
            float env = 1.f - float(beat - std::floor(beat));
            float note = base * 4 * std::pow(2.f, scale[int(std::fmod(beat, 8.0))] / 12.f);
            v += .09f * env * env * wave(s, note);
            if (zone == 0) {  // lluvia: ruido filtrado
                seed = seed * 1664525u + 1013904223u;
                rain += ((seed >> 16) / 32768.f - 1.f - rain) * .25f;
                v += .12f * rain;
            }
            if (sfx > 0) { v += .25f * (sfx / 4800.f) * wave(s, 660.f); --sfx; }
            int16_t x = int16_t(std::min(std::max(v, -1.f), 1.f) * 12000 * volume);
            out[i * 2] = out[i * 2 + 1] = x;
        }
    }
};
