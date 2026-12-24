#pragma once
#include "video.h"
#include "cheats.h"

namespace hitboxes {
enum View { Off, Outline, Filled };
enum Kind : B { Empty, Wall, Breakable, Ground, Enemy, Shot, Satellite, Bullet, Ship, Protected };
constexpr U colors[] = {0, 0xc298ff, zones::breakableColor, 0xff81df, 0xff606c,
                        0x91dcff, 0x86eb86, 0xffba39, 0x44fff1, 0x44fff1};
struct Box {
    int16_t x, y;
    B rx, ry;
    Kind kind;
    B slot;
};

// The game tests inclusive differences of centres, not two stored rectangles.
// Factor the thresholds into radii: 3+2=5 vs bullets, 3+6=9 vs enemies,
// 6+6=12 for shots, 10+2=12 and 10+6=16 for the satellites.
// Side view X is asymmetric across tests: 6+2=8 vs bullets, 6+8=14
// vs bodies and 4+8=12 for shots. The split is for display only.
struct Frame {
    Box boxes[128];
    int count, stage, camX, camY, layerX, layerY;
    U section;
    bool side, openGates, pixelWall;

    void add(U p, Kind kind, int x, int y, B rx, B ry) {
        if (x + rx < 0 || y + ry < 0 || x - rx >= W || y - ry >= H)
            return;
        boxes[count++] = {int16_t(x), int16_t(y), rx, ry, kind, B((p - 0x80000) / 64)};
    }
    void sprite(U p, Kind kind, B radius) {
        // A 16x16 sprite starts at the register coordinate minus 16.
        B across = side && kind == Enemy ? 8 : side && kind == Shot ? 4 : radius;
        add(p, kind, int16_t(rw(p + 16)) - 8, int16_t(rw(p + 18)) - 8, across, radius);
    }
    void capture(bool horizontal) {
        side = horizontal;
        section = nav.section;
        count = 0;
        stage = rw(0x704a);
        camX = rw(0x7000) >> (side ? 2 : 5);
        camY = rw(0x7002) >> 5;
        layerX = side ? rw(0x7018) / 4 : rw(0x7010) / 16;
        layerY = side ? rw(0x701a) / 4 : rw(0x7012) / 16;
        openGates = stage == 1 && rw(0x551ce);
        pixelWall = side && rw(0x7124);

        // $55CD2/$55DBA. Ground targets use the linked root's state.
        if (!side)
            for (U p = 0x81800; p < 0x82000; p += 64) {
                if (!m[p])
                    continue;
                U root = rl(p + 56);
                if (root < 0x81800 || root >= 0x82000 || !m[root] || m[root] == 0xfc)
                    continue;
                U id = rw(root + 2);
                if ((id < 0x10 || id > 0x14) && rw(root + 12) != 0x63)
                    sprite(p, Ground, 6);
            }
        // $54F88/$5523C. Include linked parts and indestructible hazards.
        // Exclude loose items, harmless effects and slots disabled by $FFFE.
        for (U p = side ? 0x80800 : 0x80e00; p < 0x81800; p += 64) {
            if (!m[p] || rw(p + 12) == 0xfffe)
                continue;
            U id = rw(p + 2);
            if (side ? (id < 0x7f && id != 0x11) : (id < 0x7e && rw(p + 22) <= 0x2f5))
                sprite(p, Enemy, 6);
        }
        // $55694/$55A56. The last six overhead slots are bombs and hit
        // ground objects only on tick 16. Stage 6 uses direct fire instead.
        for (U p = 0x80100; p < 0x80600; p += 64) {
            if (!m[p])
                continue;
            U id = rw(p + 2);
            if (side ? (id && id != 11)
                     : (p < 0x80480 ? m[p + 3] != 10 : stage != 6 && rw(p + 10) == 16))
                sprite(p, Shot, 6);
        }
        // $5608E/$56198. Both options intercept bullets and hit bodies.
        for (U i = 0; i < std::min(2u, rw(side ? 0x7108 : 0x7106)); ++i)
            sprite(0x80080 + i * 64, Satellite, 10);
        // $54F56/$552C8. Each view has a different 32-entry projectile pool.
        U shots = side ? 0x81800 : 0x80600;
        for (U p = shots; p < shots + 32 * 64; p += 64)
            if (m[p])
                sprite(p, Bullet, 2);
        if (!rw(0x80000))
            add(0x80000, rw(0x7168) || cheats::protectedShip() ? Protected : Ship, side ? int(rw(0x80010)) : 128,
                side ? int(rw(0x80012)) - 8 : 128, side ? 6 : 3, 3);
    }

    field::Terrain terrain() const {
        return {stage, layerX, layerY, camX, camY, openGates};
    }
    bool solid(int x, int y) const {
        if (side) {
            // $552F4 checks the cell under the ship and the one 8px ahead.
            // $55348 also samples the moving graphics plane when enabled.
            if (m[0xc0000 + ((camX + x) >> 3) * 32 + (y >> 3)] > 0x29)
                return true;
            return pixelWall && rw(0xc80000 + ((layerY + y) & 511) * 1024 + ((layerX + x) & 511) * 2) > 1;
        }
        return terrain().solid(x, y);
    }
};
inline Frame current{};

// Each object gets an ID so adjacent boss segments keep their own contours.
// The CRT sampler resolves these IDs at output resolution, after curvature.
struct Overlay {
    B mask[W * H];
    Kind types[131];
    bool filled;
    void prepare(int mode, bool outside) {
        filled = mode == Filled;
        types[1] = Wall;
        types[2] = Breakable;
        auto terrain = current.terrain();
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                if (current.side) {
                    mask[y * W + x] = current.solid(x, y);
                    continue;
                }
                auto front = terrain.front(x, y);
                mask[y * W + x] = front == field::Breakable ? 2 : (front || terrain.back(x, y));
            }
        for (int i = 0; i < current.count; ++i) {
            const auto &b = current.boxes[i];
            types[i + 3] = b.kind;
            int left = std::max(0, b.x - b.rx), right = std::min(W, b.x + b.rx + 1);
            for (int y = std::max(0, b.y - b.ry); y <= std::min(H - 1, b.y + b.ry); ++y)
                std::fill(mask + y * W + left, mask + y * W + right, B(i + 3));
        }
        if (!outside) {
            std::fill_n(mask, 16 * W, 0);
            std::fill_n(mask + (H - 8) * W, 8 * W, 0);
        }
    }
    U paint(U base, B id, bool edge, int x, int y) const {
        Kind k = types[id];
        if (k == Protected) {
            if (!edge || ((x + y) & 4))
                return base;
        }
        if (edge)
            return zones::blend(base, colors[k], k == Wall ? 218 : 256);
        if (!filled)
            return base;
        return zones::blend(base, colors[k], k == Wall ? 58 : k == Ship || k == Bullet ? 129 : 82);
    }
};
} // namespace hitboxes
