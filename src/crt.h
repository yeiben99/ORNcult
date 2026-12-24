#pragma once
#include "hitboxes.h"
#include <vector>
#include <barrier>
#include <functional>
#include <memory>
#include <thread>

// Ported from the Naious CRT pass.
// Project the anchors of sharp UI elements using the inverse of the sampling map.
namespace crt {
constexpr U bg = 0x070f18;
inline U shade(U c, int a) {
    return (((c & 0xff00ff) * a >> 8) & 0xff00ff) | (((c & 0xff00) * a >> 8) & 0xff00);
}
// Naious's 31 kHz preset. A saved value, including OFF, takes precedence.
constexpr int defaultScan = 1, defaultStrength = 55, defaultMask = 1, defaultCurve = 1;
inline int scan = defaultScan, strength = defaultStrength, mask = defaultMask, curve = defaultCurve;
constexpr const char *scans[] = {"OFF", "31 KHZ", "15 KHZ"};
constexpr const char *masks[] = {"OFF", "RGB STRIPE", "SLOT MASK"};
constexpr const char *curves[] = {"FLAT", "SOFT", "ROUND"};
inline float tubeBend(int c) { return c == 2 ? .080f : c == 1 ? .040f : 0.f; }
inline float tubeZoom(float bend) { return bend ? 1.f / (1.f - 20.f / 696.f) : 1.f; }
inline bool active() { return (scan && strength) || mask || curve; }
inline SDL_Point project(int x, int y, int width, int height) {
    if (!curve)
        return {x, y};
    float u = 2.f * x / width - 1, v = 2.f * y / height - 1, bend = tubeBend(curve), zoom = tubeZoom(bend);
    return {int(.5f * width * (1 + u * (1 - bend * v * v) / zoom) + .5f),
            int(.5f * height * (1 + v * (1 - .85f * bend * u * u) / zoom) + .5f)};
}
inline SDL_Point project(int x,int y,int side){return project(x,y,side,side);}
// Split the pixel pass into strips. All SDL calls stay on the main thread.
class Strips {
    const int count = std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 6);
    std::barrier<> sync{count};
    std::vector<std::thread> workers;
    std::function<void(int, int)> paint;
    int height = 0;
    void strip(int i) { paint(i * height / count, (i + 1) * height / count); }

