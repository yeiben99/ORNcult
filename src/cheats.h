#pragma once
#include "field.h"
namespace extras { inline bool simulation(); }

namespace cheats {
// Like Naious, these are session controls, independent of presentation settings.
inline int infinite, invincible, weapons, power;
inline int stage, destination = -1;
constexpr int toTitle = 11;
inline int speed = 2; // menu index, 50% + 25% per step
struct Clock {
    int fraction = 0;
    U latched = 0;
    bool skipped = false;
};
inline Clock timing;
inline bool enabled() { return infinite || invincible || weapons || power || destination >= 0; }
inline bool protectedShip() { return invincible && !extras::simulation() && !rw(0x52686); }

inline void equip(bool side) {
    // The two views keep independent gear and dispatch addresses. Let the
    // normal weapon-switch handler select slots 2-5 and update their pointers.
    U a = side ? 0x7036 : 0x702a;
    ww(side ? 0x7108 : 0x7106, 2);
    if (rl(a) == 0xffffffff && rw(a + 4) == 0xffff)
        return;
    wl(a, 0xffffffff);
    ww(a + 4, 0xffff);
    U selected = rw(a - 2);
    if (selected < 2) {
        if (side)
            wl(0x58266, selected ? 0x5848e : 0x583d6);
        else
            wl(0x571e2, selected ? 0x575dc : 0x57718);
    }
    // Redraw the six native weapon icons, including when HUD OUT is selected.
    push(pc);
    pc = side ? 0x51014 : 0x50d88;
}

// Called immediately before a real damage subtraction. Preserve the native
// hit filters, score, drops and boss scripts (which test health before zero).
inline void damage(U root, bool side) {
    if (root < 0x80800 || root >= 0x82000 || !m[root] || rw(root + 12) >= 0xfff0)
        return;
    U id = rw(root + 2);
    if (!side && root >= 0x81800 && id == 0x1d && rw(0x704a) == 6) {
        // The standard underflow path would replace the final core with
        // debris before $6327E can signal the ending. Respect its shield.
        if (field::bounded() && rw(root + 12) >= field::coreThreshold)
            ww(root + 12, field::coreThreshold);
    } else if (side && (id == 0x40 || id == 0x48 || id == 0x4a || id == 0x4b || id == 0x4c)) {
        // The first boss resets to 599 when it changes form. Keep repeated
        // hits below the current threshold without causing a generic death.
        U threshold = id == 0x40 ? (m[root + 1] < 5 ? 600 : 300) : 100;
        ww(root + 12, std::min(rw(root + 12), threshold - 1));
    } else {
        ww(root + 12, 0);
    }
}
inline void intercept() {
    // Only at a loop boundary: return through the normal exit and fade.
    // Re-enter the dispatch *after* new-game initialization to retain score,
    // next extend, difficulty, lives and equipment in both views.
    if (destination >= 0) {
        if (pc == 0x52228 || pc == 0x52414) {
            pc = pc == 0x52228 ? 0x52366 : 0x5252c;
            return;
        }
        if (pc == 0x50156 || pc == 0x50192) {
            if (destination == toTitle) {
                ww(0x7122, 0);
                ww(0x7032, 0);
                pc = 0x50046;
                return;
            }
            ww(0x704a, 1 + destination / 2);
            ww(0x7120, destination % 2);
            ww(0x7122, 0);
            ww(0x7032, 0);
            destination = -1;
            pc = 0x5013a;
            return;
        }
    }
    switch (pc) {
    case 0x52228:
    case 0x52414:
        if (weapons && rw(0x80000) != 2)
            equip(pc == 0x52414);
        return;
    case 0x50712:
    case 0x5097a:
        if (infinite)
            pc = pc == 0x50712 ? 0x5072c : 0x50994;
        return;
    case 0x5063c:
    case 0x50858:
        // Pickups and the countdown for actual invincibility have already run.
        if (invincible)
            pc = pc == 0x5063c ? 0x50640 : 0x5085c;
        return;
    case 0x50750:
    case 0x509d2:
        if (weapons)
            pc = pc == 0x50750 ? 0x50776 : 0x509ee;
        return;
    }
    if (!power)
        return;
    switch (pc) {
    case 0x55986: case 0x559a2: case 0x56172: // linked flying targets
    case 0x55d92: case 0x55e76:              // bombs, stage 11 ground shots
        damage(reg[10], false);
        break;
    case 0x559c0: case 0x559da: case 0x56182:
        damage(reg[8], false);
        break;
    case 0x55bb2: case 0x56280:
        damage(reg[10], true);
        break;
    case 0x55bca: case 0x56290:
        damage(reg[8], true);
        break;
    case 0x57e0a: // a shot actually reached a closed gate switch
        ww(0x551cc, 0);
        break;
    }
}
} // namespace cheats
