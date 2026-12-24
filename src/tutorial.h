#pragma once
#include "journal.h"
#include <webp/demux.h>

namespace tutorial {
constexpr int sideStart = 12000, duration = 20000;
// The two videos share one lossless recording. Keep the title frozen while
// browsing stills, playing a single chapter or returning to the selector.
struct Player {
    std::vector<B> bytes;
    WebPAnimDecoder *decoder = nullptr;
    B *image = nullptr;
    Uint64 last = 0;
    int elapsed = 0, until = 0;
    bool side = false, choosing = true, paused = false;
    int start() const { return side ? sideStart : 0; }
    int length() const { return side ? duration - sideStart : sideStart; }
    ~Player() { close(); }
    void close() {
        WebPAnimDecoderDelete(decoder);
        decoder = nullptr;
        image = nullptr;
        bytes.clear();
        elapsed = until = 0;
        choosing = true;
        paused = false;
    }
    bool open() {
        close();
        std::ifstream file("how-to-play.webp", std::ios::binary | std::ios::ate);
        auto size = file.tellg();
        if (size <= 0 || size > 32 * 1024 * 1024)
            return false;
        bytes.resize(size_t(size));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char *>(bytes.data()), size))
            return false;
        WebPData source{bytes.data(), bytes.size()};
        WebPAnimDecoderOptions options;
        if (!WebPAnimDecoderOptionsInit(&options))
            return false;
        options.color_mode = MODE_BGRA;
        decoder = WebPAnimDecoderNew(&source, &options);
        WebPAnimInfo info;
        if (!decoder || !WebPAnimDecoderGetInfo(decoder, &info) ||
            info.canvas_width != W || info.canvas_height != H || !info.frame_count)
            return false;
        return show(true);
    }
    bool decode(int position) {
        while (until <= position) {
            if (!WebPAnimDecoderHasMoreFrames(decoder) ||
                !WebPAnimDecoderGetNext(decoder, &image, &until))
                return false;
        }
        return true;
    }
    bool show(bool preview) {
        choosing = preview;
        paused = false;
        elapsed = 0;
        // Skip the opening fade for the still. Decode from the beginning
        // on backward seeks since WebP may store only the changed pixels.
        int position = start() + (preview ? (side ? 2200 : 2900) : 0);
        if (position < until) {
            WebPAnimDecoderReset(decoder);
            until = 0;
        }
        if (!decode(position))
            return false;
        last = SDL_GetTicks64();
        return true;
    }
    void pause(bool on) {
        if (choosing)
            return;
        paused = on;
        last = SDL_GetTicks64();
    }
    bool update(Uint64 now) {
        if (choosing || paused)
            return true;
        elapsed += int(std::min<Uint64>(now - last, length()));
        last = now;
        return elapsed >= length() ? show(true) : decode(start() + elapsed);
    }
};
inline Player movie;

inline void controls() {
    using namespace radar;
    box(0, 0, PW, PH, deep);
    heading(24, 97, "HOW TO PLAY", ink);
    right(552, 101, movie.choosing ? "SELECT VIDEO" : movie.paused ? "PAUSED" : "PLAYING",
          movie.paused ? hot : cyan);
    bool side = movie.side;
    for (int i = 0; i < 2; ++i) {
        int y = 157 + 76 * i;
        bool active = side == bool(i);
        U accent = i ? amber : cyan;
        bool selected = active && movie.choosing;
        box(24, y, 528, 64, selected ? accent : active ? card : 0x0b1a27);
        box(24, y, 5, 64, active ? accent : edge);
        label(47, y + 25, i ? "02" : "01", selected ? deep : active ? accent : sub);
        heading(102, y + 21, i ? "SIDE VIEW" : "TOP VIEW", selected ? deep : active ? ink : sub);
        if (movie.choosing)
            right(485, y + 25, i ? "8 SEC" : "12 SEC", selected ? deep : sub);
        if (active)
            for (int j = -8; j <= 8; ++j)
                box(516, y + 32 + j, 13 - abs(j), 1, selected ? deep : accent);
    }
    label(24, 358, "GAME CONTROLS", cyan);
    box(24, 386, 528, 1, edge);
    auto row = [&](int y, const char *key, const char *action) {
        keycap(24, y, 164, 38, key);
        if (!localized(212,y+12,action,chill,2,0,336))
            label(212, y + 12, action, chill);
    };
    bool pad = extras::pad;
    row(411, pad ? "D-PAD" : "ARROWS", "MOVE");
    row(462, pad ? "X" : "Z", "FIRE");
    row(513, pad ? "A" : "SPACE", "FULL AUTO");
    if (movie.choosing) {
        label(24, 577, "VIDEO CONTROLS", cyan);
        box(24, 605, 528, 1, edge);
        row(624, pad ? "D-PAD" : "ARROWS", "SELECT VIDEO");
        row(675, pad ? "A" : "ENTER", "PLAY");
        row(726, pad ? "B" : "ESC", "BACK TO TITLE");
        return;
    }
    char time[24];
    label(24, 604, "VIDEO", cyan);
    int seconds = (movie.length() - movie.elapsed + 999) / 1000;
    snprintf(time, sizeof time, "%d SEC LEFT", seconds);
    right(552, 604, time, sub);
    box(24, 632, 528, 6, edge);
    box(24, 632, 528 * movie.elapsed / movie.length(), 6, side ? amber : cyan);
    row(675, pad ? "A" : "ENTER", movie.paused ? "RESUME" : "PAUSE");
    row(726, pad ? "B" : "ESC", "BACK TO VIDEOS");
}
} // namespace tutorial
