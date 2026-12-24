#pragma once
#include "field.h"

// Sector positions are world coordinates, relative to the same 64px
// origin as the radar. The 256px viewport intersects at most 3x3 cells.
namespace zones {
constexpr U red = 0xff3559, blue = 0x327fff, focus = 0x55e6e5;
constexpr U barrier = 0xff8052;
constexpr U solidColor = 0xffab56, fixedColor = 0x8caccc, movingColor = 0xe59aff;
constexpr U breakableColor = 0x9aff57;
constexpr U metalColor = 0xe1e6f4, gateColor = 0xff68ba, switchColor = 0xffda73;
inline U blend(U src, U tint, U alpha) {
    U a = 256 - alpha;
    return (((src & 0xff00ff) * a + (tint & 0xff00ff) * alpha) >> 8 & 0xff00ff) |
           (((src & 0x00ff00) * a + (tint & 0x00ff00) * alpha) >> 8 & 0x00ff00);
}
struct Overlay {
    int level, dx = 0, dy = 0;
    bool limits, switchesActive;
    field::Terrain terrain;
    int camX, camY;
    bool wave[3][3]{};
    Overlay(int amount = 0, int shipX = 0, int shipY = 0, bool bounded = false, field::Terrain hazards = {})
        : level(amount), limits(bounded), switchesActive(hazards.switchesActive()), terrain(hazards),
          camX(shipX - 128), camY(shipY - 128) {
        if (!level)
            return;
        // The camera is exactly one sector behind the ship on both axes.
        dx = field::grid(shipX) & 127;
        dy = field::grid(shipY) & 127;
        for (int j = 0; j < 3; ++j)
            for (int i = 0; i < 3; ++i)
                wave[j][i] = field::waves(field::record(shipX + 128 * (i - 1), shipY + 128 * (j - 1)));
    }
    U mark(U color, int x, int y, field::Material front) const {
        int u = x + (front ? terrain.layerX : terrain.camX);
        int v = y + (front ? terrain.layerY : terrain.camY);
        U tint = solidColor;
        if (terrain.stage == 1)
            tint = front == field::Gate ? gateColor
                   : front == field::Switch && switchesActive ? switchColor : metalColor;
        if (terrain.stage == 6)
            tint = front ? movingColor : fixedColor;
        if (front == field::Breakable)
            tint = breakableColor;
        // Outline exposed edges and material changes, never internal tile seams.
        auto same = [&](int i, int j) {
            return front ? terrain.front(i, j) == front : terrain.back(i, j);
        };
        int i = u & 7, j = v & 7;
        if ((i == 0 && !same(x - 1, y)) || (i == 7 && !same(x + 1, y)) ||
            (j == 0 && !same(x, y - 1)) || (j == 7 && !same(x, y + 1)))
            return tint;
        // A dark inner keyline keeps the edge legible on bright artwork.
        if ((i == 1 && !same(x - 2, y)) || (i == 6 && !same(x + 2, y)) ||
            (j == 1 && !same(x, y - 2)) || (j == 6 && !same(x, y + 2)))
            return blend(color, 0x100b1b, 202);
        if (front == field::Breakable) {
            // Crosshatch destructible terrain even when it touches a wall.
            bool mesh = ((u + v) & 7) == 0 || ((u - v) & 7) == 0;
            return mesh ? blend(color, tint, 170) : blend(color, 0x185023, 104);
        }
        return blend(color, tint, ((u + v) & 15) < 2 ? 92 : 24);
    }
    U paint(U color, int x, int y) const {
        if (limits) {
            // The camera is clamped, so the ship centre cannot fly into
            // the 128 pixels of scenery beyond either end of each axis.
            int wx = camX + x - 128, wy = camY + y - 128;
            int d = std::min({wx, wy, 2047 - wx, 2047 - wy});
            if (d == 0)
                return 0xffe6bc;
            if (d < 0) {
                if (d >= -5)
                    return ((wx + wy) & 7) < 4 ? barrier : 0x361c20;
                return blend(color, ((wx + wy) & 15) < 2 ? 0x9c4331 : 0x250e18, 124);
            }
            if (d < 6)
                return blend(color, barrier, (6 - d) * 24);
        }
        if (terrain) {
            auto front = terrain.front(x, y);
            if (front || terrain.back(x, y))
                return mark(color, x, y, front);
        }
        if (!level)
            return color;
        int u = x + dx, v = y + dy, col = u >> 7, row = v >> 7;
        bool active = wave[row][col];
        int i = u & 127, j = v & 127;
        int ex = std::min(i, 127 - i), ey = std::min(j, 127 - j);
        if (col == 1 && row == 1 && (ex == 0 || ey == 0) && std::max(ex, ey) < 12)
            return blend(color, focus, 208);
        // Keep the dashes fixed to the map, even as the camera wraps.
        if ((ex == 0 && (j & 15) < 9) || (ey == 0 && (i & 15) < 9))
            return blend(color, (i == 0 || j == 0) ? (active ? 0xff8790 : 0x8bcfff) : 0x08121d,
                         112 + level * 24);
        // A red wash on saturated blue water looks purple. Keep the terrain
        // contrast while reducing its chroma in the stronger modes.
        static constexpr U desaturate[] = {0, 56, 184, 214};
        U luma = ((color >> 16) * 77 + ((color >> 8) & 255) * 150 + (color & 255) * 29) >> 8;
        color = blend(color, luma * 0x010101, desaturate[level]);
        static constexpr U alpha[] = {0, 40, 76, 94};
        int edge = std::min(ex, ey);
        U opacity = (active ? alpha[level] : alpha[level] * 3 / 4) + std::max(0, 5 - edge) * 14;
        return blend(color, active ? red : blue, opacity);
    }
};
} // namespace zones
