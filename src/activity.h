#pragma once
#include "field.h"

// Listen at the game's pickup handlers and at the return from its two rank
// routines. Reading just the inventory once per frame misses repeat pickups.
struct Activity {
    enum Kind { Item, Life, Loss, Change, Base };
    struct Line {
        const char *name = nullptr;
        Kind kind = Item;
        int tick = 0, delta = 0, newStage = 0;
    } lines[3];
    struct Popup {
        int tick = 0, delta = 0;
    } popups[3];
    struct State {
        int rank, stage, side, spares, sats, weapon;
    } prev{};
    bool initialized = false;
    int tick = 0, shipX = 128, shipY = 128;
    int waveTicks = 0;
    int protectionDuration = 0;
    int protectionWidth(int width) const {
        int left = rw(0x7168);
        if (!protectionDuration || !left || rw(0x80000) == 2)
            return 0;
        return std::min(width, (width * left + protectionDuration - 1) / protectionDuration);
    }
    // Per-segment timestamps survive pause and rewind. A base explosion can
    // advance the counter several times, even through zero, in one tick.
    struct Ground {
        int filled[8]{}, spawned = -100, missed = -100;
    } ground;
    void add(const char *text, Kind kind, int delta = 0) {
        lines[2] = lines[1];
        lines[1] = lines[0];
        lines[0] = {text, kind, tick, delta};
    }
    static const char *itemName(bool side, U tile) {
        static constexpr const char *top[] = {"INVINCIBILITY", "1UP",  "SATELLITE", "SAT SPEED", "LASER",
                                              "WIDE",          "FIVE", "DES",       "HUNT",      "MCM"};
        static constexpr const char *horizontal[] = {"LASER",     "MEGA",      "WAVE",          "AIM",
                                                     "S W",       "HUNT",      nullptr,         nullptr,
                                                     "SAT SPEED", "SATELLITE", "INVINCIBILITY", "1UP"};
        unsigned index = tile - (side ? 0x5b1 : 0x2f6);
        if (index >= (side ? std::size(horizontal) : std::size(top)))
            return nullptr;
        return side ? horizontal[index] : top[index];
    }
    void pickup(bool side, U tile) {
        auto name = itemName(side, tile);
        if (!name)
            return;
        if (tile == (side ? 0x5bc : 0x2f7))
            add(name, Life);
        else if (tile == (side ? 0x5b9 : 0x2f9) && !field::orbiters())
            add("SAT SPEED / NO SATELLITE", Item);
        else
            add(name, Item);
    }
    void trackShip() {
        if (!rw(0x7120)) {
            shipX = shipY = 128;
            return;
        }
        // The lateral ship consists of two adjacent 16px sprites.
        int x = rw(0x80010), y = int(rw(0x80012)) - 8;
        if (x > 0 && x < 272 && y > 0 && y < 256) {
            shipX = x;
            shipY = y;
        }
    }
    void update() {
        ++tick;
        trackShip();
        int side = rw(0x7120);
        // Start bright on entry and keep the pulse continuous between
        // adjacent wave sectors. This clock is part of the rewind snapshot.
        if (!side && field::waves(field::record(128 + rw(0x7000) / 32, 128 + rw(0x7002) / 32)))
            ++waveTicks;
        else
            waveTicks = 0;
        int a = side ? 0x7036 : 0x702a;
        State now{field::rank(),   int(rw(0x704a)),   side,
                  int(rw(0x704e)), field::orbiters(), (m[a] ? 1 : 0) | (m[a + 5] ? 2 : 0)};
        int delta = now.rank - prev.rank;
        if (initialized && delta && now.spares != 65535) {
            popups[2] = popups[1];
            popups[1] = popups[0];
            popups[0] = {tick, delta};
            bool life = now.spares / 2 != prev.spares / 2, sat = now.sats != prev.sats,
                 gun = bool(now.weapon) != bool(prev.weapon);
            bool stage = now.stage != prev.stage, mode = now.side != prev.side;
            const char *cause = nullptr;
            if (stage)
                cause = sat || gun ? "AND EQUIPMENT" : "STARTED";
            else if (mode)
                cause = side ? "SIDE VIEW EQUIPMENT" : "TOP VIEW EQUIPMENT";
            else if (life && gun)
                cause = "LIFE AND WEAPON LOST";
            else if (sat && gun)
                cause = "SATELLITE AND WEAPON";
            else if (sat && life)
                cause = "SATELLITE AND LIFE";
            else if (sat)
                cause = now.sats > prev.sats ? "SATELLITE" : "SATELLITE LOST";
            else if (gun)
                cause = now.weapon ? (now.weapon == 1 ? "LASER" : "HUNT")
                                   : (prev.weapon == 1   ? "LASER LOST"
                                      : prev.weapon == 2 ? "HUNT LOST"
                                                         : "GUNS LOST");
            else
                cause = "SPARE LIVES CHANGED";
            // Attach the signed change to the actual pickup/life event when
            // there is a single cause. Mixed changes get their own line.
            bool attached = false;
            if (!mode && !stage && int(life) + int(sat) + int(gun) == 1)
                for (auto &line : lines) {
                    if (!line.name || line.tick != tick - 1 || line.delta)
                        continue;
                    if ((life && (line.kind == Life || line.kind == Loss)) ||
                        ((sat || gun) && delta > 0 && !strcmp(line.name, cause))) {
                        line.delta = delta;
                        attached = true;
                        break;
                    }
                }
            if (!attached) {
                add(cause, Change, delta);
                if (stage)
                    lines[0].newStage = field::stageNumber();
            }
        }
        prev = now;
        initialized = true;
    }
    void observe(U pc) {
        switch (pc) {
        case 0x5031c:
            *this = Activity{};
            break;    // new game or demo
        case 0x50382: // new section, preserve previous equipment for comparison
            ground = {};
            protectionDuration = 0;
            waveTicks = 0;
            for (auto &p : popups)
                p = {};
            shipX = shipY = 128;
            break;
        case 0x50428: // initial protection
        case 0x50730: // overhead respawn
        case 0x509a8: // side respawn
        case 0x553de: // overhead pickup
        case 0x55554: // side pickup
            // MOVE.W #duration,$7168. Capture the full duration even if the
            // first decrement or a second pickup happens before presentation.
            protectionDuration = rw(pc + 2);
            break;
        case 0x56034: // immediately before incrementing $711E
            ground.filled[rw(0x711e) & 7] = tick + 1;
            break;
        case 0x56df2: // no free slot
            ground.missed = tick;
            break;
        case 0x56e1c: // capsule fully initialized
            ground.spawned = tick;
            break;
        case 0x55f32: { // $55F2C just decremented DEFENSER LEFT. A2 is the core.
            if (!nav.overhead || rw(0x7120))
                break;
            static constexpr const char *names[] = {"BASE A DESTROYED", "BASE B DESTROYED",
                                                    "BASE C DESTROYED", "BASE D DESTROYED", "BASE DESTROYED"};
            int record = int(rl(reg[10] + 0x34));
            auto slot = std::find(std::begin(nav.records), std::end(nav.records), record);
            add(names[record ? slot - nav.records : 4], Base);
            break;
        }
        case 0x553a8:
        case 0x5551e:
            pickup(pc == 0x5551e, rw(reg[8] + 0x16));
            break;
        case 0x50cd8:
            add("SCORE +1 UP", Life);
            break;
        case 0x50718:
        case 0x50980:
            add("LIFE -1", Loss);
            break;
        case 0x570bc:
        case 0x57072:
            update();
            break;
        }
    }
} activity;
