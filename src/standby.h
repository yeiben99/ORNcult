#pragma once
#include "radar.h"

namespace radar {
// Disk A illustrations use 256 GRB words, then (palette index, run - 1).
template <class Plot> void diskPicture(int sector,int blocks,Plot plot) {
    const auto *data = disks[0] + sector * 1024;
    int pos = 0;
    for (int i = 512; i < blocks * 1024 && pos < 256 * 256; i += 2) {
        int index = data[i], end = std::min(pos + data[i + 1] + 1, 256 * 256);
        U color = rgb((data[index * 2] << 8) | data[index * 2 + 1]);
        for (int k = pos; k < end; k++)
            plot(k % 256, k / 256, color, index);
        pos = end;
    }
}
template <class Plot> void titleLogo(Plot plot) {
    diskPicture(1200,12,[&](int x,int y,U color,int index){ if(index)plot(x,y,color); });
}
inline void panelHeader(bool rewindHint=false) {
    // Keep the original three letter groups at native resolution. Split
    // the long drop shadow between the two words for a single-line header.
    static const auto banner = [] {
        std::vector<U> art(PW * 72, deep);
        for (int j = 0; j < 72; ++j)
            for (int i = (4 - j) & 7; i < PW; i += 8)
                art[j * PW + i] = 0x112230;
        titleLogo([&](int x, int y, U color) {
            if (y >= 44 && y <= 106)
                art[(y - 44 + 4) * PW + 108 + x - 39] = color;
            else if (y >= 111 && y <= 174 && x >= 60 && x <= 191 && (x <= 101 || y >= 125))
                art[(y - 111 + 4) * PW + 297 + x - 60] = color;
            else if (y >= 184 && y <= 230 && x >= 112 && x <= 144)
                art[(y - 184 + 17) * PW + 437 + x - 112] = color;
        });
        return art;
    }();
    memcpy(panel, banner.data(), banner.size() * sizeof(U));
    if(rewindHint){
        for(int y=0;y<71;++y)
            std::copy_n(banner.data()+y*PW+108,362,panel[y]+16);
        box(378,0,PW-378,71,deep);
        box(386,9,2,53,edge);
        keycap(422,6,48,30,"LT");
        center(482,14,"/",sub);
        keycap(494,6,36,30,"R");
        lang::paint(lang::get("REWIND"),393,39,174,26,
                    [](int x,int y){panel[y][x]=cyan;},true,0,true);
    }else{
        for (int x : {16, 492}) {
            box(x, 35, 68, 2, edge);
            box(x, 41, 68, 1, edge);
            box(x == 16 ? x + 48 : x, 35, 20, 2, cyan);
        }
    }
    box(16, 71, 544, 1, edge);
}
// The original CRT is dark during the first reads. Keep the two drive
// indicators in the cabinet column, outside the game's display planes.
inline void diskPanel() {
    const auto &disk = boot::disk;
    box(0, 0, PW, PH, deep);
    heading(26, 108, "X68000", ink);
    right(550, 112, "DISK BOOT", cyan);
    for (int i = 0; i < 2; ++i) {
        int y = 172 + i * 143;
        bool reading = i == disk.drive;
        U led = reading ? (disk.elapsed() % 9 < 6 ? lime : 0x359a6b) : 0x244034;
        box(26, y, 524, 122, 0x172734);
        box(26, y, 524, 3, 0x354858);
        box(26, y + 119, 524, 3, outline);
        label(49, y + 22, i ? "DISK 2" : "DISK 1", reading ? ink : sub);
        right(493, y + 22, reading ? "READING" : "READY", reading ? lime : sub);
        box(508, y + 22, 18, 12, led);
        box(49, y + 56, 478, 20, outline);
        box(49, y + 76, 478, 2, edge);
        box(250, y + 53, 76, 26, outline);
        box(455, y + 91, 72, 15, edge);
        box(455, y + 91, 72, 2, sub);
    }
    int amount = disk.transferred();
    char text[24];
    snprintf(text, sizeof text, "%d%%", amount * 100 / boot::total);
    label(26, 492, "NOW LOADING", ink);
    right(550, 492, text, cyan);
    box(26, 528, 524, 10, card);
    box(26, 528, 524 * amount / boot::total, 10, cyan);
    box(26, 695, 524, 1, edge);
    keycap(94,726,92,36,controls::current?"A":"ENTER");
    lang::paint(lang::get("SKIP"),208,732,292,24,[](int i,int j){panel[j][i]=ink;});
}
inline void standby() {
    box(0, 0, PW, PH, deep);
    // Fixed stars. Never consume a value from the game's random sequence.
    U seed = 1988;
    for (int y = 72; y < PH - 52; y++) {
        for (int x = 0; x < PW; x++) {
            int dx = x - PW / 2, dy = y - PH / 2;
            int k = std::max(0, 100000 - dx * dx - dy * dy) / 4000;
            panel[y][x] = 0x050c16 + k * 0x000102;
            seed = seed * 1664525u + 1013904223u;
            if ((seed >> 22) == 0) {
                U star[] = {0x20344c, 0x304462, 0x486684, 0x7293b0};
                panel[y][x] = star[(seed >> 18) & 3];
            }
        }
    }
    // Dormant scope under the same title as the live radar.
    for (int j = -182; j <= 182; ++j)
        for (int i = -182; i <= 182; ++i) {
            double r = std::hypot(i, j);
            if (r <= 182 && (std::abs(r - 172) < 1 || std::abs(r - 114) < .7 ||
                             std::abs(r - 56) < .7 || !i || !j))
                panel[402 + j][288 + i] = r > 165 ? edge : 0x18394e;
        }
    box(141, 376, 294, 52, deep);
    heading(159, 391, "RADAR", sub);
    box(263, 396, 12, 12, 0x6a3645);
    box(265, 398, 8, 8, waveRed);
    if (!localized(352,391,"OFFLINE",ink,3,1,135))
        heading(326, 391, "OFF", ink);
    box(16, PH - 52, 544, 1, edge);
    center(PW / 2, PH - 33, "X68000", sub);
    box(0, PH - 2, PW, 2, edge);
}
} // namespace radar
