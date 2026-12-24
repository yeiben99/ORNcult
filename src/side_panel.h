#pragma once
namespace radar {
void meters(int y) {
    char s[32];
    // The score and rank cards keep the same baseline on both routes.
    if (prefs::nextLife) {
        auto e = rewards::nextLife();
        int w = prefs::rank ? 314 : 544;
        box(16, y, w, 54, card);
        constexpr int ship[] = {0x010, 0x010, 0x038, 0x038, 0x07c, 0x0ee, 0x1ff, 0x1bb, 0x111};
        for (int j = 0; j < 9; ++j)
            for (int i = 0; i < 9; ++i)
                if (ship[j] & (1 << i))
                    box(29 + 2 * i, y + 11 + 2 * j, 2, 2, rose);
        label(58, y + 13, "1-UP IN", ink);
        if (e.points >= 1000)
            snprintf(s, sizeof s, "%d,%03d", e.points / 1000, e.points % 1000);
        else
            snprintf(s, sizeof s, "%d", e.points);
        heading(16 + w - 57 - 18 * int(strlen(s)), y + 9, s, rose);
        right(16 + w - 14, y + 13, "PTS", sub);
        box(30, y + 38, w - 28, 6, edge);
        box(30, y + 38, (w - 28) * std::clamp(e.interval - e.points, 0, e.interval) / e.interval, 6, rose);
    }
    if (prefs::rank) {
        int x = prefs::nextLife ? 340 : 16;
        int rank = std::clamp(field::rank(), 0, 7);
        U col = rank < 3 ? cyan : rank < 6 ? amber : waveRed;
        box(x, y, 560 - x, 54, card);
        label(x + 14, y + 13, "RANK", ink);
        snprintf(s, sizeof s, "%d/7", rank);
        heading(495, y + 9, s, col);
        int pitch = (550 - x - 14) / 7;
        for (int k = 0; k < 7; k++)
            box(x + 14 + k * pitch, y + 36, pitch - 4, 9, k < rank ? col : edge);
    }
}
inline bool carrierEvent(U a) { return m[a + 4] >= 0x70 && m[a + 4] <= 0x79; }
inline U itemColor(int id) { return id == 9 ? rose : id >= 6 ? lime : hot; }
void progressPanel(int y, const flight::Route &r) {
    char text[24];
    label(16, y + 5, "STAGE PROGRESS", ink);
    snprintf(text, sizeof text, "%d%%", r.percent());
    heading(563 - 18 * int(strlen(text)), y + 1, text, cyan);
    if (!r.end)
        return;
    box(16, y + 39, 544, 8, edge);
    int w = std::min(r.position, r.end) * 544 / r.end;
    box(16, y + 39, w, 8, cyan);
    for (int k = 1; k < 10; ++k)
        box(16 + 544 * k / 10, y + 48, 1, k == 5 ? 7 : 4, faded);
    if (prefs::forecasts)
        for (U a = rl(0x56faa); a >= 0x78000 && a < 0x79000 && m[a + 4]; a += 8)
            if (carrierEvent(a) && int(rw(a)) * 32 < r.end)
                box(16 + int(rw(a)) * 32 * 540 / r.end, y + 30, 4, 6, itemColor(m[a + 4] - 0x70));
    for (int i = 0; i < 7; ++i)
        box(16 + std::clamp(w, 6, 537) - i, y + 51 + i, 2 * i + 1, 1, amber);
}
void brackets(int x, int y, int w, int h, U c) {
    for (int i : {0, 1})
        for (int j : {0, 1}) {
            box(x + i * (w - 12), y + j * (h - 2), 12, 2, c);
            box(x + i * (w - 2), y + j * (h - 12), 2, 12, c);
        }
}
void sideMap(int y, const flight::Route &r) {
    // At 1:2 the window covers 4.25 screens, with most of it ahead.
    const int stride = 1 << (3 - prefs::sideMap), span = 256 / stride;
    const int left = (544 - span) / 4, top = (264 - span) / 2;
    const int cam = r.position / 4;
    const int origin = cam - left * stride;
    box(15, y - 1, 546, 266, edge);
    U colors[256];
    for (int k = 0; k < 256; ++k)
        colors[k] = rgb(rw(0xe82200 + k * 2));
    // $54C12 streams this column-major foreground into BG0. Read ahead
    // directly from the same mutable map (including broken blocks).
    for (int j = 0; j < 264; ++j) {
        int v = (j - top) * stride;
        for (int i = 0; i < 544; ++i) {
            int u = origin + i * stride;
            U color = (u % 32 == 0 || v % 32 == 0) ? 0x132b3b : 0x091825;
            if (u >= 0 && u < std::min(16384, r.end / 4 + 256) && v >= 0 && v < 256) {
                int tile = m[0xc0000 + (u / 8) * 32 + v / 8];
                int attr = tile | m[0x7d400 + tile / 4] << 8;
                int index = pattern(attr, u & 7, v & 7, 8);
                if (index)
                    color = colors[index];
                if (tile > 0x29) // same passability test as $55320
                    color = zones::blend(color, 0x55c5f6, index ? 52 : 100);
                if (i >= left && i < left + span)
                    color = zones::blend(color, cyan, 20);
            }
            panel[y + j][16 + i] = color;
        }
    }
    brackets(16 + left, y + top, span, span, ink);
    auto marker = [&](int dx, int dy, int id, bool live) {
        if (id < 0 || id >= 10)
            return;
        int x = left + dx / stride, yy = top + dy / stride;
        if (x < 12 || x > 531 || yy < 12 || yy > 251)
            return;
        static const char *codes[] = {"L", "M", "W", "A", "SW", "H", "S", "OR", "IV", "1+"};
        U c = live ? cyan : itemColor(id);
        box(16 + x - 12, y + yy - 11, 25, 23, outline);
        box(16 + x - 10, y + yy - 9, 21, 19, c);
        int start = 16 + x - (strlen(codes[id]) > 1 ? 8 : 5);
        glyphsAt(codes[id], [&](int n, int i, int j) {
            int scale = strlen(codes[id]) > 1 ? 1 : 2;
            box(start + 10 * n + scale * i, y + yy - 7 + 2 * j, scale, 2, deep);
        });
    };
    if (prefs::forecasts) {
        for (U a = rl(0x56faa); a >= 0x78000 && a < 0x79000 && m[a + 4]; a += 8) {
            int dx = int(rw(a)) * 8 - cam;
            if (dx > 544 * stride)
                break;
            if (carrierEvent(a))
                marker(dx + int(m[a + 2]) * 8 - 104, int(m[a + 3]) * 8 - 16, m[a + 4] - 0x70, false);
        }
        for (auto &h : pickups::guide.hints)
            if (h.live && h.kind != pickups::Soon) {
                int tile = h.tile - 0x5b1;
                marker(h.x, h.y, tile < 6 ? tile : tile - 2, true);
            }
    }
    int sx = 16 + left + std::clamp(activity.shipX, 0, 255) / stride;
    int sy = y + top + std::clamp(activity.shipY, 0, 255) / stride;
    for (int j = -7; j <= 7; ++j)
        for (int i = -7; i <= 7; ++i) {
            int d = i * i + j * j;
            if (d <= 49 && sy + j >= y && sy + j < y + 264)
                panel[sy + j][sx + i] = d <= 6 ? 0xffffff : d <= 25 ? amber : outline;
        }
    keycap(444, y + 275, 44, 26, "RT");
    right(560, y + 281, "ZOOM", sub);
}
// Reserve at most 64px so the map, progress, next pickup and all three
// history lines still fit while fighting both ships at once.
int midbossPanel(int y, const flight::Midbosses &group) {
    bool pair = group.count == 2;
    int width = pair ? 266 : 544;
    for (int i = 0; i < group.count; ++i) {
        const auto &ship = group.ships[i];
        int x = 16 + i * 278;
        box(x, y, width, 52, card);
        char text[24];
        if (pair)
            label(x + 12, y + 10, i ? "RIGHT" : "LEFT", hot);
        else {
            snprintf(text, sizeof text, "%d%%", (100 * ship.hp + ship.max - 1) / ship.max);
            heading(x + 12, y + 6, text, ink);
        }
        snprintf(text, sizeof text, "%d / %d HP", ship.hp, ship.max);
        right(x + width - 12, y + 10, text, ink);
        int span = width - 24;
        box(x + 12, y + 32, span, 10, edge);
        box(x + 12, y + 32, (span * ship.hp + ship.max - 1) / ship.max, 10, rose);
        for (int n = 1; n < 10; ++n)
            box(x + 12 + span * n / 10, y + 32, 2, 10, card);
    }
    return y + 64;
}
int bossPanel(int y, flight::Boss b) {
    char text[32];
    if (!b.max) {
        box(16, y, 544, 68, card);
        heading(228, y + 24, "CLEARED", lime);
        return y + 80;
    }
    bool shield = b.upper >= 0;
    box(16, y, 544, shield ? 204 : 112, card);
    label(34, y + 19, shield ? "CORE SHIELDED" : b.phase, hot);
    snprintf(text, sizeof text, "%d%%", (100 * b.hp + b.max - 1) / b.max);
    heading(545 - 18 * int(strlen(text)), y + 15, text, ink);
    auto bar = [&](int dy, const char *name, int hp, int max, U color) {
        label(34, y + dy, name, sub);
        snprintf(text, sizeof text, "%d / %d HP", hp, max);
        right(542, y + dy, text, ink);
        box(34, y + dy + 25, 508, 15, edge);
        box(34, y + dy + 25, (508 * hp + max - 1) / max, 15, color);
        for (int n = 1; n < 10; ++n)
            box(34 + 508 * n / 10, y + dy + 25, 2, 15, card);
    };
    if (shield) {
        bar(63, "UPPER TURRET", b.upper, 101, amber);
        bar(132, "LOWER TURRET", b.lower, 101, amber);
        return y + 216;
    }
    bar(51, "ENERGY", b.hp, b.max, rose);
    return y + 124;
}
} // namespace radar
