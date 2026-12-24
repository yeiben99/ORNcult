#pragma once
#include "core.h"

namespace flight {
// Last scripted encounter in each of the five horizontal sections.
// Scroll at $7000 is in quarter pixels. $56F32 compares it in 8px columns.
struct Route {
    int stage, position, end;
    bool arrived;
    int percent() const { return end ? std::min(arrived ? 100 : 99, position * 100 / end) : 0; }
};
inline Route route() {
    int stage = rw(0x704a), x = rw(0x7000);
    if (!nav.lateral || !rw(0x7120) || stage < 1 || stage > 5)
        return {};
    constexpr B encounter[] = {0, 0x40, 0x4b, 0x4a, 0x48, 0x4c};
    for (U a = 0x78000; a < 0x79000 && m[a + 4]; a += 8) {
        if (m[a + 4] != encounter[stage])
            continue;
        int end = rw(a) * 32;
        // $56FAA advances only when the game has actually run the event.
        return {stage, x, end, rl(0x56faa) > a && rl(0x56faa) <= 0x79000};
    }
    return {};
}
struct Midbosses {
    struct Hull {
        int hp, max, x;
    } ships[2]{};
    int count = 0;
};

// Midbosses can enter while the stage is scrolling, retreat without
// dying, or share a single spawn event ($53). Look up the live roots
// every frame so rewinding also restores the right set and health.
inline Midbosses midbosses() {
    Midbosses result;
    if (!nav.lateral || !rw(0x7120))
        return result;
    for (U p = 0x80800; p < 0x81800 && result.count < 2; p += 64) {
        if (m[p] != 0xff || rl(p + 56) != p)
            continue;
        // $55BB2/$55BCA and satellite hits destroy on unsigned borrow.
        // Unlike final bosses, a counter of zero still needs one damage.
        int max;
        switch (rw(p + 2)) {
        case 0x09: max = 100; break; // $69B20
        case 0x28: max = 201; break; // $6B664
        case 0x38: max = 101; break; // $6D0B2
        case 0x5d: max = 201; break; // $6F1DC
        case 0x76:                   // $6DEE4
        case 0x77: max = 101; break; // $6DF72
        default: continue;
        }
        int hp = int(rw(p + 12)) + 1;
        if (hp <= max)
            result.ships[result.count++] = {hp, max, int16_t(rw(p + 16))};
    }
    if (result.count == 2 && result.ships[0].x > result.ships[1].x)
        std::swap(result.ships[0], result.ships[1]);
    return result;
}

struct Boss {
    int hp, max;
    const char *phase;
    int upper = -1, lower = -1;
};
// Count damage needed to cross the unsigned *strictly below* check. A
// sentinel on a linked sprite is not another health pool.
inline Boss boss(int stage) {
    auto root = [](int p, int type) { return m[p] == 255 && int(rw(p + 2)) == type; };
    int p = stage == 2 ? 0x80c00 : 0x80800;
    auto hp = [&] { return int(rw(p + 12)); };
    if (stage == 1 && root(p, 0x40) && hp() <= 800) {
        // $6F8FE -> $6FA16 resets the second form to 599. The final
        // comparison at $6FAB2 is against 300, not against zero.
        int form = m[p + 1];
        if (form >= 8)
            return {0, 0, "CLEARED"};
        return {std::max(form < 5 ? 300 : 0, hp() - 299), 501, form >= 5 ? "PHASE 2" : "PHASE 1"};
    }
    if (stage == 2 && root(p, 0x4b)) // $71A28
        return {std::clamp(hp() - 99, 0, 701), 701, "CORE"};
    if (stage == 3 && root(p, 0x4a)) // $70DE8
        return {std::clamp(hp() - 99, 0, 201), 201, "CORE"};
    if (stage == 4) {
        // $7056C schedules the boss. $7063A allocates a free slot after
        // the delay. $7083A arms it, $7096A checks for destruction.
        if (root(0x80600, 0x47))
            return {401, 401, "INCOMING"};
        for (; p < 0x81800; p += 64)
            if (root(p, 0x48))
                return hp() == 65535 ? Boss{401, 401, "INCOMING"}
                                     : Boss{std::clamp(hp() - 99, 0, 401), 401, "CORE"};
    }
    if (stage == 5 && root(p, 0x4c)) {
        // $7227A waits until both guns are gone before arming the core.
        if (hp() == 65534) {
            auto gun = [&](int a, int type) {
                return root(a, type) ? std::clamp(int(rw(a + 12)) + 1, 0, 101) : 0;
            };
            int upper = gun(p + 64, 0x4d), lower = gun(p + 128, 0x4e);
            return {upper + lower, 202, "TURRETS", upper, lower};
        }
        return {std::clamp(hp() - 99, 0, 501), 501, "CORE"}; // $72174
    }
    return {0, 0, "CLEARED"};
}

inline Boss encounter(const Route &r) {
    if (r.arrived)
        return boss(r.stage);
    // $71884 stops the camera while the tank's scenery loads. The event
    // cursor advances after $718FC initializes the core at 800 (701 HP).
    if (r.stage == 2 && r.position >= r.end && !rw(0x701c))
        return {701, 701, "INCOMING"};
    return {};
}
} // namespace flight
