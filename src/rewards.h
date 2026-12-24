#pragma once
#include "field.h"

namespace rewards {
struct Extend {
    int points, interval;
};
inline Extend nextLife() {
    // $50334 sets the initial target. $50CBE loops on overshoot and
    // $50CD8 advances it in internal score units (10 displayed points).
    U goal = rl(0x50d4a), score = rl(0x7052);
    return {goal > score ? int((goal - score) * 10) : 0, goal == 2000 ? 20000 : 50000};
}
// $566F8 consumes the index on opening, not on spawn or collection.
inline const char *nextTop() {
    switch (rw(0x7118) & 7) {
    case 0:
        return "LASER";
    case 1:
        return "WIDE";
    case 2:
        return "FIVE";
    case 3:
        return "INVINCIBILITY OR 1UP";
    case 4:
        return "DES";
    case 5:
        return "MCM";
    case 6:
        return "HUNT";
    default:
        return field::orbiters() == 0   ? "SATELLITE"
               : field::orbiters() == 1 ? "SATELLITE OR SPEED"
                                        : "SAT SPEED";
    }
}
struct Carrier {
    const char *item;
    int distance;
    U record;
};
inline Carrier nextSide() {
    static constexpr const char *names[] = {"LASER", "MEGA",      "WAVE",      "AIM",           "S W",
                                            "HUNT",  "SAT SPEED", "SATELLITE", "INVINCIBILITY", "1UP"};
    // $56F32 advances this pointer after each event (including missed ones).
    for (U a = rl(0x56faa); a >= 0x78000 && a <= 0x78ff8 && m[a + 4]; a += 8) {
        if (m[a + 4] >= 0x70 && m[a + 4] <= 0x79)
            return {names[m[a + 4] - 0x70], std::max(0, int(rw(a)) - int(rw(0x7000) / 32)), a};
    }
    return {nullptr, 0, 0};
}
} // namespace rewards
