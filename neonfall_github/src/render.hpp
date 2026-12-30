#pragma once
// Rasterizador 3D por software con camara orbital y recorte del plano cercano.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

constexpr int W = 480, H = 270;
struct V3 { float x, y, z; };

struct Canvas {
    std::vector<uint32_t> px = std::vector<uint32_t>(W * H);
    std::vector<float> zb = std::vector<float>(W * H);
    V3 eye{0, 3, -6};
    float cy = 1, sy = 0, cp = 1, sp = 0;

    void camera(V3 target, float yaw, float pitch, float dist) {
        cy = std::cos(yaw); sy = std::sin(yaw); cp = std::cos(pitch); sp = std::sin(pitch);
        eye = {target.x - sy * cp * dist, target.y + sp * dist, target.z - cy * cp * dist};
    }
    void clear(uint32_t c) {
        std::fill(px.begin(), px.end(), c);
        std::fill(zb.begin(), zb.end(), 0.f);
    }
    void rect(int x, int y, int w, int h, uint32_t c) {
        for (int j = std::max(y, 0); j < std::min(y + h, H); ++j)
            for (int i = std::max(x, 0); i < std::min(x + w, W); ++i) px[j * W + i] = c;
    }
    V3 view(V3 p) const {
        float x = p.x - eye.x, y = p.y - eye.y, z = p.z - eye.z;
        float vx = x * cy - z * sy, fz = x * sy + z * cy;
        return {vx, y * cp + fz * sp, fz * cp - y * sp};
    }
    static uint32_t fog(uint32_t c, float z) {
        float k = std::min(std::max((z - 6.f) / 20.f, 0.f), 1.f);
        auto mix = [k](int a, int b) { return int(a + (b - a) * k); };
        return 0xFF000000u | (mix((c >> 16) & 255, 20) << 16) |
               (mix((c >> 8) & 255, 10) << 8) | mix(c & 255, 40);
    }
    void raster(V3 a, V3 b, V3 c, uint32_t col) {
        auto pr = [](V3 p) { return V3{W / 2 + p.x * 300.f / p.z, H / 2 - p.y * 300.f / p.z, 1.f / p.z}; };
        V3 p = pr(a), q = pr(b), r = pr(c);
        auto edge = [](V3 u, V3 v, float x, float y) { return (v.x - u.x) * (y - u.y) - (v.y - u.y) * (x - u.x); };
        float area = edge(p, q, r.x, r.y);
        if (std::fabs(area) < 1e-4f) return;
        int x0 = int(std::max(0.f, std::min({p.x, q.x, r.x})));
        int x1 = int(std::min(W - 1.f, std::max({p.x, q.x, r.x}) + 1));
        int y0 = int(std::max(0.f, std::min({p.y, q.y, r.y})));
        int y1 = int(std::min(H - 1.f, std::max({p.y, q.y, r.y}) + 1));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                float w0 = edge(q, r, x + .5f, y + .5f) / area;
                float w1 = edge(r, p, x + .5f, y + .5f) / area;
                float w2 = 1.f - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                float iz = w0 * p.z + w1 * q.z + w2 * r.z;
                if (iz > zb[y * W + x]) { zb[y * W + x] = iz; px[y * W + x] = col; }
            }
    }
    void tri(V3 a, V3 b, V3 c, uint32_t color) {
        const float N = .3f;
        V3 in[3] = {view(a), view(b), view(c)}, out[4];
        int n = 0;
        for (int i = 0; i < 3; ++i) {
            V3 u = in[i], v = in[(i + 1) % 3];
            if (u.z >= N) out[n++] = u;
            if ((u.z >= N) != (v.z >= N)) {
                float t = (N - u.z) / (v.z - u.z);
                out[n++] = {u.x + (v.x - u.x) * t, u.y + (v.y - u.y) * t, N};
            }
        }
        if (n < 3) return;
        uint32_t col = fog(color, (in[0].z + in[1].z + in[2].z) / 3.f);
        for (int i = 1; i + 1 < n; ++i) raster(out[0], out[i], out[i + 1], col);
    }
    void quad(V3 a, V3 b, V3 c, V3 d, uint32_t col) { tri(a, b, c, col); tri(a, c, d, col); }
    static uint32_t shade(uint32_t c, float k) {
        return 0xFF000000u | (int(((c >> 16) & 255) * k) << 16) | (int(((c >> 8) & 255) * k) << 8) | int((c & 255) * k);
    }
    // Caja centrada en (o.x, o.z) con base en o.y, girada 'yaw'
    void box(V3 o, float hx, float h, float hz, float yaw, uint32_t col) {
        float c = std::cos(yaw), s = std::sin(yaw);
        V3 v[8];
        for (int i = 0; i < 8; ++i) {
            float x = (i & 1) ? hx : -hx, z = (i & 4) ? hz : -hz;
            v[i] = {o.x + x * c + z * s, o.y + ((i & 2) ? h : 0), o.z - x * s + z * c};
        }
        const int f[6][4] = {{0,1,3,2},{5,4,6,7},{4,0,2,6},{1,5,7,3},{2,3,7,6},{4,5,1,0}};
        const float k[6] = {.8f, .6f, .5f, .7f, 1.f, .3f};
        for (int i = 0; i < 6; ++i) quad(v[f[i][0]], v[f[i][1]], v[f[i][2]], v[f[i][3]], shade(col, k[i]));
    }
    // Fuente 3x5 (mayusculas y cifras), cada cifra octal es una fila
    void text(const char* t, int x, int y, uint32_t c, int sc = 2) {
        static const int L[26] = {025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
                                  065555,025552,065644,025563,065655,034216,072222,055557,055552,055775,055255,055222,071247};
        static const int D[10] = {075557,026227,071747,071717,055711,074717,074757,071111,075757,075717};
        for (; *t; ++t, x += 4 * sc) {
            int g = (*t >= 'A' && *t <= 'Z') ? L[*t - 'A'] : (*t >= '0' && *t <= '9') ? D[*t - '0']
                  : *t == ':' ? 002020 : *t == '.' ? 000002 : *t == '?' ? 071202 : 0;
            for (int i = 0; i < 15; ++i)
                if (g & (1 << (14 - i))) rect(x + (i % 3) * sc, y + (i / 3) * sc, sc, sc, c);
        }
    }
    void number(int n, int x, int y, uint32_t c) {
        const int seg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
        const int r[7][4] = {{1,0,8,2},{9,1,2,8},{9,11,2,8},{1,19,8,2},{-1,11,2,8},{-1,1,2,8},{1,9,8,2}};
        int d[10], len = 0;
        do { d[len++] = n % 10; n /= 10; } while (n > 0 && len < 10);
        while (len--) {
            for (int s = 0; s < 7; ++s)
                if (seg[d[len]] & (1 << s)) rect(x + r[s][0], y + r[s][1], r[s][2], r[s][3], c);
            x += 16;
        }
    }
};
