#pragma once
#include "rewind.h"
#include "controls.h"

namespace extras {
enum Result { None, Left, Failed };
inline bool title, reading, watching, pad, loading, fighting;
enum TitleRow { Start, Modes, Configuration, Extras, HowTo, Language, RowCount };
inline TitleRow focus = Start; // Start delegates to the native two-row cursor
inline int titleRow() { return focus == Start ? (rw(0x5a8d0) ? Configuration : Start) : focus; }
enum Tab { Controls, Manual, Journal, Rank, Cinema, History, TabCount };
inline Tab tab = Controls;
inline int manualPage;
inline int historyPage;
inline int page, passes, warmup;
inline int respawnDelay;
inline U defeated;
inline Result result;
inline U head;
inline bool simulation() { return loading || fighting; }

// Keep a separate title checkpoint. No combat frames enter the player's rewind history.
inline timeline::State checkpoint;
inline std::vector<B> ram;
inline std::vector<Audio::Source> samples;
inline int writePos, available;
inline void saveTitle() {
    ram.assign(m, m + sizeof m);
    checkpoint = {};
    checkpoint.sync<true>();
    samples = audio.recent;
    writePos = audio.writePos;
    available = audio.available;
}
inline void restoreTitle() {
    std::memcpy(m, ram.data(), sizeof m);
    checkpoint.sync<false>();
    audio.recent.swap(samples);
    audio.writePos = writePos;
    audio.available = available;
    title = reading = true;
    focus = Extras;
    buttons = 0;
}
} // namespace extras
#include "ranked.h"
namespace extras {
namespace cinema {
inline bool playing, paused, ending, entering, done;
inline void start() {
    saveTitle();
    playing = entering = true;
    title = paused = done = false;
    buttons = 0;
}
inline void close() {
    playing = paused = entering = done = false;
    restoreTitle();
}
// Switch at the title's joystick poll, outside any interrupt. Use the
// original JSRs and stack so the disk scripts own all fades and timings.
inline void observe() {
    if (entering && pc == 0x5a814) {
        reg[15] = 0x4000;
        pc = ending ? 0x50176 : 0x5007a;
        entering = false;
    } else if (!entering && pc == (ending ? 0x5017cu : 0x5a73eu))
        done = true;
}
} // namespace cinema
inline void begin() {
    saveTitle();
    reading = false;
    loading = true;
    result = None;
    defeated = respawnDelay = 0;
    head = passes = warmup = 0;
    buttons = 0;
}
inline void finish(Result outcome) {
    restoreTitle();
    loading = fighting = false;
    result = outcome;
}
inline bool live() { return head && m[head] == 255 && rw(head + 2) == 15; }
// The native damage counter starts at 39 and expires on underflow.
inline int hp() {
    if (!head)
        return respawnDelay ? 0 : 40;
    return live() ? int(rw(head + 12)) + 1 : 0;
}

// The title reads directions on a rising edge, then toggles the native two-row cursor.
// Keep the original confirmation, time-out and configuration paths for the first two rows.
inline void observe(U at) {
    if (at == 0x5a7dc)
        title = true;
    if (title) {
        if (at == 0x5a814 && (loading || ranked::starting)) {
            ww(0x5a8d0, 0);
            ww(0x5b1de, 32);
            focus = Start;
        }
        if (at == 0x5a82a) {
            int row = titleRow();
            if (row == Start && (reg[1] & 12) && !(reg[1] & 3))
                prefs::chosen = prefs::Preset((prefs::chosen + (reg[1] & 4 ? prefs::PresetCount - 1 : 1)) % prefs::PresetCount);
            else if (row == Language && (reg[1] & 12) && !(reg[1] & 3))
                lang::cycle(reg[1] & 4 ? -1 : 1);
            else {
                bool previous = reg[1] & 3 ? reg[1] & 1 : reg[1] & 4;
                row = (row + (previous ? RowCount - 1 : 1)) % RowCount;
            }
            focus = row == Configuration ? Start : TitleRow(row);
            ww(0x5a8d0, row == Configuration ? 0 : 1);
            ww(0x5a8ce, 0);
        }
        if (at == 0x5a838 && focus && (reg[0] & 32)) {
            reg[0] &= ~32u;
            ww(0x5a8ce, 0);
            reading = focus == Extras;
            if(reading) { tab=Controls; manualPage=0; controls::preview=-1; }
            watching = focus == HowTo;
            if (focus == Modes)
                ranked::open();
            if (focus == Language && !(reg[0] & 15))
                lang::cycle(1);
            result = None;
        }
        if (at == 0x5a846 || at == 0x5a856 || at == 0x5a7f0) {
            if (at == 0x5a846 && !loading && !prefs::challenge)
                prefs::startPreset();
            title = false;
            focus = Start;
        }
    }
    if (!simulation() || result != None)
        return;
    if (loading && frame - checkpoint.clock > 600)
        result = Failed;
    if (at == 0x50134) {
        // Keep the SHOT mode already loaded from CONFIGURATION.
        ww(0x704a, 1);
        ww(0x7120, 1);
        ww(0x704c, 0);
        ww(0x704e, 2);
    }
    if (at == 0x52414 && !warmup) {
        // A single column-zero event for the original $0F constructor at $6A0F8.
        std::memset(m + 0x78000, 0, 4096);
        ww(0x701c, 0);
    }
    if (at == 0x544aa)
        ww(0x701a, 0xfffe); // cancel the independent 1/2-pixel vertical parallax
    // Let the stage fade and the player entry complete before the first attack.
    if (at == 0x52414) {
        if (loading && ++warmup == 112) {
            m[0x78002] = 0x33;
            m[0x78003] = 6;
            m[0x78004] = 15;
            ww(0x7168, 0);
            loading = false;
            fighting = true;
        } else if (respawnDelay && !--respawnDelay) {
            // Replay just the spawn event after the explosion. The native allocator
            // builds a fresh chain with full health, leaving the stage and ship intact.
            wl(0x56faa, 0x78000);
        }
    }
    if (!fighting)
        return;
    // Replenish the reserve before the original death routine spends a ship.
    // Keep its normal explosion, re-entry and temporary invulnerability.
    if (at == 0x5097a)
        ww(0x704e, 3);
    if (at == 0x6a194) {
        head = reg[8];
        if (!passes)
            passes = 1;
        // Wait for the tail to clear the left edge. Keep its health and linked slots.
        if (int16_t(rw(head + 16)) <= -112) {
            ww(head + 16, 300);
            ++passes;
        }
    }
    if (at == 0x52524 && !respawnDelay) {
        if (!head) {
            // Retry the event if the eight object slots were still occupied.
            respawnDelay = 1;
        } else if (!live()) {
            ++defeated;
            head = 0;
            passes = 0;
            respawnDelay = 28;
        }
    }
}
} // namespace extras
