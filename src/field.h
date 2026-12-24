#pragma once
#include "core.h"

// World coordinates are in pixels, modulo 2048. The 68000 adds 0x800
// (64 px) to the camera origin, not to the center of the playfield.
namespace field {
// Display 01 TOP, 02 SIDE, ... 10 SIDE, 11 TOP. Keep the native pair
// number for difficulty, disk addresses, map data and progression.
inline int stageNumber() {
    return std::clamp(2 * int(rw(0x704a)) - 1 + int(rw(0x7120) != 0), 1, 11);
}
inline int grid(int position) { return (position - 64) & 2047; }
inline int sector(int ship) { return grid(ship) >> 7; }
inline U record(int x, int y) { return 0x78000 + 8 * (sector(x) + sector(y) * 16); }
inline bool waves(U a) { return m[a] && m[a] != 99 && m[a + 4]; }

// The stage 1 collision plane has four cells per radar pixel. Read
// the same bytes tested by the game for ship ($550EE) and shot ($57DD8).
enum Material : B { Empty, Metal, Breakable, Gate, Switch };
// $57E2A and $5801E clear one cell ($30..$33) or a 2x2 block
// ($34..$3F). Both still collide with the ship until the shot lands.
inline Material foregroundMaterial(B tile) {
    return tile < 0x30 ? Empty : tile <= 0x3f ? Breakable : Metal;
}
inline Material classify(B v) {
    if (v < 0x40)
        return foregroundMaterial(v);
    if (v >= 0xf0)
        return Gate;
    return v <= 0x63 ? Switch : Metal;
}
inline Material material(int u, int v) {
    // $55014 and $55022 use camera + 64 while the ship marker is at
    // camera + 128. Correct the parallax offset before sampling the plane.
    U a = 0xc0000 + ((v - 8) & 255) * 1024 + ((u - 8) & 255) * 2;
    return std::max({classify(m[a]), classify(m[a + 1]), classify(m[a + 512]), classify(m[a + 513])});
}
inline int hitsLeft() { return rw(0x551cc) + 1; }
inline int gateTimer() { return rw(0x551ce); }

// $52392 changes both scroll axes from wrapping to saturating once the
// last DEFENSER falls. The camera, in 1/32 px, now spans 0..65535.
inline bool bounded() { return rw(0x704a) == 6 && !rw(0x7120) && rw(0x53472); }
// $6326E restores the shield to 98 until the four bases are down.
// $6327E ends the game below 10, before ordinary ground destruction.
constexpr int coreThreshold = 10, coreMax = 98 - coreThreshold + 1;

// $55012 samples (camera + 64) / 4. At twice the scroll speed this
// is (foreground + 128) / 8. Stage 11 tests two planes at (124,124).
inline B foregroundTile(int col, int row) {
    return m[0xc0000 + (row & 511) * 512 + (col & 511)];
}
inline bool movingWall(int col, int row) {
    return foregroundTile(col, row) >= 0x30;
}
inline bool fixedWall(int col, int row) {
    return m[0xa0000 + (row & 255) * 512 + (col & 255) * 2] & 128;
}
struct Terrain {
    int stage = 0, layerX = 0, layerY = 0, camX = 0, camY = 0;
    bool openGates = false;
    // A hit can open the gates after the last vblank terrain sample.
    bool switchesActive() const { return stage == 1 && !openGates && !gateTimer(); }
    explicit operator bool() const { return stage != 0; }
    Material front(int x, int y) const {
        B tile = foregroundTile((layerX + x) >> 3, (layerY + y) >> 3);
        if (stage == 1)
            return openGates && tile >= 0xf0 ? Empty : classify(tile);
        return foregroundMaterial(tile);
    }
    bool back(int x, int y) const {
        return stage == 6 && fixedWall((camX + x) >> 3, (camY + y) >> 3);
    }
    bool solid(int x, int y) const { return front(x, y) != Empty || back(x, y); }
};
inline int rank() { return rw(0x7048); }
inline int orbiters() { return rw(rw(0x7120) ? 0x7108 : 0x7106); }
inline int weaponBonus() {
    U a = rw(0x7120) ? 0x7036 : 0x702a;
    return (m[a] || m[a + 5]) ? 1 : 0;
}
inline const char *mode() {
    switch (int16_t(rw(0x704c))) {
    case -2:
        return "EASY";
    case 0:
        return "NORMAL";
    case 3:
        return "HARD";
    case 7:
        return "VERY HARD";
    default:
        return "";
    }
}
} // namespace field
