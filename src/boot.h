#pragma once
#include "core.h"

// Only the cold loader after $5A37E plays the sector-560 score. Let timer A
// run while the foreground waits for IOCS _B_READ. Every subsequent access
// (including a return from attract mode) keeps the port's instant transfers.
namespace boot {
constexpr int total = 715; // KiB requested by the ten reads through $5A444
constexpr int loopFrames = 888; // first $5CD36 after the eight voices start
struct Startup {
    bool enabled = false;
    int start = -1, end = 0, drive = 0;
    bool active() const { return enabled && start >= 0; }
    int elapsed() const { return frame - start; }
    int transferred() const { return std::min(total, elapsed() * total / loopFrames); }
    void read(U unit, U sector, U bytes) {
        if (!enabled)
            return;
        if (start < 0) {
            if (unit || sector != 1152)
                return;
            start = frame;
        }
        drive = int(unit);
        end += bytes / 1024;
    }
    bool wait(U address) {
        // The last read completes at the actual loop, not at a fixed timeout.
        // Leave headroom for the timer, but never stall on a missing interrupt.
        if (address == 0x5cd36 || elapsed() > loopFrames + 60) {
            enabled = false;
            return false;
        }
        return address == 0x59030 && (end >= total || transferred() < end);
    }
};
inline Startup disk;
} // namespace boot
