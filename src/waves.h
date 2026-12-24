#pragma once
#include "field.h"
#include "video.h"

namespace waves {
// The four entries select initializers in $60000, not sprite numbers.
// Formations 12-14 and 20-22 share their main enemy art ($56426).
inline int family(int id) {
    if (id == 13 || id == 14)
        return 12;
    if (id == 21 || id == 22)
        return 20;
    return id;
}
struct Group {
    int ids[4]{}, count = 0;
    explicit Group(U record) {
        if (!field::waves(record))
            return;
        for (int i = 0; i < 4; i++) {
            int id = family(m[record + i]);
            if (id == 99)
                break;
            if (!id || id > 25)
                continue;
            if (std::find(ids, ids + count, id) == ids + count)
                ids[count++] = id;
        }
    }
};
// Representative poses read from the same pattern bank as $54E10.
// Each tile uses the palette and flip bits from byte +$14 of the object.
struct Picture {
    B image[48][48]{};
    int left = 48, top = 48, right = 0, bottom = 0;
    void tile(int x, int y, int index, int attr) {
        for (int j = 0; j < 16; ++j)
            for (int i = 0; i < 16; ++i) {
                int u = attr & 64 ? 15 - i : i, v = attr & 128 ? 15 - j : j;
                int pos = index * 128 + 4 * v + (u & 7) / 2 + (u & 8 ? 64 : 0);
                int color = (m[0xe08000 + pos] >> (u & 1 ? 0 : 4)) & 15;
                if (!color)
                    continue;
                image[y + j][x + i] = ((attr & 15) << 4) | color;
                left = std::min(left, x + i);
                right = std::max(right, x + i + 1);
                top = std::min(top, y + j);
                bottom = std::max(bottom, y + j + 1);
            }
    }
    void load(int id) {
        switch (family(id)) {
        case 1: {
            const int parts[] = {0x248, 0x249, 0x24a, 0x24b, 0x254, 0x24c, 0x24d, 0x24e, 0x24f};
            for (int i = 0; i < 9; ++i)
                tile(i % 3 * 16, i / 3 * 16, parts[i], 10);
            break;
        }
        case 2:
            tile(0, 0, 0x187, 8);
            break;
        case 3:
            tile(0, 0, 0x19c, 15);
            break;
        case 5:
            tile(0, 0, 0x1fa, 0x4a);
            tile(2, 20, 0x1fe, 10);
            break;
        case 7:
            tile(0, 0, 0x198, 8);
            break;
        case 8:
            tile(0, 0, 0x29c, 14);
            tile(16, 0, 0x240, 14);
            tile(32, 0, 0x28c, 14);
            break;
        case 9:
            tile(0, 0, 0x1e8, 9);
            tile(16, 0, 0x1e9, 9);
            tile(0, 16, 0x1f0, 9);
            tile(16, 16, 0x1f1, 9);
            break;
        case 11:
            tile(3, 0, 0x235, 11);
            tile(0, 24, 0x235, 11);
            tile(2, 12, 0x234, 11);
            break;
        case 12:
            tile(0, 0, 0x11d, 9);
            break;
        case 15:
            tile(0, 0, 0x13d, 11);
            break;
        case 16:
            tile(0, 0, 0x23c, 0x48);
            break;
        case 20:
            tile(0, 0, 0x180, 0x89);
            break;
        case 25:
            tile(0, 0, 0x22c, 10);
            break;
        }
    }
    template <class Plot> void paint(int cx, int cy, int size, const U *colors, Plot put) const {
        int w = right - left, h = bottom - top;
        if (w <= 0 || h <= 0)
            return;
        int longest = std::max(w, h);
        int width = std::max(1, (w * size + longest / 2) / longest),
            height = std::max(1, (h * size + longest / 2) / longest);
        // Keep narrow bright details when reducing multi-sprite enemies.
        for (int j = 0; j < height; j++)
            for (int i = 0; i < width; i++) {
                int x0 = i * w / width, y0 = j * h / height;
                int x1 = std::max(x0 + 1, (i + 1) * w / width), y1 = std::max(y0 + 1, (j + 1) * h / height);
                U rr = 0, gg = 0, bb = 0;
                int n = 0;
                for (int y = y0; y < y1; y++)
                    for (int x = x0; x < x1; x++) {
                        int color = image[top + y][left + x];
                        if (!color)
                            continue;
                        U rgb = colors[color];
                        rr += rgb >> 16;
                        gg += rgb >> 8 & 255;
                        bb += rgb & 255;
                        ++n;
                    }
                if (n)
                    put(cx - width / 2 + i, cy - height / 2 + j, (rr / n << 16) | (gg / n << 8) | bb / n);
            }
    }
};
struct Atlas {
    Picture pictures[26];
    U colors[256];
    Atlas() {
        for (int i = 1; i <= 25; ++i)
            if (i == family(i))
                pictures[i].load(i);
        for (int i = 0; i < 256; ++i)
            colors[i] = rgb(rw(0xe82200 + 2 * i));
    }
};
} // namespace waves
