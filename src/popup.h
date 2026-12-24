#pragma once
#include "radar.h"
namespace radar {
void shipProtection(SDL_Renderer *renderer, SDL_Rect game) {
    if (!prefs::shipProtection || !protectedNow() || game.w < 128)
        return;
    // During horizontal re-entry the ship moves before normal control resumes.
    int sx = nav.lateral ? int16_t(rw(0x80010)) : 128;
    int sy = nav.lateral ? int16_t(rw(0x80012)) - 8 : 128;
    if (sx <= 0 || sx >= 256 || sy <= 0 || sy >= 256)
        return;
    auto ship = crt::project(sx * game.w / 256, sy * game.h / 256, game.w, game.h);
    int unit = std::max(1, (game.w + 180) / 360);
    int w = game.w / 12, h = std::max(2, game.h / 170), gap = game.h * 13 / 256;
    int margin = prefs::outside() ? unit : game.h / 16;
    int x = std::clamp(ship.x - w / 2, unit, game.w - w - unit);
    int y = ship.y + gap;
    if (y + h + unit > game.h - margin)
        y = ship.y - gap - h;
    auto bar = [&](int dx, int dy, int width, int height, U color) {
        SDL_Rect r{game.x + x + dx, game.y + y + dy, width, height};
        SDL_SetRenderDrawColor(renderer, color >> 16, color >> 8 & 255, color & 255, 255);
        SDL_RenderFillRect(renderer, &r);
    };
    bar(-unit, -unit, w + 2 * unit, h + 2 * unit, outline);
    bar(0, 0, w, h, edge);
    bar(0, 0, activity.protectionWidth(w), h, protectionColor());
}
inline double popAlpha(int age) { return std::clamp(std::min(age / 7.0, (64 - age) / 19.0), 0., 1.); }
void rankPopups(SDL_Renderer *renderer, SDL_Rect game) {
    if (game.w < 48 || !activity.popups[0].delta || activity.tick - activity.popups[0].tick >= 64)
        return;
    SDL_BlendMode blend;
    SDL_GetRenderDrawBlendMode(renderer, &blend);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    int unit = std::max(1, int(std::lround(game.h / 300.)));
    auto ship = crt::project(activity.shipX * game.w / 256, activity.shipY * game.h / 256, game.w, game.h);
    int cx = game.x + ship.x;
    int x = std::clamp(cx - 21 * unit, game.x, game.x + game.w - 43 * unit);
    int minY = game.y + game.h / 16 + unit, lastY = game.y + game.h;
    for (const auto &p : activity.popups) {
        int age = activity.tick - p.tick;
        if (!p.delta || age >= 64)
            continue;
        // Eased 16px rise in world coordinates, frozen with the simulation.
        double t = age / 64.;
        double lift = 16 * (2 * t - t * t);
        int y = game.y + ship.y - int(std::lround((19 + lift) * game.h / 256)) - 9 * unit;
        y = std::min(lastY - 11 * unit, std::max(minY, y));
        if (y < minY)
            y = lastY + 11 * unit;
        lastY = y;
        int alpha = int(std::lround(popAlpha(age) * 255));
        if (!alpha)
            continue;
        char text[16];
        snprintf(text, sizeof text, "RANK %+d", p.delta);
        // Composite each pixel once so the dark outline also fades evenly.
        B mask[9][43]{};
        auto mark = [&](int col, int j) {
            for (int dy = 0; dy < 3; dy++)
                for (int dx = 0; dx < 3; dx++)
                    if (!mask[j + dy][col + dx])
                        mask[j + dy][col + dx] = 1;
            mask[j + 1][col + 1] = 2;
        };
        if (lang::index)
            lang::paint(lang::dynamic(text),0,0,41,7,mark,true,12);
        else
            glyphsAt(text, [&](int n,int i,int j){mark(n*6+i,j);});
        for (int layer : {1, 2}) {
            U color = layer == 1 ? outline : rankChangeColor(p.delta);
            SDL_SetRenderDrawColor(renderer, color >> 16, (color >> 8) & 255, color & 255, alpha);
            SDL_Rect spans[9 * 22];
            int count = 0;
            for (int row = 0; row < 9; row++)
                for (int col = 0; col < 43;) {
                    int first = col;
                    while (col < 43 && mask[row][col] == layer)
                        ++col;
                    if (first == col) {
                        ++col;
                        continue;
                    }
                    spans[count++] = {x + first * unit, y + row * unit, (col - first) * unit, unit};
                }
            SDL_RenderFillRects(renderer, spans, count);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, blend);
}
} // namespace radar