  public:
    Strips() {
        for (int i = 1; i < count; i++)
            workers.emplace_back([this, i]() {
                for (;;) {
                    sync.arrive_and_wait();
                    if (!paint)
                        return;
                    strip(i);
                    sync.arrive_and_wait();
                }
            });
    }
    void run(int h, std::function<void(int, int)> job) {
        height = h;
        paint = std::move(job);
        sync.arrive_and_wait();
        strip(0);
        sync.arrive_and_wait();
        paint = {};
    }
    ~Strips() {
        sync.arrive_and_wait();
        for (auto &thread : workers)
            thread.join();
    }
};
struct Screen {
    // Join the workers with their screen, before MinGW tears down the
    // process-wide wait objects used internally by std::barrier.
    std::unique_ptr<Strips> pool;
    Strips &strips() {
        if (!pool) pool = std::make_unique<Strips>();
        return *pool;
    }
    struct Key {
        int w, h, srcW, srcH, scan, strength, mask, curve;
        bool operator==(const Key &) const = default;
    } cached{};
    struct Texel {
        U src, housing, gain;
    };
    // Outside the tube the same three words hold reflected UV, shaded
    // housing colour, and reflection gain. The scene itself stays sharp.
    static constexpr U rim = 1u << 31;
    static constexpr int gw = 64, gh = 48;
    U glow[gh * gw];
    static Texel bezel(float u, float v, float d, float y, float margin) {
        auto sat = [](float a) { return std::clamp(a, 0.f, 1.f); };
        auto line = [&](float at, float width) { return sat(1 - std::abs(d - at) / width); };
        // Recessed glass, a narrow bevel lit from above and a diffuse falloff
        // into the same graphite finish as the rest of the cabinet.
        float fade = sat(margin / 3), falloff = sat(margin / 11);
        float reach = std::exp(-d / 15.f) * falloff * falloff * (3 - 2 * falloff);
        float spec = (.82f - .3f * y) * line(6.6f, 1.3f) + .36f * line(2.4f, 1.1f);
        float relief = fade * (9 * line(5, 3.8f) - 6 * line(1, 2) - 5 * line(8.7f, 1.8f) + 39 * spec);
        auto channel = [&](U n, float tint) { return U(std::max(0.f, float(n) + relief * tint) + .5f); };
        U base = channel(bg >> 16, .78f) << 16 | channel(bg >> 8 & 255, 1) << 8 | channel(bg & 255, 1.16f);
        auto mirror = [](float a, int size) {
            float inside = std::copysign(1.f - std::abs(1.f - std::abs(a)), a);
            return U(std::clamp((inside + 1) * size * .5f - .5f, 0.f, size - 1.001f) * 256);
        };
        U uv = mirror(u, gw) | (mirror(v, gh) << 16);
        U light = U((76 * reach + 25 * line(4, 2) * fade) * (.32f + .68f * sat(d * .35f)));
        return {uv, base, rim | light};
    }
    void diffuse() {
        // Low resolution, pre-mask and pre-overlay. Neither the scanlines nor
        // the guide layer can make bright, duplicate projectile silhouettes.
        U grid[gw * gh], tmp[gw * gh];
        for (int j = 0; j < gh; j++)
            for (int i = 0; i < gw; i++) {
                U r = 0, g = 0, b = 0;
                for (int y = 0; y < 4; y++) {
                    auto row = pixels[(j * 8 + 2 * y + 1) * cached.srcH / (gh * 8)];
                    for (int x = 0; x < 4; x++) {
                        U c = row[(i * 8 + 2 * x + 1) * cached.srcW / (gw * 8)];
                        r += c >> 16 & 255;
                        g += c >> 8 & 255;
                        b += c & 255;
                    }
                }
                grid[j * gw + i] = (r >> 4) << 16 | (g >> 4) << 8 | (b >> 4);
            }
        auto blur = [](const U *src, int pos, int size, int stride) {
            U r = 0, g = 0, b = 0;
            for (int i = -3; i <= 3; i++) {
                U c = src[stride * std::clamp(pos + i, 0, size - 1)], w = 4 - abs(i);
                r += w * (c >> 16);
                g += w * (c >> 8 & 255);
                b += w * (c & 255);
            }
            return (r >> 4) << 16 | (g >> 4) << 8 | (b >> 4);
        };
        for (int j = 0; j < gh; j++)
            for (int i = 0; i < gw; i++)
                tmp[j * gw + i] = blur(grid + j * gw, i, gw, 1);
        for (int j = 0; j < gh; j++)
            for (int i = 0; i < gw; i++)
                glow[j * gw + i] = blur(tmp + i, j, gh, gw);
    }
    U reflection(const Texel &p) const {
        U uv = p.src, fx = uv & 255, fy = (uv >> 16) & 255;
        auto at = glow + (uv >> 24) * gw + ((uv >> 8) & 255);
        auto mix = [](U a, U b, U t) {
            return (((a & 0xff00ff) * (256 - t) + (b & 0xff00ff) * t) >> 8 & 0xff00ff) |
                   (((a & 0x00ff00) * (256 - t) + (b & 0x00ff00) * t) >> 8 & 0x00ff00);
        };
        U c = mix(mix(at[0], at[1], fx), mix(at[gw], at[gw + 1], fx), fy);
        return p.housing + shade(c, p.gain & 255);
    }
    std::vector<Texel> map;
    SDL_Texture *texture = nullptr;
    void release() {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
        cached = {};
    }
    void prepare(Key k) {
        if (k == cached)
            return;
        cached = k;
        map.resize(size_t(k.w) * k.h);
        float bend = tubeBend(k.curve), zoom = tubeZoom(bend);
        // R20 high-resolution 256-line mode reads each row twice. Where there
        // are not enough display pixels for 512 beams, roll off the fine pattern
        // and retain a faint line between pairs to avoid shimmer and moire.
        float lines = float(k.srcH), scale = k.h / lines;
        float fine = k.scan == 1 && lines == 256 ? std::clamp((scale - 3.6f) / 1.2f, 0.f, 1.f) : 0.f;
        float amplitude = (k.scan ? k.strength * .01f : 0.f) * std::clamp((scale - 1.4f) / .8f, 0.f, 1.f);
        constexpr int steps = 2048;
        int light[steps];
        for (int n = 0; n < steps; n++) {
            double a = n * (6.283185307179586 / steps);
            double single = .5 + .5 * std::cos(a), pair = .5 + .5 * std::cos(2 * a);
            double gap = k.scan == 1 ? (.30 * (1 - fine) * single + .43 * fine * pair) : .76 * single;
            light[n] = int(256 * (1 - amplitude * gap) + .5);
        }
        strips().run(k.h, [&](int first, int last) {
            for (int j = first; j < last; j++) {
                float y = (j + .5f) * 2 / k.h - 1;
                for (int i = 0; i < k.w; i++) {
                    auto &p = map[size_t(j) * k.w + i];
                    float x = (i + .5f) * 2 / k.w - 1;
                    // The full rectangle bows inward at the corners, without overscan.
                    float u = x, v = y, edgeGain = 1;
                    if (bend) {
                        for (int n = 0; n < 3; n++) {
                            u = x * zoom / (1 - bend * v * v);
                            v = y * zoom / (1 - bend * .85f * u * u);
                        }
                        // Signed distance to the rounded tube, in 696-line reference units.
                        float dx = (std::abs(u) - 1) * 348, dy = (std::abs(v) - 1) * 348;
                        float radius = k.curve == 2 ? 19.f : 14.f;
                        float d = std::max(dx, dy);
                        if (std::min(dx, dy) > -radius)
                            d = std::sqrt((dx + radius) * (dx + radius) + (dy + radius) * (dy + radius)) -
                                radius;
                        if (d >= 0) {
                            float margin = std::min((1 - std::abs(x)) * 348, (1 - std::abs(y)) * 348);
                            p = bezel(u, v, d, y, margin);
                            continue;
                        }
                        edgeGain = std::clamp(-d * .65f, 0.f, 1.f);
                    }
                    float sx = .5f * (1 + u), sy = .5f * (1 + v);
                    p.src = std::min(int(sy * k.srcH), k.srcH - 1) * k.srcW +
                            std::min(int(sx * k.srcW), k.srcW - 1);
                    int l = light[int(sy * lines * steps) & (steps - 1)];
                    if (bend)
                        l = int(l * edgeGain);
                    // Mask pitch is fixed in display pixels, not in scrolling world space.
                    int r = l, g = l, b = l;
                    if (k.mask) {
                        int phase = (i + (k.mask == 2 ? (j / 3) % 2 : 0)) % 3;
                        int dim = l * 219 / 256;
                        if (phase != 0)
                            r = dim;
                        if (phase != 1)
                            g = dim;
                        if (phase != 2)
                            b = dim;
                        if (k.mask == 2 && ((j + 3 * ((i / 3) & 1)) % 6) == 0) {
                            r = r * 4 / 5;
                            g = g * 4 / 5;
                            b = b * 4 / 5;
                        }
                    }
                    p.gain = (r << 18) | (g << 9) | b;
                }
            }
        });
    }
    void compose(U *dst, int stride, const hitboxes::Overlay *boxes = nullptr) {
        if (cached.curve)
            diffuse();
        strips().run(cached.h, [&](int first, int last) {
            const auto *p = map.data() + first * cached.w;
            U *row = dst + first * stride;
            for (int y = first; y < last; y++, row += stride)
                for (int x = 0; x < cached.w; x++, p++) {
                    if (p->gain & rim) {
                        row[x] = 0xff000000 | reflection(*p);
                        continue;
                    }
                    U c = pixels[p->src / W][p->src % W], k = p->gain;
                    U color = ((((c >> 16) & 255) * (k >> 18) >> 8) << 16) |
                              ((((c >> 8) & 255) * ((k >> 9) & 511) >> 8) << 8) |
                              ((c & 255) * (k & 511) >> 8);
                    if (boxes) {
                        B id = boxes->mask[p->src];
                        auto neighbor = [&](int delta) -> B {
                            const auto &q = p[delta];
                            return q.gain & rim ? 0 : boxes->mask[q.src];
                        };
                        B l = x ? neighbor(-1) : id, r = x + 1 < cached.w ? neighbor(1) : id;
                        B t = y ? neighbor(-cached.w) : id, b = y + 1 < cached.h ? neighbor(cached.w) : id;
                        if (id)
                            color = boxes->paint(color, id, l != id || r != id || t != id || b != id, x, y);
                        else if ((l | r | t | b) > 1)
                            color = zones::blend(color, 0x040a14, 192);
                    }
                    row[x] = 0xff000000 | color;
                }
        });
    }
    bool drawScreen(SDL_Renderer *render, const SDL_Rect &game, const hitboxes::Overlay *boxes = nullptr) {
        if (game.w != cached.w || game.h != cached.h || !texture) {
            release();
            texture = SDL_CreateTexture(render, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, game.w,
                                        game.h);
            if (!texture)
                return false;
        }
        prepare({game.w, game.h, W, H, scan, strength, mask, curve});
        void *data;
        int pitch;
        if (SDL_LockTexture(texture, nullptr, &data, &pitch))
            return false;
        compose((U *)data, pitch / 4, boxes);
        SDL_UnlockTexture(texture);
        return SDL_RenderCopy(render, texture, nullptr, &game) == 0;
    }
};
} // namespace crt
