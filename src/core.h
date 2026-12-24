#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
using U = uint32_t;
using B = uint8_t;
using I = int32_t;
extern U reg[16], pc, sr;
extern B m[1 << 24];
extern int cycle, frame;
U io(U);
void outio(U, U);
inline U rb(U a) {
    a &= 0xffffff;
    return a >= 0xe80000 ? io(a) : m[a];
}
inline U rw(U a) { return rb(a) * 256 + rb(a + 1); }
inline U rl(U a) { return rw(a) * 65536 + rw(a + 2); }
inline void wb(U a, U x) {
    a &= 0xffffff;
    if (a >= 0xe80000) {
        outio(a, x & 255);
        return;
    }
    // X68000 CRTC R21. The game can write all four text planes
    // in two passes. The address supplies only the offset in simultaneous mode.
    if (a >= 0xe00000 && (m[0xe8002a] & 1)) {
        U offset = a & 0x1ffff, planes = m[0xe8002b] >> 4;
        for (U i = 0; i < 4; i++)
            if (planes & (1u << i))
                m[0xe00000 + 0x20000 * i + offset] = x;
    } else
        m[a] = x;
}
inline void ww(U a, U x) {
    wb(a, x >> 8);
    wb(a + 1, x);
}
inline void wl(U a, U x) {
    ww(a, x >> 16);
    ww(a + 2, x);
}
inline void push(U x) {
    reg[15] -= 4;
    wl(reg[15], x);
}
inline U pop() {
    U t = rl(reg[15]);
    reg[15] += 4;
    return t;
}
U trap(U, U);
[[noreturn]] void stop(const char *);
extern "C" U invalid();
