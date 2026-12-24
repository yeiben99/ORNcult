#pragma once
#include "core.h"
#include "zones.h"
constexpr int W = 256, H = 256;
U pixels[H][W];
int sprites[H][W];

static U rgb(U word) {
    auto component = [&](int bit) { return (((word >> bit) & 31) * 2 + (word & 1)) * 255 / 63; };
    return component(6) << 16 | component(11) << 8 | component(1);
}
static int pattern(int t, int x, int y, int size) {
    if (t & 0x4000)
        x = size - 1 - x;
    if (t & 0x8000)
        y = size - 1 - y;
    int pos = (t & 255) * (size == 8 ? 32 : 128) + 4 * y + (x & 7) / 2 + (x & 8 ? 64 : 0);
    int i = m[0xeb8000 + pos] >> (x % 2 ? 0 : 4) & 15;
    return i ? i + (t >> 4 & 240) : 0;
}
// Hardware text overlay: the game puts the score/lives/logo on lines 0..15
// and the weapon slots on 248..255. Leave messages and playfield untouched.
U hudInk[24][256];
void draw(bool extract = false, const zones::Overlay &overlay = {}, int maskTop = 0, int maskBottom = 0) {
    U colors[512];
    for (int i = 0; i < 512; i++)
        colors[i] = rgb(rw(0xe82000 + 2 * i));
    int c = m[0xe82601], pri = m[0xe82500], bg = m[0xeb0809], size = (m[0xeb0811] & 3) ? 16 : 8;
    memset(sprites, 0, sizeof sprites);
    if (c & 64)
        for (int j = 127; j >= 0; --j) {
            int a = 0xeb0000 + 8 * j, p = m[a + 7] & 3;
            if (!p)
                continue;
            int sx = (rw(a) & 1023) - 16, sy = (rw(a + 2) & 1023) - 16, t = rw(a + 4);
            for (int y = std::max(0, -sy); y < 16 && y + sy < H; y++)
                for (int x = std::max(0, -sx); x < 16 && x + sx < W; x++) {
                    int i = pattern(t, x, y, 16);
                    if (i)
                        sprites[sy + y][sx + x] = (p << 8) | i;
                }
        }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int txt = 0;
            if ((c & 32) && (y < maskTop || y >= maskBottom)) {
                int tx = (x + rw(0xe80014)) & 1023, ty = (y + rw(0xe80016)) & 1023;
                int a = 0xe00000 + ty * 128 + tx / 8;
                for (int i = 0; i < 4; i++)
                    txt |= ((m[a + 0x20000 * i] >> (7 - tx % 8)) & 1) << i;
            }
            if (extract && (y < 16 || y >= 248)) {
                hudInk[y < 16 ? y : y - 232][x] = txt ? colors[256 + txt] : 0;
                txt = 0;
            }
            int s = sprites[y][x];
            if ((c & 64) && (bg & 1) && s < 0x300) {
                int bx = (x + rw(0xeb0800)) & (size * 64 - 1), by = (y + rw(0xeb0802)) & (size * 64 - 1);
                int t = rw((bg & 6 ? 0xebe000 : 0xebc000) + 2 * (by / size * 64 + bx / size));
                int v = pattern(t, bx % size, by % size, size);
                if (v)
                    s = v;
            }
            bool sprite = (s >> 8) != 0;
            s &= 255;
            int g = 0;
            for (int i = 0; i < 4 && !g; i += 2)
                if (c & (1 << i)) {
                    int l = (m[0xe82501] >> (2 * i)) & 3;
                    int sx = (x + rw(0xe80018 + 4 * l)) & 511, sy = (y + rw(0xe8001a + 4 * l)) & 511;
                    g = m[0xc00001 + sy * 1024 + sx * 2 + 0x80000 * (l / 2)];
                }
            U col = colors[g];
            int best = g ? pri & 3 : 4;
            int sp = std::min(2, pri >> 4 & 3);
            if (s && sp <= best) {
                best = sp;
                col = colors[256 + s];
            }
            // Tint only the scenery, before text, CRT sampling and port guides.
            if ((overlay.level || overlay.limits || overlay.terrain) && !(sprite && sp <= best))
                col = overlay.paint(col, x, y);
            if (txt && (pri >> 2 & 3) <= best)
                col = colors[256 + txt];
            pixels[y][x] = col;
        }
}
void screenshot(const char *path) {
    draw();
    auto s = SDL_CreateRGBSurfaceWithFormatFrom(pixels, W, H, 32, W * 4, SDL_PIXELFORMAT_RGB888);
    if (!s || SDL_SaveBMP(s, path))
        stop("screenshot");
    SDL_FreeSurface(s);
}
