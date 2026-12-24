#pragma once
#include "radar.h"
#include "extras.h"
namespace cabinet {
using namespace radar;
// Two strips share one streaming texture, outside the CRT surface.
struct Strips {
    static constexpr int width = 768, band = 52;
    U data[band * 2][width];
    void fill(int x, int y, int w, int h, U c) {
        for (int j = y; j < y + h; ++j)
            std::fill_n(data[j] + x, w, c);
    }
    void text(int x, int y, int size, const char *s, U c) {
        if (lang::index && (y == 19 || !strcmp(s,"INF"))) {
            lang::label(s,x,y,size,6*size,[&](int i,int j){data[j][i]=c;});
            return;
        }
        glyphsAt(s, [&](int n, int i, int j) { fill(x + (6 * n + i) * size, y + j * size, size, size, c); });
    }
    void original() {
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 256; ++x)
                if (hudInk[y][x])
                    fill(x * 3, y < 16 ? 2 + y * 3 : band + 14 + (y - 16) * 3, 3, 3, hudInk[y][x]);
    }
    void enhanced() {
        // $50CEA and $50D24 format score units with an extra trailing zero.
        char s[32];
        for (int i = 0; i < 2; ++i) {
            int x = i * 280;
            U accent = i ? hot : cyan;
            fill(x, 0, 5, band - 1, accent);
            text(x + 15, 19, 2, i ? "BEST" : "SCORE", accent);
            snprintf(s, sizeof s, "%07u0", rl(i ? 0x705a : 0x7052) % 10000000u);
            text(x + 85, 12, 4, s, ink);
        }
        fill(571, 8, 1, 36, edge);
        text(590, 19, 2, "STOCK", sub);
        int stock = std::max(0, int(int16_t(rw(0x704e))));
        if (stock > 0) {
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x)
                    if (U c = hudInk[8 + y][8 + x])
                        fill(665 + 3 * x, 14 + 3 * y, 3, 3, c);
        }
        if (extras::fighting || cheats::infinite)
            text(701, 15, 3, "INF", cyan);
        else {
            snprintf(s, sizeof s, "%02d", std::min(stock, 99));
            text(703, 12, 4, s, stock ? ink : waveRed);
        }
        // Six weapon slots in switch order, including the two upgradeable guns.
        static constexpr const char *guns[2][6] = {{"LASER", "WIDE", "FIVE", "DES", "MCM", "HUNT"},
                                                   {"LASER", "MEGA", "WAVE", "AIM", "S W", "HUNT"}};
        bool side = rw(0x7120) != 0;
        int a = side ? 0x7034 : 0x7028;
        for (int i = 0; i < 6; ++i) {
            int x = 128 * i;
            bool selected = rw(a) == U(i), owned = i < 2 || m[a + 2 + i];
            const char *name = i < 2 && !m[a + 2 + i] ? (i ? "BACK" : "TWIN") : guns[side][i];
            fill(x, band, 125, band, selected ? 0x123743 : owned ? 0x102536 : deep);
            fill(x, band, 125, selected ? 4 : 2, selected ? cyan : owned ? edge : 0x192f3e);
            if (selected) {
                for (int j = 0; j < 6; ++j)
                    fill(x + 55 + j, band + 5 + j, 12 - 2 * j, 1, cyan);
            }
            text(x + 63 - int(strlen(name)) * 9, band + 18, 3, name,
                 selected ? ink
                 : owned  ? chill
                          : 0x4c6576);
        }
    }
    void compose() {
        fill(0, 0, width, 2 * band, 0x0b1927);
        fill(0, band - 1, width, 2, edge);
        if (prefs::hud == 1)
            original();
        else
            enhanced();
    }
};
struct Frame {
    static SDL_Rect opening(SDL_Rect area) {
        int band = std::max(1, (area.h * Strips::band + 384) / 768);
        // The rails are decorative. Wide modes can use the full width between
        // the score and weapons without changing either strip.
        int rail = prefs::aspect == prefs::Square ? (band * area.w + area.h/2) / area.h : 0;
        return {area.x + rail, area.y + band, area.w - 2*rail, area.h - 2*band};
    }
    SDL_Texture *texture = nullptr;
    void close() {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
    }
    SDL_Rect draw(SDL_Renderer *renderer, SDL_Rect area) {
        if (!texture) {
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING,
                                        Strips::width, Strips::band * 2);
            if (!texture)
                stop(SDL_GetError());
            SDL_SetTextureScaleMode(texture, SDL_ScaleModeLinear);
        }
        Strips strips;
        strips.compose();
        SDL_UpdateTexture(texture, nullptr, strips.data, Strips::width * 4);
        auto slot = opening(area);
        int b = slot.y - area.y, inner = slot.h, border = slot.x - area.x;
        auto fill = [&](int x, int y, int w, int h, U c) {
            SDL_SetRenderDrawColor(renderer, c >> 16, (c >> 8) & 255, c & 255, 255);
            SDL_Rect r{area.x + x, area.y + y, w, h};
            SDL_RenderFillRect(renderer, &r);
        };
        fill(0, 0, area.w, area.h, crt::bg);
        for (int k = 0; k < 2; k++) {
            SDL_Rect src{0, k * Strips::band, Strips::width, Strips::band};
            SDL_Rect dest{area.x, area.y + k * (area.h - b), area.w, b};
            SDL_RenderCopy(renderer, texture, &src, &dest);
            if (!border) continue;
            int x = k ? area.w - border : 0;
            fill(x + (k ? 0 : border - 1), b, 1, inner, edge);
            for (int j = 1; j < 32; j++) {
                int len = (j % 4 == 0) ? border / 2 : border / 5;
                fill(x + (border - len) / 2, b + j * inner / 32, len, j == 16 ? 3 : 1,
                     j == 16 ? cyan
                     : j % 4 ? 0x203446
                             : edge);
            }
            for (int j : {0, 1})
                for (int i = 0; i < 4; i++) {
                    int y = b + inner * j + (j ? -1 : 1) * (b / 3 + i * std::max(1, b / 10));
                    fill(x + border / 3, y, border / 3, 2, i == 0 ? cyan : edge);
                }
        }
        return slot;
    }
};
} // namespace cabinet
