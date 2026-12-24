#pragma once
#include "settings.h"

// The warning layer runs on gameplay ticks. Rendering never advances a
// countdown, and rewind restores the samples used to project moving objects.
namespace alerts {
enum Edge { Left, Right, Top, Bottom, Inside, Cannon };
struct Mark {
    int x, y, eta;
    Edge edge;
    bool urgent;
};
struct List {
    Mark marks[12]{};
    int count = 0;
    int visibleCount(bool side) const {
        if (!prefs::entryWarnings || !count)
            return 0;
        // The beam is queued first, before optional overhead enemy entries.
        return side || prefs::entryWarnings == 2 ? count : int(marks[0].edge == Cannon);
    }
    void add(int x, int y, int eta, Edge edge, bool urgent = true) {
        if (eta < 0 || eta > 72)
            return;
        x = edge == Left ? 0 : edge == Right ? 255 : std::clamp(x, 0, 255);
        y = edge == Top ? 0 : edge == Bottom ? 255 : std::clamp(y, 0, 255);
        Mark next{x, y, eta, edge, urgent};
        // One signal per approach lane, even for long linked formations.
        int last = 0;
        for (int i = 0; i < count; ++i) {
            auto &m = marks[i];
            if (abs(m.x - x) < 19 && abs(m.y - y) < 19) {
                if (m.edge != Cannon && (eta < m.eta || (eta == m.eta && urgent)))
                    m = next;
                return;
            }
            if (m.eta > marks[last].eta)
                last = i;
        }
        if (count < int(std::size(marks)))
            marks[count++] = next;
        else if (marks[last].edge != Cannon && eta < marks[last].eta)
            marks[last] = next;
    }

    void finalBeam() {
        if (!field::bounded() || rw(0x716a) || rw(0x716c))
            return;
        for (U p = 0x81800; p < 0x82000; p += 64) {
            if (m[p] != 0xff || rw(p + 2) != 0x1d || rw(p + 12) < field::coreThreshold)
                continue;
            // $63290 tests for zero after incrementing, then $56660
            // increments again. Only odd post-transfer values reach fire.
            int timer = rw(p + 10) & 63;
            int eta = (65 - timer) / 2;
            if (!(timer & 1) || eta > 17)
                return;
            // $62C42 needs 20 free slots for one two-column upward beam.
            // The centre lies between the root and its neighbour 16px right.
            int x = int16_t(rw(p + 16)), y = int16_t(rw(p + 18)) - 16;
            if (x < -15 || x > 270 || y <= 0)
                return;
            int free = 0;
            for (U a = 0x80e00; a < 0x81800; a += 64)
                free += !m[a];
            if (free >= 20)
                add(x, y + 10, eta, Cannon); // keep the pointer below the HP bar
            return;
        }
    }

