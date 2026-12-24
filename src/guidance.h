#pragma once
#include "radar.h"

// Draw at the output resolution after scaling the 256 x 256 playfield.
// The texture holds just four small transparent patches, one per live base.
namespace radar {
struct GateHint {
    int x = 0, y = 0;
    float fade = 0;
    bool offscreen() const { return y < 28 || y > 228; }
    SDL_Point point(int side) const {
        return crt::project((x * side + 128) / 256, (std::clamp(y, 28, 228) * side + 128) / 256, side);
    }
};
inline GateHint gateHint(const field::Terrain &t) {
    if (!prefs::barriers || !t.switchesActive() || rw(0x80000) == 2)
        return {};
    // The switches are 6x6 blocks ($40..$63) on the double-speed plane.
    // Search in unwrapped coordinates so the switch across row 511 stays whole.
    int col = (t.layerX + 128) / 8, row = (t.layerY + 128) / 8;
    int best = INT32_MAX;
    GateHint hint;
    for (int u = col - 17; u <= col + 18; ++u) {
        // Along a long force field the nearer end can be 56 cells away.
        bool beside = field::classify(field::foregroundTile(u, row)) == field::Gate;
        int reach = beside ? 57 : 18;
        for (int v = row - reach; v <= row + reach; ++v) {
            if (field::foregroundTile(u - 3, v - 3) != 0x40)
                continue;
            int x = 8 * u - t.layerX, y = 8 * v - t.layerY;
            int dx = 128 - x, dy = 128 - y;
            int distance = std::max(abs(dx), beside ? 0 : abs(dy));
            int d2 = dx * dx + dy * dy;
            if (distance >= 134 || d2 >= best)
                continue;
            // The metal tabs in the middle intercept shots. Aim at the
            // exposed 16x16 corner facing the player on both axes.
            int tx = x + (dx < 0 ? -16 : 16), ty = y + (dy < 0 ? -16 : 16);
            if (t.front(tx, ty) != field::Switch)
                continue;
            best = d2;
            hint = {tx, ty, std::min(1.f, (134 - distance) / 24.f)};
        }
    }
    return hint;
}

// Attach a small meter to the 64x112 final base. Move it below the
// structure when its top is off-screen or the ship is crossing the bar.
inline void coreHealth(const Target &core) {
    if (!core.hp || abs(core.dx) > 128 || abs(core.dy) > 128)
        return;
    int x = std::clamp(128 + core.dx - 25, 3, 203);
    int y = 128 + core.dy - 65;
    if (y < 18 || (abs(y - 126) < 14 && abs(core.dx) < 44))
        y = std::min(239, 128 + core.dy + 60);
    int fill = (48 * core.hp + core.maxHp - 1) / core.maxHp;
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 50; i++)
            pixels[y + j][x + i] = !j || j == 4 || !i || i == 49 ? outline : i <= fill ? rose : edge;
}
// Fade on the approach to the square viewport. A radial cutoff would leave
// the guide in front of a core near a corner even after it came into view.
inline int markerAlpha(const Target &t) {
    double u = std::clamp((std::max(abs(t.dx), abs(t.dy)) - 128) / 56., 0., 1.);
    return int(std::lround(255 * u * u * (3 - 2 * u)));
}
struct Marker {
    SDL_Rect rect;
    int ax, ay, tx, ty;
    int alpha = 255;
};
inline Marker place(int side, int unit, const Target &t, const Marker *used, int count,
                    const SDL_Rect *avoid = nullptr) {
    // Leave the original score and weapon strips unobstructed.
    const int rim = crt::curve ? int(side * (.017f + .45f * crt::tubeBend(crt::curve))) : 0;
    const int margin = 2 * unit + rim, band = std::max(rim, (side + 15) / 16) + unit;
    int half = side / 2, rx = half - margin - 8 * unit, ry = half - band - 8 * unit;
    bool horizontal = std::abs(t.dx) * ry >= std::abs(t.dy) * rx;
    double f = horizontal ? double(rx) / std::abs(t.dx) : double(ry) / std::abs(t.dy);
    int w = unit * (horizontal ? 58 : 42), h = unit * (horizontal ? 16 : 29);
    int ax = horizontal ? (t.dx > 0 ? 50 : 8) : 21, ay = horizontal ? 8 : (t.dy > 0 ? 21 : 8);
    int x = std::clamp(int(std::lround(half + t.dx * f)) - ax * unit, margin, side - margin - w);
    int y = std::clamp(int(std::lround(half + t.dy * f)) - ay * unit, band, side - band - h);
    // Keep the focused base on its bearing and slide neighbors along the edge.
    SDL_Rect dest{x, y, w, h};
    bool placed = false;
    for (int row = 0; row < 2 && !placed; ++row)
        for (int k = 0; k <= side / unit * 2; ++k) {
            dest = {x, y, w, h};
            if (horizontal)
                dest.x += row * w * (t.dx > 0 ? -1 : 1);
            else
                dest.y += row * h * (t.dy > 0 ? -1 : 1);
            int offset = (k % 2 ? 1 : -1) * ((k + 1) / 2) * unit;
            if (horizontal)
                dest.y = y + offset;
            else
                dest.x = x + offset;
            if (dest.x < margin || dest.y < band || dest.x + w > side - margin || dest.y + h > side - band)
                continue;
            bool free = !avoid || !SDL_HasIntersection(&dest, avoid);
            for (int i = 0; i < count; ++i)
                if (SDL_HasIntersection(&dest, &used[i].rect))
                    free = false;
            if (free) {
                placed = true;
                break;
            }
        }
    if (!placed)
        dest = {x, y, w, h};
    return {dest, ax * unit, ay * unit, (horizontal && t.dx < 0 ? 16 : 0) * unit,
            (horizontal ? 2
             : t.dy > 0 ? 0
                        : 17) *
                unit};
}
struct Guidance {
    Marker marked[4]{};
    int n = 0;
    SDL_Texture *texture = nullptr;
    int unit = 0;
    void close() {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
        unit = 0;
    }
    void render(SDL_Renderer *renderer, SDL_Rect game, const Scene &s, const GateHint &gate) {
        n = 0;
        if (!prefs::arrows || !s.count || rw(0x80000) == 2 || game.w < 224)
            return;
        int scale = std::max(1, int(std::lround(game.w / 360.)));
        if (unit != scale) {
            close();
            unit = scale;
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                        58 * unit, 4 * 29 * unit);
            if (!texture)
                stop(SDL_GetError());
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        }
        void *data;
        int pitch;
        if (SDL_LockTexture(texture, nullptr, &data, &pitch) != 0)
            stop(SDL_GetError());
        memset(data, 0, pitch * 4 * 29 * unit);
        auto point = gate.point(game.w);
        int r = game.w / 22;
        SDL_Rect avoid{point.x - r, point.y - r, 2 * r, 2 * r};

