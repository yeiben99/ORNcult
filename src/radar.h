#pragma once
#include "settings.h"
#include "controls.h"
#include "waves.h"
#include "tracker.h"
#include "flight.h"
#include <cmath>

namespace radar {
constexpr int PW = 576, PH = 800;
constexpr U deep = 0x07121c, edge = 0x345268, sub = 0x94b6c8, cyan = 0x55e6e5, ink = 0xe6f4f6,
            amber = 0xffac47, hot = 0xffda73, outline = 0x080e17;
constexpr U steel = zones::metalColor, magenta = zones::gateColor, lime = 0x75edab, rose = 0xff7995;
U panel[PH][PW];
struct Target {
    int dx, dy, id;
    int hp = 0, maxHp = 0;
    // Port display scale, independent of the window and minimap zoom.
    int meters() const { return int(std::lround(std::hypot(dx, dy))); }
    char letter() const { return id == 4 ? 'F' : char('A' + id); }
};
struct Scene {
    int x, y, stage, count = 0, nearest = -1, focus = -1;
    Target targets[4];
    bool bounded = false;
    field::Terrain terrain;
};
inline int delta(int v) { return ((v + 1024) & 2047) - 1024; }
Scene locate() {
    // The map's LOCATION readout is the camera origin. The ship is at
    // (128,128). A DEFENSER is a 3x3 group of 16px sprites at an 8px cell.
    Scene s{};
    s.x = (rw(0x7000) >> 5) + 128;
    s.y = (rw(0x7002) >> 5) + 128;
    s.stage = rw(0x704a);
    s.bounded = field::bounded();
    // The camera may already be advancing the next frame. Keep the same
    // vblank sample as the hitbox view, including during rewind.
    const auto &f = hitboxes::current;
    if (!rw(0x7120) && !f.side && f.stage == s.stage && f.section == nav.section)
        s.terrain = f.terrain();
    if (s.bounded) {
        nav.locked = -1;
        // The 20 sprites created at $631D6 span [-16,48) x [0,112).
        // Use the centre of the structure, not the top-left root sprite.
        for (U a = 0x78800; a < 0x79000; a += 8) {
            if (m[a + 2] != 0x1e)
                continue;
            int counter = m[a + 3];
            for (U p = 0x81800; p < 0x82000; p += 64)
                if ((m[p] == 0xff || m[p] == 0xfc) && rw(p + 2) == 0x1d && rl(p + 52) == a) {
                    counter = rw(p + 12);
                    break;
                }
            int hp = rw(0x716c) ? 0 : std::clamp(counter - field::coreThreshold + 1, 0, field::coreMax);
            s.targets[0] = {m[a] * 8 + 16 - s.x, m[a + 1] * 8 + 56 - s.y, 4, hp, field::coreMax};
            s.nearest = s.focus = 0;
            s.count = 1;
            break;
        }
        return s;
    }
    s.x &= 2047;
    s.y &= 2047;
    int best = INT32_MAX;
    for (int a = 0x78800; a < 0x79000 && s.count < 4; a += 8) {
        if (m[a + 2] != 0x10)
            continue; // same live list as $52BCE
        int dx = delta(m[a] * 8 + 24 - s.x), dy = delta(m[a + 1] * 8 + 24 - s.y);
        // $55D92/$55E76 kill on borrow, so zero still needs one hit.
        // $566C8 updates the record only when the root leaves the screen.
        int hp = m[a + 3] + 1;
        for (int p = 0x81800; p < 0x82000; p += 64) {
            if ((m[p] != 0xff && m[p] != 0xfc) || rw(p + 2) != 15 || rl(p + 52) != U(a))
                continue;
            hp = std::max(0, int16_t(rw(p + 12)) + 1);
            // Scroll can already be ahead of the displayed 3x3 DEFENSER.
            int sprite = 0xeb0000 + (p - 0x80000) / 8;
            int x = int(rw(sprite)) + 8 - 128, y = int(rw(sprite + 2)) + 8 - 128;
            if (rw(sprite + 6) && abs(x - dx) <= 8 && abs(y - dy) <= 8) {
                dx = x;
                dy = y;
            }
            break;
        }
        int dist = dx * dx + dy * dy;
        if (dist < best) {
            best = dist;
            s.nearest = s.count;
        }
        auto slot = std::find(std::begin(nav.records), std::end(nav.records), a);
        const int id = slot == std::end(nav.records) ? s.count : int(slot - nav.records);
        if (id == nav.locked)
            s.focus = s.count;
        s.targets[s.count++] = {dx, dy, id, hp, std::max(hp, nav.maxHp[id])};
    }
    if (s.focus < 0) {
        nav.locked = -1;
        s.focus = s.nearest;
    }
    return s;
}
bool visible() {
    return nav.enabled && nav.overhead && prefs::playing() && !rw(0x7120) && rw(0x704a) >= 1 &&
           rw(0x704a) <= 6 && rw(0x716a) <= 4;
}

void selectBase(int id = -1) {
    if (!visible() || field::bounded())
        return;
    auto s = locate();
    for (int i = 0; i < s.count; ++i) {
        int next = s.targets[i].id;
        if (id < 0 ? next > nav.locked : next == id) {
            nav.locked = next == nav.locked ? -1 : next;
            return;
        }
    }
    if (id < 0)
        nav.locked = -1;
}
bool mapShown() { return prefs::mapMode && visible(); }
bool wallsShown() { return mapShown() && prefs::mapMode >= 2 && prefs::walls; }
bool gatesShown() { return wallsShown() && rw(0x704a) == 1; }
bool finalWallsShown() { return wallsShown() && rw(0x704a) == 6; }
bool flightShown() { return nav.lateral && rw(0x7120) && (prefs::sideMap || prefs::stageInfo); }
inline bool protectedNow() {
    return nav.enabled && prefs::playing() && !cheats::protectedShip() && activity.protectionWidth(1);
}
inline U protectionColor() { return rw(0x7168) * ticks <= clockHz ? amber : cyan; }
bool statusVisible() {
    return nav.enabled && prefs::playing() && prefs::side != 2 &&
           (mapShown() || flightShown() || (field::bounded() && prefs::stageInfo) ||
            prefs::nextLife || prefs::forecasts || prefs::rank ||
            prefs::history || (prefs::panelProtection && protectedNow()));
}
inline void box(int x, int y, int w, int h, U c) {
    for (int j = y; j < y + h; ++j)
        std::fill_n(panel[j] + x, w, c);
}
inline void keycap(int x,int y,int w,int h,lang::S name) {
    controls::keycap(x,y,w,h,name,box);
}
template <class F> void glyphsAt(const char *text, F dot) {
    static constexpr char chars[] = "0123456789ABDEGRSTCFHIJKLMNOPQUVWXYZ/-+m%,.?";
    static constexpr B glyphs[][7] = {
        {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},      {14, 17, 1, 2, 4, 8, 31},
        {30, 1, 1, 14, 1, 1, 30},     {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
        {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},       {14, 17, 17, 14, 17, 17, 14},
        {14, 17, 17, 15, 1, 1, 14},   {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
        {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {14, 17, 16, 23, 17, 17, 14},
        {30, 17, 17, 30, 20, 18, 17}, {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},
        {15, 16, 16, 16, 16, 16, 15}, {31, 16, 16, 30, 16, 16, 16}, {17, 17, 17, 31, 17, 17, 17},
        {14, 4, 4, 4, 4, 4, 14},      {7, 2, 2, 2, 2, 18, 12},      {17, 18, 20, 24, 20, 18, 17},
        {16, 16, 16, 16, 16, 16, 31}, {17, 27, 21, 21, 17, 17, 17}, {17, 25, 25, 21, 19, 19, 17},
        {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13},
        {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 27, 17},
        {17, 17, 10, 4, 10, 17, 17},  {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},
        {1, 1, 2, 4, 8, 16, 16},      {0, 0, 0, 31, 0, 0, 0},       {0, 4, 4, 31, 4, 4, 0},
        {0, 0, 26, 21, 21, 21, 21},   {25, 26, 2, 4, 8, 11, 19},    {0, 0, 0, 0, 0, 4, 8},
        {0, 0, 0, 0, 0, 6, 6}, {14, 17, 1, 2, 4, 0, 4}};
    static_assert(sizeof(chars) - 1 == std::size(glyphs));
    for (int n = 0; *text; ++text, ++n) {
        auto p = strchr(chars, *text);
        if (!p)
            continue;
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 5; i++)
                if (glyphs[p - chars][j] & (16 >> i))
                    dot(n, i, j);
    }
}
bool localized(int x, int y, const char *s, U color, int size, int align = 0, int available = 0) {
    if (!lang::index || !*s || !s[1] || !strpbrk(s,"ABCDEFGHIJKLMNOPQRSTUVWXYZ"))
        return false;
    std::string t = lang::dynamic(s);
    if (t == s)
        return false;
    int step = size == 2 ? 13 : 18;
    int h = (lang::asian() ? 9 : 11) * size;
    int w = available ? available : std::max(4, int(strlen(s))) * step;
    w = std::min(w, lang::units(t) * h / 12);
    x -= align == 1 ? w / 2 : align == 2 ? w : 0;
    lang::paint(t, x, y + (size * 7 - h) / 2, w, h, [=](int i,int j) {
        if (unsigned(i) < PW && unsigned(j) < PH) panel[j][i] = color;
    });
    return true;
}
void label(int x, int y, const char *text, U c) {
    if (localized(x,y,text,c,2)) return;
    glyphsAt(text, [&](int n, int i, int j) { box(x + 13 * n + 2 * i, y + 2 * j, 2, 2, c); });
}
// Distance to a pair of line segments in the arrow's local frame.
// Coverage is evaluated in output pixels, including at diagonal headings.
U chevron(double u, double v, double scale, bool twin, bool main) {
    auto stroke = [&](double tip) {
        double x = tip - u, y = std::abs(v);
        double t = std::clamp((x + y) * 0.5, 0., 5.);
        return std::hypot(x - t, y - t);
    };
    double a = stroke(twin ? 5.5 : 2.5), b = twin ? stroke(-.5) : 100;
    double d = std::min(a, b);
    auto coverage = [&](double radius) { return std::clamp((radius - d) * scale + .5, 0., 1.); };
    double alpha = coverage(2.45), fill = coverage(1.25);
    if (!alpha)
        return 0;
    U fg = main ? (a < b ? hot : amber) : 0xb8edff;
    U pixel = U(std::lround(255 * alpha)) << 24;
    for (int shift : {0, 8, 16}) {
        double back = (outline >> shift) & 255;
        pixel |= U(back + (((fg >> shift) & 255) - back) * fill / alpha) << shift;
    }
    return pixel;
}
void radarArrow(int x, int y, double nx, double ny) {
    for (int j = -9; j <= 9; j++)
        for (int i = -9; i <= 9; i++) {
            U px = chevron(i * nx + j * ny, j * nx - i * ny, 1, false, true);
            int a = px >> 24;
            if (!a)
                continue;
            U &c = panel[y + j][x + i], rgb = 0;
            for (int shift : {0, 8, 16})
                rgb |= ((((px >> shift) & 255) * a + ((c >> shift) & 255) * (255 - a)) / 255) << shift;
            c = rgb;
        }
}
constexpr int L = 16, T = 112, Map = 384, Mid = 192;
constexpr U faded = 0x7897ad, waveRed = 0xff9082, chill = 0xb8edff, card = 0x102536;
using zones::fixedColor;
using zones::movingColor;
void right(int end, int y, const char *text, U c) {
    if (!localized(end,y,text,c,2,2)) label(end + 3 - 13 * int(strlen(text)), y, text, c);
}
void center(int x, int y, const char *text, U c) {
    if (!localized(x,y,text,c,2,1)) label(x - (13 * int(strlen(text)) - 3) / 2, y, text, c);
}
void heading(int x, int y, const char *text, U c) {
    if (localized(x,y,text,c,3)) return;
    glyphsAt(text, [&](int n, int i, int j) { box(x + 18 * n + i * 3, y + j * 3, 3, 3, c); });
}
constexpr U rankChangeColor(int change) { return change > 0 ? 0xff5555 : 0xffffff; }
void protectionMeter(int x, int y) {
    if (!prefs::panelProtection || !protectedNow())
        return;
    U c = protectionColor();
    center(x + 64, y, "INVINCIBLE", c);
    box(x, y + 19, 128, 6, edge);
    box(x, y + 19, activity.protectionWidth(128), 6, c);
}
void historyPanel(int y) {
    char str[48];
    label(16, y + 3, "RECENT EVENTS", cyan);
    if (activity.lines[0].delta || activity.lines[1].delta || activity.lines[2].delta)
        right(560, y + 3, "RANK CHANGE", sub);
    const int slide = std::max(0, 4 - (activity.tick - activity.lines[0].tick));
    for (int i = 0; i < 3; i++) {
        const auto &e = activity.lines[i];
        if (!e.name)
            continue;
        int top = y + 26 + 27 * i - slide;
        U tint = e.kind == Activity::Loss                                 ? waveRed
                 : (e.kind == Activity::Life || e.kind == Activity::Base) ? hot
                 : e.kind == Activity::Change                             ? rankChangeColor(e.delta)
                                                                          : cyan;
        box(16, top, 544, 24, i ? 0x0d1d2b : 0x163146);
        box(16, top, 4, 24, tint);
        int cy = top + 12;
        if (e.kind == Activity::Item)
            snprintf(str, sizeof str, "PICKED UP %s", e.name);
        else if (e.kind == Activity::Life)
            strcpy(str, strstr(e.name, "SCORE") ? "EXTRA LIFE FROM SCORE" : "PICKED UP 1UP");
        else if (e.kind == Activity::Loss)
            strcpy(str, "LIFE LOST");
        else if (e.newStage)
            snprintf(str, sizeof str, "STAGE %02d %s", e.newStage, e.name);
        else
            snprintf(str, sizeof str, "%s", e.name);
        // Match the gold base tag on the radar.
        if (e.kind == Activity::Item) {
            box(40, cy - 8, 5, 17, tint);
            box(34, cy - 2, 17, 5, tint);
        } else if (e.kind == Activity::Base) {
            for (int j = -9; j <= 9; j++) {
                int r = 9 - abs(j);
                box(42 - r, cy + j, 2 * r + 1, 1, tint);
                if (r >= 4)
                    box(45 - r, cy + j, 2 * r - 5, 1, deep);
            }
        } else if (e.kind == Activity::Life || e.kind == Activity::Loss) {
            for (int j = 0; j < 9; ++j) {
                int r = j < 4 ? 1 : j - 2;
                box(41 - r, cy - 8 + 2 * j, 2 * r + 2, 2, tint);
            }
            box(40, cy + 6, 4, 4, deep);
        } else
            for (int dx = -8; dx <= 8; dx++)
                box(42 + dx, cy + (e.delta > 0 ? -6 + abs(dx) : 2 - abs(dx)), 1, 4, tint);
        label(65, top + 5, str, i ? 0xc1d4df : ink);
        if (e.delta) {
            snprintf(str, sizeof str, "%+d", e.delta);
            box(472, top, 80, 24, e.delta > 0 ? 0x411921 : 0x344452);
            center(512, top + 5, str, rankChangeColor(e.delta));
        }
    }
}
// Round up to the next tenth so an open gate never reads 0.0 seconds.
constexpr int gateTenths(int remaining) {
    return int((int64_t(remaining) * ticks * 10 + clockHz - 1) / clockHz);
}
void gateInfo(int y) {
    char text[32];
    int timer = field::gateTimer(), hits = field::hitsLeft();
    U c = timer ? lime : magenta;
    box(16, y, 544, 44, timer ? 0x10312c : 0x291e32);
    auto word=[&](int x,const char *s,int width,U color){
        if(!localized(x,y+10,s,color,2,0,width))label(x,y+10,s,color);
    };
    word(30,"GATE",86,ink);
    box(124, y + 16, 15, 3, sub);
    word(154,timer?"OPEN":"CLOSED",138,c);
    if (timer) {
        int t = gateTenths(timer);
        snprintf(text, sizeof text, "%d.%d", t / 10, t % 10);
        heading(432 - 18 * int(strlen(text)), y + 7, text, lime);
        right(548, y + 10, "SEC LEFT", ink);
    } else {
        snprintf(text, sizeof text, "%d HIT%s LEFT", hits, hits == 1 ? "" : "S");
        int width=13*int(strlen(text));
        if(lang::index)
            width=std::min(208,lang::units(lang::dynamic(text))*(lang::asian()?18:22)/12);
        if(!localized(548,y+10,text,hot,2,2,width))label(551-width,y+10,text,hot);
        int x = 526-width;
        box(x, y + 10, 14, 14, hot);
        box(x + 3, y + 13, 8, 8, outline);
        box(x + 5, y + 15, 4, 4, hot);
    }
    box(30, y + 33, 518, 5, edge);
    if (timer)
        box(30, y + 33, std::clamp((timer * 518 + 574) / 575, 1, 518), 5, lime);
    else
        for (int i = 0; i < 11; ++i)
            box(30 + i * 48, y + 33, 38, 5, i < 11 - hits ? hot : edge);
}
void groundPower(int y) {
    const auto *live = pickups::groundReward();
    bool loose = live && live->kind == pickups::Collect;
    const char *reward = loose ? Activity::itemName(false, live->tile) : rewards::nextTop();
    const auto &ground = activity.ground;
    int kills = rw(0x711e) & 7;
    int sinceSpawn = activity.tick - ground.spawned;
    bool justEarned = live && !loose && sinceSpawn < 26;
    bool missed = !live && activity.tick - ground.missed < 48 && ground.missed > ground.spawned;
    int shown = justEarned ? 8 : kills;
    U accent = loose ? lime : hot;
    box(16, y, 544, 64, card);
    char text[32];
    if (missed) {
        label(30, y + 6, "NO CAPSULE", waveRed);
        label(30, y + 26, "TRY AGAIN", sub);
    } else if (justEarned) {
        label(30, y + 6, "GROUND TARGETS", ink);
        label(30, y + 26, "CAPSULE READY", hot);
    } else if (live) {
        label(30, y + 6, "GROUND TARGETS", sub);
        label(30, y + 26, "FOR NEXT DROP", sub);
    } else {
        snprintf(text, sizeof text, "%d%s", 8 - kills, kills ? " MORE" : "");
        label(30, y + 6, "DESTROY", ink);
        label(30 + 8 * 13, y + 6, text, kills == 7 ? cyan : hot);
        label(30, y + 26, kills == 7 ? "GROUND TARGET" : "GROUND TARGETS", ink);
    }
    // A hit lights one segment. Keep a completed bar briefly on the
    // successful spawn, then show any surplus toward the next capsule.
    int pulse = 0;
    for (int i = 0; i < 8; i++) {
        int stamp = ground.filled[i];
        int age = activity.tick + 1 - stamp;
        int flash = stamp && i < shown ? std::max(0, 16 - age) : 0;
        pulse = std::max(pulse, flash);
        U c = i < shown ? zones::blend(hot, 0xffffff, flash * 16) : 0x294658;
        box(30 + 18 * i, y + 48 - flash / 6, 15, 9 + 2 * (flash / 6), c);
    }
    snprintf(text, sizeof text, "%d/8", shown);
    right(220, y + 46, text, shown == 8 ? hot : sub);
    if ((!live && !missed) || justEarned) {
        int x = 231 + pulse / 4;
        U c = zones::blend(hot, 0xffffff, pulse * 12);
        box(x, y + 30, 22, 4, c);
        for (int j = -10; j <= 10; j++)
            box(x + 19 - abs(j), y + 32 + j, 5, 1, c);
    } else {
        box(239, y + 8, 1, 48, edge);
    }
    // Use the same capsule and item art that appears in the action view.
    int palette = live ? live->palette : 15;
    waves::Picture icon;
    icon.tile(0, 0, live ? live->tile : 0x2f5, palette);
    U colors[256]{};
    for (int i = 16 * palette; i < 16 * palette + 16; i++)
        colors[i] = rgb(rw(0xe82200 + 2 * i));
    box(266, y + 9, 46, 46, outline);
    icon.paint(289, y + 32, 36, colors, [](int x, int row, U color) { panel[row][x] = color; });
    if (live)
        for (int i : {0, 1})
            for (int j : {0, 1}) {
                box(266 + i * 36, y + 9 + j * 44, 10, 2, accent);
                box(266 + i * 44, y + 9 + j * 36, 2, 10, accent);
            }
    const char *action = loose ? "COLLECT" : live ? "OPEN CAPSULE" : "NEXT POWER-UP";
    if (const char *alt = strstr(reward, " OR ")) {
        snprintf(text, sizeof text, "%.*s", int(alt - reward), reward);
        label(326, y + 6, action, sub);
        label(326, y + 26, text, accent);
        label(326, y + 45, alt + 1, accent);
    } else {
        label(326, y + 10, action, live ? ink : sub);
        if (strlen(reward) <= 12)
            heading(326, y + 33, reward, accent);
        else
            label(326, y + 35, reward, accent);
    }
}
int powerInfo(int y, bool side) {
    char str[32];
    if (side) {
        auto next = rewards::nextSide();
        if (!next.item)
            return y;
        box(16, y, 544, 48, card);
        label(30, y + 17, "NEXT CARRIER", sub);
        label(223, y + 17, next.item, hot);
        snprintf(str, sizeof str, "%dm", std::max(0, int(rw(next.record)) * 8 - int(rw(0x7000) / 4)));
        right(546, y + 17, str, ink);
        return y + 60;
    }
    groundPower(y);
    return y + 70;
}
void baseList(const Scene &s) {
    char str[24];
    if (s.bounded && s.count) {
        const auto &core = s.targets[0];
        label(416, T + 3, "FINAL BASE", hot);
        box(416, T + 30, 144, 38, 0x42321e);
        box(416, T + 30, 34, 38, hot);
        label(428, T + 42, "F", outline);
        snprintf(str, sizeof str, "%dm", core.meters());
        right(551, T + 42, str, hot);
        box(416, T + 76, 144, 106, card);
        snprintf(str, sizeof str, "%d%%", (100 * core.hp + core.maxHp - 1) / core.maxHp);
        heading(488 - (18 * int(strlen(str)) - 3) / 2, T + 90, str, ink);
        box(426, T + 124, 124, 12, edge);
        box(426, T + 124, (124 * core.hp + core.maxHp - 1) / core.maxHp, 12, rose);
        snprintf(str, sizeof str, "%d/%d HP", core.hp, core.maxHp);
        center(488, T + 151, str, ink);
        center(488, T + 207, core.hp ? "VULNERABLE" : "CLEARED", lime);
        return;
    }
    label(416, T + 3, "BASES", sub);
    snprintf(str, sizeof str, "%d", s.count);
    right(558, T + 3, str, ink);
    for (int i = 0; i < 4; i++) {
        int y = T + 28 + 54 * i;
        const Target *t = nullptr;
        for (int n = 0; n < s.count; n++)
            if (s.targets[n].id == i)
                t = &s.targets[n];
        bool selected = t && s.focus >= 0 && t == &s.targets[s.focus];
        U color = !t ? edge : selected ? hot : chill;
        box(416, y, 144, 49, !t ? 0x0c1a26 : selected ? 0x42321e : card);
        box(416, y, 30, t ? 25 : 49, color);
        char name[] = {char('A' + i), 0};
        label(426, y + (t ? 6 : 18), name, outline);
        if (!t) {
            right(552, y + 18, "DOWN", faded);
            continue;
        }
        snprintf(str, sizeof str, "%dm", t->meters());
        right(552, y + 6, str, selected ? hot : ink);
        box(424, y + 32, 58, 8, edge);
        int fill = (58 * t->hp + t->maxHp - 1) / std::max(1, t->maxHp);
        box(424, y + 32, fill, 8, color);
        snprintf(str, sizeof str, "%d HP", t->hp);
        right(552, y + 29, str, color);
    }
    if (nav.locked >= 0) {
        snprintf(str, sizeof str, "LOCKED %c", 'A' + nav.locked);
        center(488, T + 248, str, hot);
    }
}
void sectorInfo(const Scene &s, const waves::Atlas &atlas) {
    U a = field::record(s.x, s.y);
    waves::Group g(a);
    char str[24];
    if (g.count) {
        // Pulse only the card. Leave the enemy palette and numbers steady.
        int pulse = std::lround(128 * (1 + std::cos((activity.waveTicks % 60) * 6.283185307179586 / 60)));
        U rim = zones::blend(0x9b3043, 0xff5260, pulse);
        box(416, T + 270, 144, 114, rim);
        box(419, T + 273, 138, 108, zones::blend(0x271323, 0x601323, pulse));
        box(419, T + 302, 138, 52, zones::blend(0x431624, 0xa1152d, pulse));
    } else {
        box(416, T + 270, 144, 1, edge);
        box(416, T + 302, 144, 52, card);
    }
    label(g.count ? 425 : 416, T + 279, "SECTOR", g.count ? 0xffc7c7 : sub);
    snprintf(str, sizeof str, "%c%02d", 'A' + field::sector(s.x), 1 + field::sector(s.y));
    right(g.count ? 552 : 558, T + 279, str, g.count ? ink : cyan);
    if (!g.count) {
        center(488, T + 321, "NO WAVE", sub);
        return;
    }
    auto put = [](int x, int y, U c) { panel[y][x] = c; };
    int w = 144 / g.count;
    for (int i = 0; i < g.count; i++)
        atlas.pictures[g.ids[i]].paint(416 + i * w + w / 2, T + 328, std::min(w - 6, 48), atlas.colors, put);
    label(425, T + 361, "LIMIT", 0xffc7c7);
    snprintf(str, sizeof str, "%02d", m[a + 4]);
    right(552, T + 361, str, ink);
}
// $532EA adds the same displacement to both planes but scrolls the
// foreground by one more pixel each tick. Anchor to its current register,
// including during rewind and the escape sequence. Each 8px cell spans
// 3/4 of a radar pixel. Project every solid cell to retain thin barriers.
inline int movingPixel(int tile, int scroll, int anchor) {
    int distance = (tile * 8 + 4 - scroll - anchor) & 4095;
    return (Mid + (distance * 3 + 16) / 32) % Map;
}
bool drawMovingWalls(int scrollX, int scrollY, int anchor, U tint) {
    bool breakables = false;
    int xs[512];
    for (int u = 0; u < 512; u++)
        xs[u] = L + movingPixel(u, scrollX, anchor);
    U *previous = nullptr;
    for (int v = 0; v < 512; v++) {
        U *line = panel[T + movingPixel(v, scrollY, anchor)];
        for (int u = 0; u < 512; u++) {
            auto material = field::foregroundMaterial(field::foregroundTile(u, v));
            if (material == field::Empty)
                continue;
            U &pixel = line[xs[u]];
            // Up to four cells share one pixel. Keep even a single
            // breakable cell visible where a narrow passage meets a wall.
            if (material == field::Breakable) {
                pixel = zones::breakableColor;
                breakables = true;
                continue;
            }
            if (pixel == zones::breakableColor)
                continue;
            // Keep a bright contour and let wave icons show through wide walls.
            if (!field::movingWall(u - 1, v) || !field::movingWall(u + 1, v) ||
                !field::movingWall(u, v - 1) || !field::movingWall(u, v + 1))
                pixel = tint;
            // An interior cell has solid neighbours. Skip a second blend
            // when two columns or rows fall on the same display pixel.
            else if (line != previous && (!u || xs[u] != xs[u - 1]) && pixel != tint)
                pixel = zones::blend(pixel, tint, tint == movingColor ? 128 : 92);
        }
        previous = line;
    }
    return breakables;
}
bool drawMap(const Scene &s, const waves::Atlas &atlas) {
    bool zones = prefs::mapMode >= 2, icons = prefs::mapMode == 3;
    bool finalWalls = finalWallsShown();
    int ox = field::grid(s.x) * 3 / 16, oy = field::grid(s.y) * 3 / 16;
    // After $52392 show the entire bounded world. Grid cell (0,0)
    // starts at world (64,64), 12 radar pixels before the new origin.
    int cx = s.bounded ? (s.x - 128) * 3 / 16 : Mid;
    int cy = s.bounded ? (s.y - 128) * 3 / 16 : Mid;
    auto wrap = [](int v) { return (v + Map) % Map; };
    auto put = [&](int x, int y, U c) { panel[T + wrap(y)][L + wrap(x)] = c; };
    // Coordinates in the enlarged map are relative to the spawn grid origin.
    U terrain[512];
    for (int i = 0; i < 512; i++) {
        int p = m[0x90000 + i * 128 + 0x39];
        U color = rgb(rw(0xe82000 + 2 * p));
        int r = color >> 16, g = color >> 8 & 255, b = color & 255;
        terrain[i] = ((7 + r / 4) << 16) | ((21 + g / 3) << 8) | (36 + b / 3);
    }
    box(L - 1, T - 1, Map + 2, Map + 2, edge);
    for (int row = 0; row < 16; ++row)
        for (int col = 0; col < 16; ++col) {
            waves::Group group(0x78000 + 8 * (row * 16 + col));
            int x0 = cx - ox + 24 * col, y0 = cy - oy + 24 * row;
            bool current = col == ox / 24 && row == oy / 24;
            for (int j = 0; j < 24; ++j)
                for (int i = 0; i < 24; ++i) {
                    int u = (col * 16 + i * 2 / 3 + 8) & 255, v = (row * 16 + j * 2 / 3 + 8) & 255;
                    U c = !zones ? 0x102536 : terrain[rw(0xa0000 + v * 512 + u * 2) & 511];
                    if (finalWalls && field::fixedWall(u, v)) {
                        bool edgeTile = !field::fixedWall(u - 1, v) || !field::fixedWall(u + 1, v) ||
                                        !field::fixedWall(u, v - 1) || !field::fixedWall(u, v + 1);
                        c = edgeTile ? fixedColor : 0x324d68;
                    }
                    if (zones && group.count)
                        c = 0x491c26 + ((c >> 1) & 0x7f7f7f);
                    if (zones && ((!i && j % 4 < 2) || (!j && i % 4 < 2)))
                        c = group.count ? 0xbc6c72 : 0x426580;
                    if (zones && current)
                        c += 0x022226;
                    put(x0 + i, y0 + j, c);
                }
            for (int i = 0; icons && i < group.count; i++) {
                int dx = group.count == 1 ? 12 : group.count == 3 && i == 2 ? 12 : 6 + 12 * (i % 2);
                int dy = group.count <= 2 ? 12 : 6 + 12 * (i / 2);
                atlas.pictures[group.ids[i]].paint(x0 + dx, y0 + dy, group.count == 1 ? 15 : 10, atlas.colors,
                                                   put);
            }
        }
    bool breakables = s.terrain && wallsShown() && s.stage != 1 && !s.bounded &&
                      drawMovingWalls(s.terrain.layerX, s.terrain.layerY, finalWalls ? 124 : 128,
                                      finalWalls ? movingColor : zones::solidColor);
    if (gatesShown()) {
        bool open = field::gateTimer() != 0;
        for (int v = 0; v < 256; v++)
            for (int u = 0; u < 256; u++) {
                auto kind = field::material((u + 8) & 255, (v + 8) & 255);
                if (kind == field::Empty || (kind == field::Gate && open && (v & 3)))
                    continue;
                U color = kind == field::Gate ? (open ? lime : magenta)
                          : kind == field::Switch && !open ? hot : steel;
                int x = Mid - ox + u * 3 / 2, y = Mid - oy + v * 3 / 2;
                for (int j = 0; j < 1 + v % 2; j++)
                    for (int i = 0; i < 1 + u % 2; i++)
                        put(x + i, y + j, color);
            }
        for (int v = 1; !open && v < 512; v += 2)
            for (int u = 1; u < 512; u += 2) {
                if (m[0xc0000 + v * 512 + u] != 0x40)
                    continue;
                int x = Mid - ox + (u + 3) * 3 / 4, y = Mid - oy + (v + 3) * 3 / 4;
                for (int j = -5; j <= 5; j++)
                    for (int i = -5; i <= 5; i++) {
                        int r = std::max(abs(i), abs(j));
                        put(x + i, y + j, r == 4 || r == 3 || r == 0 ? hot : outline);
                    }
            }
    }
    // Clip the highlighted sector and view instead of highlighting the
    // disconnected half of the same sector across the new boundary.
    auto corner = [&](int x, int y) {
        if (!s.bounded || (x >= 0 && x < Map && y >= 0 && y < Map))
            put(x, y, cyan);
    };
    if (zones) {
        int sx = cx - ox % 24, sy = cy - oy % 24;
        for (int i = 0; i < 24; i++) {
            corner(sx + i, sy);
            corner(sx + i, sy + 23);
            corner(sx, sy + i);
            corner(sx + 23, sy + i);
            if (i < 6 || i >= 18) {
                corner(sx + i, sy + 1);
                corner(sx + i, sy + 22);
                corner(sx + 1, sy + i);
                corner(sx + 22, sy + i);
            }
        }
    }
    for (int i : {-1, 1})
        for (int j : {-1, 1})
            for (int k = 0; k < 8; k++) {
                corner(cx + i * (24 - k), cy + j * 24);
                corner(cx + i * 24, cy + j * (24 - k));
            }
    if ((zones || s.bounded) && s.focus >= 0) {
        int dx = s.targets[s.focus].dx, dy = s.targets[s.focus].dy;
        double len = std::hypot(dx, dy), d = len * 3 / 16;
        if (d > 32) {
            double nx = dx / len, ny = dy / len;
            for (double f = 13; f < d - 12; f += 6) {
                int x = cx + int(std::round(nx * f)), y = cy + int(std::round(ny * f));
                put(x, y, hot);
                put(x + 1, y, hot);
                put(x, y + 1, hot);
                put(x + 1, y + 1, hot);
            }
            double r = std::min(43., d - 17);
            radarArrow(L + cx + int(std::round(nx * r)), T + cy + int(std::round(ny * r)), nx, ny);
        }
    }
    for (int n = 0; n < s.count; ++n) {
        const auto &t = s.targets[n];
        int x = s.bounded ? (s.x + t.dx - 128) * 3 / 16 : Mid + int(std::lround(t.dx * 3. / 16));
        int y = s.bounded ? (s.y + t.dy - 128) * 3 / 16 : Mid + int(std::lround(t.dy * 3. / 16));
        x = std::clamp(x, 11, Map - 12);
        y = std::clamp(y, 11, Map - 12);
        bool selected = n == s.focus;
        U c = selected ? hot : chill;
        char name[] = {t.letter(), 0};
        if (abs(x - cx) < 16 && abs(y - cy) < 16) {
            // Keep the marker at its true position. Offset only the letter.
            box(L + x - 5, T + y - 5, 11, 11, c);
            label(L + cx + (x < cx ? -33 : 23), T + y - 7, name, c);
            continue;
        }
        for (int j = -11; j <= 11; j++)
            for (int i = -11; i <= 11; i++) {
                int r = std::max({abs(i), abs(j), abs(i) + abs(j) - 7});
                if (r <= 11)
                    put(x + i, y + j, r >= 10 ? outline : c);
            }
        label(L + x - 5, T + y - 7, name, outline);
    }
    if (s.bounded) {
        if (prefs::walls)
            for (int k = 0; k < Map; ++k)
                for (int j = 0; j < 5; ++j) {
                    U c = j == 4 ? 0xffe6bc : ((k + j) & 15) < 8 ? zones::barrier : 0x361c20;
                    put(k, j, c);
                    put(k, Map - 1 - j, c);
                    put(j, k, c);
                    put(Map - 1 - j, k, c);
                }
        cx = std::clamp(cx, 5, Map - 6);
        cy = std::clamp(cy, 5, Map - 6);
    }
    box(L + cx - 5, T + cy - 5, 11, 11, outline);
    box(L + cx - 4, T + cy - 4, 9, 9, cyan);
    box(L + cx - 2, T + cy - 2, 5, 5, ink);
    return breakables;
}
} // namespace radar
#include "side_panel.h"
namespace radar {
int compose(const Scene &s, int rewound = 0) {
    box(0, 0, PW, PH, deep);
    char text[32];
    bool top = mapShown();
    auto route = flight::route();
    auto finalBoss = prefs::stageInfo ? flight::encounter(route) : flight::Boss{};
    bool monitor = finalBoss.phase != nullptr;
    auto mid = route.stage && prefs::stageInfo && !monitor ? flight::midbosses() : flight::Midbosses{};
    snprintf(text, sizeof text, "STAGE %02d", field::stageNumber());
    right(560, 85, text, ink);
    protectionMeter(294, 79);
    if (rewound) {
        int tenths = (rewound * ticks * 10 + clockHz / 2) / clockHz;
        for (int x : {16, 31})
            for (int i = 0; i < 12; i++)
                box(x + i, 91 - i, 1, 1 + 2 * i, cyan);
        heading(58, 79, "REWIND", cyan);
        box(58, 103, 105, 4, edge);
        box(58, 103, 105 * tenths / 100, 4, cyan);
        snprintf(text, sizeof text, "%d.%d S", tenths / 10, tenths % 10);
        right(261, 85, text, ink);
    } else {
        heading(16, 81,
                monitor                                  ? "BOSS MONITOR"
                : mid.count == 2                         ? "MIDBOSSES"
                : mid.count                              ? "MIDBOSS"
                : s.bounded && !top && prefs::stageInfo  ? "FINAL BASE"
                : top || (route.stage && prefs::sideMap) ? "RADAR"
                : nav.lateral                            ? "SIDE VIEW"
                                                         : "TOP VIEW",
                cyan);
        if (top && prefs::mapMode >= 2) {
            box(128, 84, 17, 16, 0xbe686e);
            box(130, 86, 13, 12, 0x632f3a);
            label(155, 85, "WAVE ZONE", waveRed);
        }
    }
    int y = T;
    if (top) {
        waves::Atlas atlas;
        bool breakables = drawMap(s, atlas);
        baseList(s);
        if (prefs::mapMode >= 2)
            sectorInfo(s, atlas);
        y = T + Map + 8;
        if (gatesShown()) {
            gateInfo(y);
            y += 52;
        } else if (s.stage >= 2 && s.stage <= 5 && wallsShown()) {
            box(16, y, 544, 1, edge);
            box(16, y + 10, 24, 14, zones::solidColor);
            box(18, y + 12, 20, 10, 0x71442b);
            label(52, y + 10, s.stage == 2 ? "SOLID ROOF" : "SOLID WALL", zones::solidColor);
            y += 40;
        } else if (s.bounded && prefs::walls) {
            box(16, y, 544, 1, edge);
            for (int i = 0; i < 32; ++i)
                for (int j = 0; j < 12; ++j)
                    box(16 + i, y + 11 + j, 1, 1, ((i + j) & 15) < 8 ? zones::barrier : 0x361c20);
            label(60, y + 10, "BARRIERS", zones::barrier);
            right(560, y + 10, "NO WRAP", sub);
            y += 40;
        } else if (finalWallsShown()) {
            box(16, y, 544, 1, edge);
            box(16, y + 11, 18, 12, fixedColor);
            label(46, y + 10, "FIXED WALL", sub);
            box(193, y + 14, 22, 6, movingColor);
            label(225, y + 10, "MOVING WALL", movingColor);
            y += 40;
        }
        if (breakables) {
            box(408, y - 30, 22, 14, zones::breakableColor);
            for (int j = 2; j < 12; ++j)
                for (int i = 2; i < 20; ++i)
                    if (((i + j) & 7) && ((i - j) & 7))
                        panel[y - 30 + j][408 + i] = 0x185023;
            right(560, y - 30, "BREAKABLE", zones::breakableColor);
        }
    } else if (s.bounded && s.count && prefs::stageInfo) {
        const auto &core = s.targets[0];
        y = bossPanel(y, {core.hp, core.maxHp, "CORE"});
    } else if (monitor) {
        y = bossPanel(y, finalBoss);
    } else if (flightShown()) {
        if (mid.count)
            y = midbossPanel(y, mid);
        if (prefs::sideMap) {
            sideMap(y, route);
            y += 312;
        }
        if (prefs::stageInfo) {
            progressPanel(y, route);
            y += 76;
        }
    }
    if (prefs::forecasts && !monitor)
        y = powerInfo(y, nav.lateral);
    if (prefs::nextLife || prefs::rank) {
        meters(y);
        y += 62;
    }
    if (prefs::history && activity.lines[0].name) {
        historyPanel(y);
        y += 104;
    }
    box(0, y + 6, PW, 2, edge);
    return y + 8;
}
} // namespace radar
