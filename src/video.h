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
// Both 256-colour pages use paired 4-bit scroll registers. TFII writes the
// same coordinates to both halves. Stages 4 and 10 swap pages ($E4 to $4E).
struct GraphicsPage {
    int base, dx, dy;
    GraphicsPage(int slot) {
        const int page = (m[0xe82501] >> (slot * 4)) & 3;
        base = 0xc00001 + (page / 2) * 0x80000;
        dx = rw(0xe80018 + 4 * page);
        dy = rw(0xe8001a + 4 * page);
    }
    int pixel(int x, int y) const {
        return m[base + ((y + dy) & 511) * 1024 + ((x + dx) & 511) * 2];
    }
};

// X68000 GRB555I. Average the five-bit components before expanding to
// RGB888. The low intensity bit comes from the back colour alone.
static U halfColor(U front, U back) {
    U mixed = back & 1;
    for (int bit : {1, 6, 11}) {
        U sum = ((front >> bit) & 31) + ((back >> bit) & 31);
        mixed |= (sum / 2) << bit;
    }
    return mixed;
}

// Hardware text overlay: the game puts the score/lives/logo on lines 0..15
// and the weapon slots on 248..255. Leave messages and playfield untouched.
U hudInk[24][256];
void draw(bool extract = false, const zones::Overlay &overlay = {}, int maskTop = 0, int maskBottom = 0) {
    U palette[512], colors[512];
    for (int i = 0; i < 512; i++) {
        palette[i] = rw(0xe82000 + 2 * i);
        colors[i] = rgb(palette[i]);
    }
    const GraphicsPage front(0), back(1);
    // VC R3 $9E6F during gameplay. The intro, title and credits
    // use ordinary palette indices, including odd ones.
    const bool blendPages = (m[0xe82600] & 0x5f) == 0x1e && m[0xe82401] == 1;
    int c = m[0xe82601], bg = m[0xeb0809], size = (m[0xeb0811] & 3) ? 16 : 8;
    // The map clears DISP while replacing sprite patterns and BG tiles.
    // VC R3 still enables this plane during both transitions.
    const bool showSprites = (c & 64) && (m[0xeb0808] & 2);
    memset(sprites, 0, sizeof sprites);
    if (showSprites)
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
            if (showSprites && (bg & 1) && s < 0x300) {
                int bx = (x + rw(0xeb0800)) & (size * 64 - 1), by = (y + rw(0xeb0802)) & (size * 64 - 1);
                int t = rw((bg & 6 ? 0xebe000 : 0xebc000) + 2 * (by / size * 64 + bx / size));
                int v = pattern(t, bx % size, by % size, size);
                if (v)
                    s = v;
                else if (!s)
                    s = (t >> 4) & 240; // BG palette bank with pen zero
            }
            bool sprite = (s >> 8) != 0;
            s &= 255;
            int g = (c & 3) ? front.pixel(x, y) : 0;
            U col;
            if (!g) {
                int b = (c & 12) ? back.pixel(x, y) : 0;
                col = colors[blendPages ? b & ~1 : b];
            } else if (blendPages && (g & 1)) {
                // In XHPG, 1 selects palette 0. Higher odd indices mark
                // translucent pixels, selecting an even/odd palette pair.
                col = g == 1 ? colors[0] : rgb(halfColor(palette[g - 1], palette[back.pixel(x, y) | 1]));
            } else {
                col = colors[g];
            }
            // Both VC priorities used by TFII ($12 and $32) are text,
            // sprite/BG, graphics. A zero colour in the winning overlay
            // lets graphics through, even for a nonzero pen.
            int ink = txt ? txt : s;
            bool visible = palette[256 + ink] != 0;
            if (visible)
                col = colors[256 + ink];
            if ((overlay.level || overlay.limits || overlay.terrain) && !(visible && (txt || sprite)))
                col = overlay.paint(col, x, y);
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
