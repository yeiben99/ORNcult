#pragma once
#include "rewards.h"
#include "activity.h"

// Like the Naious guide, run the tracking pass once per simulated frame,
// independently of how often the renderer presents or captures screenshots.
namespace pickups {
enum Kind { Soon, Shoot, Collect };
struct Hint {
    U key = 0;
    Kind kind = Soon;
    int x = 0, y = 0, tile = 0, palette = 0, fade = 0;
    bool live = false, carrier = false;
};
struct Tracker {
    Hint hints[16]{};
    int edges = 0, section = -1;
    void see(U key, Kind kind, int x, int y, int tile, int palette, bool carrier = false) {
        Hint *slot = nullptr;
        for (auto &h : hints) {
            if (h.fade && h.key == key) {
                slot = &h;
                break;
            }
            // A lateral carrier changes slot when it releases an item.
            if (!h.live && h.fade && h.tile == tile && nav.lateral &&
                ((h.kind == Soon && carrier && x >= 246) ||
                 (h.carrier && kind == Collect && abs(x - h.x) < 16 && abs(y - h.y) < 16))) {
                slot = &h;
                break;
            }
            if (!slot && !h.fade)
                slot = &h;
        }
        if (!slot)
            return;
        *slot = {key, kind, x, y, tile, palette, std::min(10, slot->fade + 1), true, carrier};
    }
    void update() {
        if (!nav.enabled || (!nav.overhead && !nav.lateral)) {
            if (section != -1)
                *this = Tracker{};
            return;
        }
        if (nav.map)
            return;
        int code = 2 * rw(0x704a) + int(nav.lateral);
        if (code != section) {
            *this = Tracker{};
            section = code;
        }
        edges = 0;
        for (auto &h : hints)
            h.live = false;
        if (nav.lateral) {
            // Only the FF root of the 3x2 carrier is a target. $56E4E adds
            // (16,8) to its sprite origin when creating the loose item.
            for (U p = 0x80800; p < 0x81800; p += 64) {
                if (m[p] != 255)
                    continue;
                int type = rw(p + 2);
                if (type != 0x11 && type != 0x15)
                    continue;
                bool carrier = type == 0x15;
                int tile = rw(p + (carrier ? 0x2e : 0x16));
                if (!Activity::itemName(true, tile))
                    continue;
                int x = int16_t(rw(p + 16)) + (carrier ? 8 : -8), y = int16_t(rw(p + 18)) - (carrier ? 0 : 8);
                if (x < -8 || y < -24 || y > 280)
                    continue;
                see(p, carrier ? Shoot : Collect, x, y, tile, m[p + (carrier ? 0x2d : 0x14)] & 15, carrier);
            }
            auto next = rewards::nextSide();
            if (next.item && next.distance * 8 <= int(rw(0x701c)) * 88) {
                U a = next.record;
                // $56F5E projects the entry. $6842E..$68476 supply D4.
                U init = rl(0x68000 + 4 * m[a + 4]);
                if (init >= 0x6842e && init <= 0x68476)
                    see(a, Soon, int(m[a + 2]) * 8 - 104, int(m[a + 3]) * 8 - 16, rw(init + 4),
                        m[init + 3] & 15);
            }
        } else {
            // The coordinate along the edge is random at spawn. Indicate the
            // possible edges only, with the same direction table as $5688C.
            static constexpr int entry[] = {1, 3, 2, 6, 4, 12, 8, 9};
            if ((rw(0x711e) & 7) == 7)
                edges = entry[rw(0x7102) & 7];
            for (U p = 0x80e00; p < 0x81800; p += 64) {
                if (m[p] != 255)
                    continue;
                int type = rw(p + 2), tile = rw(p + 22);
                if (type != 0x64 && type != 0x65)
                    continue;
                if (type == 0x64 ? tile != 0x2f5 : !Activity::itemName(false, tile))
                    continue;
                // $56796 stores the same signed sprite positions as the video
                // registers. A 16x16 sprite is centred at register minus 8.
                see(p, type == 0x64 ? Shoot : Collect, int16_t(rw(p + 16)) - 8, int16_t(rw(p + 18)) - 8, tile,
                    m[p + 20] & 15);
            }
        }
        for (auto &h : hints)
            if (!h.live && h.fade > 0)
                --h.fade;
    }
    bool visible() const {
        if (edges)
            return true;
        for (auto &h : hints)
            if (h.fade)
                return true;
        return false;
    }
} guide;

// Loose items expire. Prioritize the nearest one over unopened capsules.
// The latter all draw from the same sequence, in order of opening.
inline const Hint *groundReward() {
    const Hint *best = nullptr;
    int64_t distance = 0;
    for (const auto &h : guide.hints) {
        if (!h.live || h.kind == Soon || (h.kind == Collect && !Activity::itemName(false, h.tile)))
            continue;
        int64_t dx = h.x - 128, dy = h.y - 128, d = dx * dx + dy * dy;
        if (!best || (h.kind == Collect && best->kind != Collect) || (h.kind == best->kind && d < distance)) {
            best = &h;
            distance = d;
        }
    }
    return best;
}
} // namespace pickups