        for (int step = 0; step < (prefs::arrows == 1 ? 1 : s.count); ++step) {
            int i = (step + s.focus) % s.count;
            const auto &t = s.targets[i];
            int alpha = markerAlpha(t);
            if (!alpha)
                continue;
            double d = std::hypot(t.dx, t.dy);
            bool focus = i == s.focus;
            auto p = place(game.w, unit, t, marked, n, gate.fade ? &avoid : nullptr);
            p.alpha = alpha;
            marked[n] = p;
            auto pixel = [&](int x, int y) -> U & {
                return reinterpret_cast<U *>(static_cast<B *>(data) + (n * 29 * unit + y) * pitch)[x];
            };
            const double nx = t.dx / d, ny = t.dy / d;
            for (int y = -8 * unit; y < 8 * unit; ++y)
                for (int x = -8 * unit; x < 8 * unit; ++x) {
                    double a = (x + .5) / unit, b = (y + .5) / unit;
                    pixel(p.ax + x, p.ay + y) = chevron(a * nx + b * ny, b * nx - a * ny, unit, focus, focus);
                }
            U color = focus ? hot : 0xb8edff;
            char text[16];
            snprintf(text, sizeof text, "%c%dm", t.letter(), t.meters());
            int width = 6 * int(strlen(text)) + 6;
            int x0 = p.tx + (42 - width) * unit / 2, y0 = p.ty;
            for (int y = 0; y < 12 * unit; y++)
                for (int x = 0; x < width * unit; x++) {
                    int edgeDist = std::min(x, width * unit - 1 - x) + std::min(y, 12 * unit - 1 - y);
                    if (edgeDist >= 2 * unit)
                        pixel(x0 + x, y0 + y) = x < 9 * unit ? (0xff000000 | color) : 0xe608101a;
                }
            glyphsAt(text, [&](int k, int col, int row) {
                int left = x0 + (k * 6 + col + (k ? 5 : 2)) * unit;
                int top = y0 + 5 * unit / 2 + row * unit;
                for (int y = 0; y < unit; ++y)
                    for (int x = 0; x < unit; ++x)
                        pixel(left + x, top + y) = 0xff000000 | (k ? (focus ? hot : ink) : outline);
            });
            ++n;
        }
        SDL_UnlockTexture(texture);
        for (int i = 0; i < n; ++i) {
            auto dest = marked[i].rect;
            SDL_Rect src{0, i * 29 * unit, dest.w, dest.h};
            // Placement and pickup collision avoidance share a square canvas.
            // Only project to the output aspect once, at the final blit.
            int bottom=(dest.y+dest.h)*game.h/game.w;
            dest.y=dest.y*game.h/game.w;
            dest.h=bottom-dest.y;
            dest.x += game.x;
            dest.y += game.y;
            SDL_SetTextureAlphaMod(texture, marked[i].alpha);
            SDL_RenderCopy(renderer, texture, &src, &dest);
        }
    }
};
} // namespace radar