    // $56F32 consumes eight-byte records, measured in 8px columns.
    // These are initializer IDs, not the later enemy slot IDs. Account for
    // delayed arming, formations and entries that override D2/D3 entirely.
    void event(int id, int x, int y, int eta) {
        if (!id || id > 0x62 || id == 0x3d || id == 0x1f || id == 0x50 || id == 0x2c)
            return; // controls, carriers and enemies timed from live slots
        int extra = std::max(0, x - 264);
        switch (id) {
        case 0x38: add(136, 0, eta, Top); return;
        case 0x40: add(255, 128, eta, Right); return;
        case 0x48: return; // $7056C schedules a separate 300-tick countdown
        case 0x4b: add(255, 88, eta, Right); return; // $7190E tank origin
        case 0x4a: add(255, 211, eta, Right); return;
        case 0x4c:
            add(255, 39, eta, Right);
            add(255, 151, eta, Right);
            return;
        case 0x53: // paired midboss, $6DEBC
            add(224, 0, eta, Top);
            add(32, 255, eta, Bottom);
            return;
        case 0x5d: add(0, 112, eta + 8, Left); return;
        case 0x28: add(0, y, eta + 8, Left); return;
        case 0x20: eta += 31; break;
        case 0x10:
            // The opening unit in 02 climbs into the playfield after
            // rounding the corner. Follow its slot during that approach.
            if (x == 264 && y == 168 && rw(0x704a) == 1) return;
            if (x < -8) eta += -8 - x;
            break;
        case 0x2d: eta += std::max(0, -8 - x); break;
        case 0x0b: case 0x0c:
            y += (id == 0x0b ? -2 : 2) * extra;
            eta += extra;
            break;
        case 0x0d: case 0x0e:
            y += id == 0x0d ? extra : -extra;
            eta += extra / 2;
            break;
        case 0x24: case 0x25: case 0x26: case 0x27:
            if (extra >= 48) {
                y += (id & 1 ? 1 : -1) * (id <= 0x25 ? 128 : 64);
                eta += extra;
            }
            break;
        case 0x30: case 0x31:
            if (extra || y < 0 || y > 256)
                y = id == 0x30 ? 144 : 112;
            break;
        case 0x3e: case 0x3f:
            y += (id == 0x3e ? 1 : -1) * (31 - extra);
            eta += extra;
            break;
        case 0x55:
            if (y >= 264) return; // delayed curve tracked off screen
            break;
        case 0x59:
            if (extra >= 48) {
                y = 124;
                eta += 48;
            }
            break;
        default: eta += extra / 2; break;
        }
        Edge edge = x < 0 ? Left : x >= 256 ? Right : y < 0 ? Top : y >= 256 ? Bottom : Inside;
        // The ordinary stream from the right gets a smaller pointer.
        bool danger = edge != Right || id == 8 || id == 9 || id == 0x61 || id == 0x62 || rw(0x701c) >= 3;
        add(x, y, eta, edge, danger);
    }
    void script() {
        int speed = rw(0x701c);
        if (!speed || speed > 8)
            return;
        int position = rw(0x7000) / 4;
        for (U a = rl(0x56faa); a >= 0x78000 && a < 0x79000 && m[a + 4]; a += 8) {
            int distance = int(rw(a)) * 8 - position;
            if (distance > 72 * speed)
                break;
            if (distance >= 0)
                event(m[a + 4], m[a + 2] * 8 - 120, m[a + 3] * 8 - 24, (distance + speed - 1) / speed);
        }
        // Fast horizontal passages. Test the same row as $552F4, and
        // stop at the first obstruction, including one already in view.
        int y = int(rw(0x80012)) - 8;
        if (speed >= 2 && y >= 0 && y < 256 && !rw(0x80000)) {
            int first = (position + int(rw(0x80010))) / 8;
            int end = std::min(2048, (position + 256 + 56 * speed) / 8 + 1);
            for (int col = first; col < end; ++col)
                if (m[0xc0000 + col * 32 + y / 8] > 0x29) {
                    int gap = col * 8 - position - 256;
                    if (gap >= 0)
                        add(255, y, gap / speed, Right);
                    break;
                }
        }
    }
};

struct Sample {
    int16_t x, y;
    U identity;
};
struct Tracker {
    U section = 0;
    Sample prior[64]{};
    List pending;
    void update(bool side) {
        if (section != nav.section) {
            *this = {};
            section = nav.section;
        }
        pending.count = 0;
        if (side) {
            pending.script();
            if (rl(0x80600) == 0xff000047)
                pending.add(int(rw(0x80610)) - 8, int(rw(0x80612)) - 8, rw(0x8060a), Inside);
        } else
            pending.finalBeam();
        // Only contact hazards. Ordinary shots use a separate pool, and
        // capsules, pickups, explosions and harmless controllers are excluded.
        for (U p = side ? 0x80800 : 0x80e00; p < 0x81800; p += 64) {
            auto &last = prior[(p - 0x80800) / 64];
            int id = rw(p + 2);
            if (m[p] != 0xff || !id || (side ? (id >= 0x7f || id == 0x11 || id == 0x15)
                                            : (id == 0x20 || id >= 0x64 || rw(p + 22) > 0x2f5))) {
                last = {};
                continue;
            }
            int x = int16_t(rw(p + 16)) - 8, y = int16_t(rw(p + 18)) - 8;
            int timer = rw(p + 10);
            if (side && id == 0x50 && rw(p + 12) == 0xfffe) // $6DC26
                pending.add(x, y, timer - 15, Inside);
            if (side && id == 0x20 && timer < 32)
                pending.add(x, y, 32 - timer, Inside);
            if (side && id == 0x1f && !m[p + 1] && x <= -8)
                pending.add(x, y, 601 - timer + (-8 - x), Left);
            if (side && id == 0x2c && timer >= 63 && timer <= 127 && x >= 264)
                pending.add(255, y, 128 - timer, Right);
            U identity = U(id) + 1;
            int vx = x - last.x, vy = y - last.y;
            bool same = last.identity == identity;
            last = {int16_t(x), int16_t(y), identity};
            if (!same || rw(p + 12) == 0xfffe || std::max(abs(vx), abs(vy)) > 16)
                continue;
            // Keep late entries visible after their script record is consumed.
            // Predict the first crossing of the sprite's leading edge.
            int eta = 0;
            Edge edge = Inside;
            auto approach = [&](int distance, int speed, Edge from) {
                if (distance >= 0 && speed > 0 && distance / speed + 1 > eta) {
                    eta = distance / speed + 1;
                    edge = from;
                }
            };
            approach(-8 - x, vx, Left);
            approach(x - 264, -vx, Right);
            approach(-8 - y, vy, Top);
            approach(y - 264, -vy, Bottom);
            if (!eta || eta > 48)
                continue;
            x += vx * eta;
            y += vy * eta;
            if (x > -8 && x < 264 && y > -8 && y < 264)
                pending.add(x, y, eta, edge, !side || edge != Right || abs(vx) >= 4);
        }
    }
};
inline Tracker tracker;
} // namespace alerts
