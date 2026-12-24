#pragma once
#include "guidance.h"
#include "tracker.h"
#include "alerts.h"

namespace pickups {
struct Overlay {
    SDL_Texture *texture = nullptr;
    int side = 0, stride = 0, margin = 0, unit = 0;
    U *layer = nullptr;
    SDL_Rect blocked[40]{};
    int count = 0;
    void close() {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
        side = 0;
    }
    void pixel(int x, int y, U color, int alpha) {
        if (alpha <= 0 || x < 0 || x >= side || y < margin || y >= side - margin)
            return;
        layer[y * stride + x] = color | (U(std::min(alpha, 255)) << 24);
    }
    void line(int x, int y, int radius, U color, float fade) {
        if (rw(0x80000) == 2)
            return;
        double scale = side / 256.;
        auto [sx, sy] = crt::project(int(activity.shipX * scale), int(activity.shipY * scale), side);
        double dx = x - sx, dy = y - sy, d = std::hypot(dx, dy);
        if (d <= radius + 23 * scale)
            return;
        double tx = dx / d, ty = dy / d;
        for (double k = 17 * scale; k < d - radius - 4 * scale; k += 6.5 * scale) {
            int px = int(std::lround(sx + tx * k)), py = int(std::lround(sy + ty * k));
            double half = scale * 1.1;
            int span = int(2 * scale + 1);
            for (int j = -span; j <= span; j++)
                for (int i = -span; i <= span; i++) {
                    double t = std::clamp(i * tx + j * ty, -half, half);
                    double r = std::hypot(i - t * tx, j - t * ty);
                    if (r < scale * .94)
                        pixel(px + i, py + j, radar::outline, int(150 * fade));
                    if (r < scale * .56 + .3)
                        pixel(px + i, py + j, color, int(201 * fade));
                }
        }
    }
    void caption(const char *text, int x, int y, int r, U color, float fade) {
        int w = (int(strlen(text)) * 6 + 4) * unit, h = 11 * unit;
        SDL_Rect tag{};
        bool ok = false;
        for (int dir : {-1, 1, -2, 2}) {
            int gap = r + 2 * unit;
            int left = abs(dir) == 1 ? x - w / 2 : dir < 0 ? x - gap - w : x + gap;
            int top = abs(dir) == 2 ? y - h / 2 : dir < 0 ? y - gap - h : y + gap;
            tag = {std::clamp(left, unit, side - w - unit), top, w, h};
            if (top < margin || top + h > side - margin)
                continue;
            ok = true;
            for (int i = 0; i < count; i++)
                if (SDL_HasIntersection(&tag, &blocked[i]))
                    ok = false;
            if (ok)
                break;
        }
        if (!ok)
            return;
        blocked[count++] = tag;
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i)
                if (std::min(i, w - i - 1) + std::min(j, h - j - 1) >= unit)
                    pixel(tag.x + i, tag.y + j, radar::outline, int(228 * fade));
        if (lang::index && lang::get(text) != text) {
            lang::paint(lang::get(text),tag.x+unit,tag.y,w-2*unit,h,
                [&](int i,int j){pixel(i,j,color,int(255*fade));},true);
            return;
        }
        radar::glyphsAt(text, [&](int n, int i, int j) {
            for (int b = 0; b < unit; b++)
                for (int a = 0; a < unit; a++)
                    pixel(tag.x + (2 + 6 * n + i) * unit + a, tag.y + (2 + j) * unit + b, color,
                          int(255 * fade));
        });
    }
    void entryEdges() {
        // A broad broken edge never implies a specific random entry point.
        for (int edge = 0; edge < 4; edge++)
            if (guide.edges & (1 << edge)) {
                int alpha = int(148 + 54 * std::cos(activity.tick * .12));
                for (int k = side / 8; k < side * 7 / 8; ++k) {
                    if ((k / (unit * 6)) % 2)
                        continue;
                    for (int t = 0; t < unit + 2; t++) {
                        int offset = (edge % 2 ? margin : 0) + t + unit;
                        if (edge >= 2)
                            offset = side - 1 - offset;
                        auto pt = crt::project(edge % 2 ? k : offset, edge % 2 ? offset : k, side);
                        pixel(pt.x, pt.y, t == 0 || t == unit + 1 ? radar::deep : radar::cyan, alpha);
                    }
                }
            }
    }
    void warning(const alerts::Mark &mark, float scale) {
        using namespace alerts;
        // Project the anchor through the glass, then draw the badge at
        // output resolution, above the scanlines and away from the HUD.
        bool inside = mark.edge == Inside;
        int dx = (mark.edge == Left) - (mark.edge == Right);
        int dy = (mark.edge == Top) - (mark.edge == Bottom || mark.edge == Cannon);
        float pulse = .5f + .5f * std::cos(mark.eta * .235f);
        float fade = std::min(1.f, (73 - mark.eta) / 10.f);
        bool badge = mark.urgent || inside;
        float r = badge ? 6.0f : 3.5f;
        int pad = int(std::ceil((r + 3) * scale));
        int x = std::clamp(int(mark.x * scale), pad, side - pad);
        int y = std::clamp(int(mark.y * scale), margin + pad, side - margin - pad);
        auto pt = crt::project(x, y, side);
        int radius = int(std::ceil((r + 8) * scale));
        int extent = int((r + 2) * scale);
        // Leave the base distances, ship and pickup labels readable.
        for (int step = 0; step < 4; ++step) {
            SDL_Rect rect{pt.x - extent, pt.y - extent, extent * 2, extent * 2};
            bool free = true;
            for (int i = 0; i < count; ++i)
                if (SDL_HasIntersection(&rect, &blocked[i]))
                    free = false;
            if (free)
                break;
            if (step == 3)
                return;
            if (inside) {
                // If the ship is already on the spawn point, keep the
                // warning nearby and point back at the actual position.
                inside = false;
                dy = y < side / 2 ? -1 : 1;
                pt.y -= dy * (3 * extent);
                continue;
            }
            pt.x += dx * extent;
            pt.y += dy * extent;
        }
        U red = zones::blend(0xdc1036, 0xff383c, int(pulse * 256));
        for (int j = -radius; j <= radius; ++j)
            for (int i = -radius; i <= radius; ++i) {
                float a = i / scale, b = j / scale;
                float along = dx * a + dy * b, across = std::abs(dy * a - dx * b);
                float dist = std::sqrt(a * a + b * b);
                float d = dist - r;
                // Inward-pointing arrowhead. Small arrivals use just the
                // chevron, larger ones add an exclamation and a pulsing halo.
                if (!inside) {
                    float arrow = std::max(across + along - r - 5, r + 1 - along);
                    d = badge ? std::min(d, arrow) : std::abs(across + along - 2) - 1.15f;
                    if (!badge)
                        d = std::max(d, across - 4.5f);
                }
                float glow = std::clamp(1 - (dist - r) / (5 + 3 * pulse), 0.f, 1.f);
                int alpha = int((65 + 116 * pulse) * glow * glow * fade);
                U color = 0xff112f;
                if (d < 1.7f) {
                    auto mix = [&](U from, U to, float edge) {
                        return zones::blend(from, to, int(256 * std::clamp(.5f + edge * scale, 0.f, 1.f)));
                    };
                    color = mix(mix(red, 0xffe6da, d), radar::outline, d - .72f);
                    alpha = int(255 * fade * std::clamp(.5f + (1.55f - d) * scale, 0.f, 1.f));
                    if (badge) {
                        float stroke = std::max(std::abs(a) - 1.05f, std::abs(b + 1.6f) - 2.45f);
                        float dot = std::max(std::abs(a), std::abs(b - 3)) - 1.03f;
                        color = mix(color, 0xffffff, -std::min(stroke, dot));
                    }
                }
                pixel(pt.x + i, pt.y + j, color, alpha);
            }
    }
    void weakPoint(const radar::GateHint &gate) {
        auto [x, y] = gate.point(side);
        double scale = side / 256.;
        double pulse = .5 + .5 * std::cos(activity.tick * .14);
        int r = int(std::ceil(11 * scale));
        blocked[count++] = {x - r, y - r, r * 2, r * 2};
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                if (gate.offscreen()) {
                    U c = radar::chevron((gate.y < 128 ? -j : j) / scale, i / scale, scale, true, true);
                    pixel(x + i, y + j, c & 0xffffff, int((c >> 24) * gate.fade));
                    continue;
                }
                // Open corners leave the artwork and incoming shots visible.
                double a = std::abs(i / scale), b = std::abs(j / scale);
                double edge = 7 + pulse;
                double d = std::max(std::abs(std::max(a, b) - edge), edge - 4 - std::min(a, b));
                d = std::min(d, std::hypot(a, b) - .55);
                if (d < 1.65)
                    pixel(x + i, y + j, radar::outline, int(230 * gate.fade));
                double coverage = std::clamp(.5 + (.85 - d) * scale, 0., 1.);
                pixel(x + i, y + j, radar::hot, int(255 * coverage * gate.fade));
            }
        caption("WEAK POINT", x, y, r, radar::hot, gate.fade);
    }
    void draw(SDL_Renderer *renderer, SDL_Rect game, const radar::Guidance &bases,
              const radar::GateHint &gate) {
        const auto &warnings = alerts::tracker.pending;
        int nWarnings = alerts::tracker.section == nav.section ? warnings.visibleCount(nav.lateral) : 0;
        if ((!gate.fade && !nWarnings && !(prefs::items && guide.visible())) || game.w < 224)
            return;
        int size = std::min(1280, game.w);
        if (side != size) {
            close();
            side = size;
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, side,
                                        side);
            if (!texture)
                stop(SDL_GetError());
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(texture, SDL_ScaleModeLinear);
        }
        void *data;
        int pitch;
        if (SDL_LockTexture(texture, nullptr, &data, &pitch) != 0)
            stop(SDL_GetError());
        layer = static_cast<U *>(data);
        stride = pitch / 4;
        memset(layer, 0, pitch * side);
        unit = std::max(1, int(std::lround(side / 360.)));
        margin = side / 16;
        if (prefs::items == 2)
            entryEdges();
        double scale = side / 256.;
        count = 0;
        for (int i = 0; i < bases.n; i++) {
            SDL_Rect b = bases.marked[i].rect;
            blocked[count++] = {b.x * side / game.w, b.y * side / game.w, b.w * side / game.w,
                                b.h * side / game.w};
        }
        auto ship = crt::project(int(activity.shipX * scale), int(activity.shipY * scale), side);
        blocked[count++] = {ship.x - int(16 * scale), ship.y - int(11 * scale), int(32 * scale),
                            int(22 * scale)};
        if (gate.fade)
            weakPoint(gate);
        struct Ring {
            int x, y, r;
            U color;
            float fade;
            const Hint *hint;
            bool preview;
        };
        Ring rings[16];
        int n = 0;
        for (const auto &h : guide.hints) {
            if (!prefs::items || !h.fade || (h.kind == Soon && prefs::items < 2))
                continue;
            float f = h.fade / 10.f;
            f = f * f * (3 - 2 * f);
            int rawX = int(std::lround(h.x * scale)), rawY = int(std::lround(h.y * scale));
            bool preview =
                h.kind == Soon || rawX < 0 || rawX >= side || rawY < margin || rawY >= side - margin;
            int r = int(std::lround((h.carrier && !preview ? 27 : 11) * scale));
            int x = rawX, y = rawY;
            if (preview) {
                x = std::clamp(x, r + unit, side - r - unit);
                y = std::clamp(y, margin + r + unit, side - margin - r - unit);
            }
            auto point = crt::project(x, y, side);
            x = point.x;
            y = point.y;
            U color = h.kind == Soon ? radar::cyan : h.kind == Shoot ? radar::hot : radar::lime;
            if (h.live && prefs::items == 2)
                line(x, y, r, color, f);
            rings[n++] = {x, y, r, color, f, &h, preview};
            blocked[count++] = {x - r, y - r, 2 * r, 2 * r};
        }
        for (int i = 0; i < n; ++i) {
            auto [x, y, r, color, f, ptr, preview] = rings[i];
            const auto &h = *ptr;
            int reach = r + 2 * unit + 1;
            for (int dy = -reach; dy <= reach; dy++)
                for (int dx = -reach; dx <= reach; dx++) {
                    double d = std::hypot(dx, dy);
                    double gap = std::abs(d - r);
                    if (gap < unit * 1.35 + .5)
                        pixel(x + dx, y + dy, radar::outline, int(194 * f));
                    else if (preview && d < r)
                        pixel(x + dx, y + dy, radar::deep, int(204 * f));
                    double coverage = std::clamp(unit * .68 + .5 - gap, 0., 1.);
                    if (coverage > 0)
                        pixel(x + dx, y + dy, color, int(246 * f * coverage));
                }
            if (preview) {
                waves::Picture icon;
                icon.tile(0, 0, h.tile, h.palette);
                U colors[256]{};
                for (int j = 0; j < 16; ++j) {
                    int index = h.palette * 16 + j;
                    colors[index] = rgb(rw(0xe82200 + 2 * index));
                }
                icon.paint(x, y, int(14 * scale), colors,
                           [&](int u, int v, U c) { pixel(u, v, c, int(255 * f)); });
            }
            if (!h.live)
                continue;
            auto text = h.kind == Soon    ? "SOON"
                        : h.kind == Shoot ? "POWER UP"
                                          : Activity::itemName(nav.lateral, h.tile);
            if (text)
                caption(text, x, y, r, color, f);
        }
        if (nWarnings) {
            margin = prefs::outside() ? 0 : side / 16;
            for (int i = 0; i < nWarnings; ++i)
                warning(warnings.marks[i], float(scale));
        }
        SDL_UnlockTexture(texture);
        SDL_RenderCopy(renderer, texture, nullptr, &game);
    }
};
} // namespace pickups
