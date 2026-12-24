#pragma once
#include "core.h"

// Follow the original overhead loop. The guest treats scan 01 as a
// press/release pair, first to enter and later to leave its map.
struct Navigation {
    U caption = 0, message = 0;
    bool config = false, firePrompt = false, titleLabels = false;
    U section = 0;
    bool lateral = false, overhead = false, map = false, requested = false, keyDown = false;
    bool enabled = true, mapReady = false;
    bool autoFire = false;
    // Included in the rewind snapshot. Side-view velocities use eighths
    // of a pixel. Alternate the rounding of odd diagonal components.
    int half[2]{};
    bool focused=false;
    void clearFocus(){ focused=false; half[0]=half[1]=0; }
    // A guest movement update can cross a host frame boundary between X and Y.
    void beginMovement(bool held) {
        if (held && !map && !rw(0x52686) && !rw(0x80000))
            focused=true;
        else
            clearFocus();
    }
    void halveMovement(U at) {
        int axis;
        switch(at) {
        // After the first doubling, before scroll, terrain and ship deltas
        // diverge. Stage 11 has two paths, before and after the fourth base.
        case 0x53204: case 0x53220:
        case 0x53250: case 0x53288:
        case 0x532dc: case 0x532fc:
            if(overhead)
                reg[0]=(reg[0]&0xffff0000u)|uint16_t(int16_t(reg[0])/2);
            return;
        case 0x54330: axis=0; break; // horizontal movement, before clamping
        case 0x543b0: axis=1; break;
        default: return;
        }
        if(!lateral)return;
        int delta=int16_t(reg[0])+half[axis];
        half[axis]=delta%2;
        reg[0]=(reg[0]&0xffff0000u)|uint16_t(delta/2);
    }
    // The native score and weapons survive the end of the controllable loop.
    // Track their text layer through the fade, independently of pause/input.
    bool hudPresent = false;
    // Retain letters when the guest clears the type of a destroyed base.
    int records[4]{}, maxHp[4]{}, locked = -1;
    void startStage() {
        locked = -1;
        int n = 0;
        for (int a = 0x78800; a < 0x79000 && n < 4; a += 8)
            if (m[a + 2] == 0x10) {
                // $639E2 loads the remaining counter, which the game later
                // writes back on despawn. Preserve its initial value for bars.
                maxHp[n] = m[a + 3] + 1;
                records[n++] = a;
            }
        while (n < 4) {
            records[n] = maxHp[n] = 0;
            ++n;
        }
    }
    void request() {
        if (overhead && rw(0x704a) < 6 && !rw(0x52686))
            requested = true;
    }
    void observe(U at) {
        switch (at) {
        case 0x51730: {
            // Return address points to the inline Shift-JIS line record.
            U a = rl(reg[15]);
            if (a >= 0x5922e && a <= 0x59b56 && !caption)
                caption = a;
            break;
        }
        // Rows 30 and 31 survive the title loop through the native fade.
        case 0x5a7a0: titleLabels = true; break;
        case 0x5a938: config = true; break;
        case 0x501c2: message = 1; break;
        case 0x50254: message = 2; break;
        case 0x5027a: firePrompt = true; break;
        case 0x5029e: firePrompt = false; break;
        case 0x50216: message = 3; break;
        case 0x50bf2: // overhead HUD, also restored on leaving the map
        case 0x50c58: // side HUD
            hudPresent = true;
            break;
        case 0x51382: // text VRAM clear complete
            caption = message = 0;
            firePrompt = config = titleLabels = false;
            hudPresent = false;
            break;
        case 0x57130: // overhead
        case 0x581d8: // side
            // BEQ after TST.W $571ec. Clear Z for FULL AUTO on this sample
            // only. The game still owns the option, repeat counter and weapons.
            if (autoFire)
                sr &= ~4u;
            break;
        case 0x50382: // original section initialization, including a restart
            clearFocus();
            ++section;
            break;
        case 0x52414:
            lateral = true;
            break;
        case 0x50186:
            lateral = false;
            break;
        case 0x52228:
            if (!overhead || lateral)
                startStage();
            lateral = false;
            overhead = true;
            break;
        case 0x52986:
            map = true;
            mapReady = false;
            keyDown = false;
            break;
        case 0x52c22:
            mapReady = true;
            break;
        case 0x52c2a:
            mapReady = keyDown = false;
            break;
        case 0x52d6a:
            map = false;
            requested = false;
            break;
        case 0x5014a:
        case 0x50040:
        case 0x50524:
            lateral = overhead = map = requested = keyDown = false;
            break;
        }
    }
    void keyboard() {
        if ((sr & 0x700) >= 0x600 || !vectors[0x4c])
            return;
        if (!keyDown && requested && overhead && (!map || mapReady)) {
            keyDown = true;
            requested = false;
        }
        if (bool(m[0x7069]) != keyDown) {
            m[0xe8802f] = keyDown ? 1 : 0x81;
            irq(vectors[0x4c]);
        }
    }
} nav;
