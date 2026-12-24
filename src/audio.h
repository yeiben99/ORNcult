#pragma once
#include "core.h"
#include <cmath>
#include <vector>
#include "../vendor/ymfm_opm.h"
#include "md.h"

// The driver schedules FM through the MFP. Advance both sound sources to
// the current guest time before changing the OPM registers or PCM state.
constexpr int clockHz = 1000000, ticks = 18000;
struct Audio : ymfm::ymfm_interface {
    static constexpr int rate = 4000000 / 64;
    struct Opm : ymfm::ym2151 {
        using ym2151::ym2151;
        // TF II lends FM channels to effects ($5C93E / $5CDD8, MSB first).
        // Clock once and read each channel once. Keep the two sums before
        // the YM3012 so the stock mix still rounds only once.
        void split(output_data &score, output_data &effects, B slots) {
            unsigned mask = 0;
            for (unsigned bit = 128; slots; bit >>= 1, slots >>= 1)
                if (slots & 1)
                    mask |= bit;
            m_fm.clock(fm_engine::ALL_CHANNELS);
            m_fm.output(score.clear(), 0, 32767, fm_engine::ALL_CHANNELS & ~mask);
            effects.clear();
            if (mask)
                m_fm.output(effects, 0, 32767, mask);
        }
    } chip;
    md::Player music;
    int soundtrack = 0;
    bool replaceMusic = false;
    void startMusic(int number, bool loop) {
        sync();
        replaceMusic = music.play(number, loop);
    }
    static constexpr int frames = 1125, sampleRate = rate;
    int16_t block[2 * frames];
    int volume = 80;
    // Approximate the line output in Outside X68000, fig. 9. Apply the
    // reconstruction filter before the pan switches. Preserve the filter
    // history between samples, drum hits, and video frames.
    struct Line {
        double dc = 0, low = 0;
        double process(double fm, double ad) {
            // 3.9 kOhm / 4.7 uF input coupling, 12 kOhm || 820 pF feedback.
            dc += (fm - dc) * (1 - std::exp(-1.0 / (sampleRate * 3900 * 4.7e-6)));
            low += (fm - dc + ad - low) * (1 - std::exp(-1.0 / (sampleRate * 12000 * 820e-12)));
            return low;
        }
    };
    enum Profile { LineOut, Internal, Monitor, Headphones, Direct, ProfileCount };
    static constexpr const char *names[] = {"LINE OUT", "INTERNAL", "CRT MONITOR", "HEADPHONES", "DIRECT"};
    int profile = LineOut, musicVolume = 100, fxVolume = 100, adpcmVolume = 100;
    // Keep the saved Sharp preference independent of the current soundtrack.
    bool profileLocked() const { return soundtrack != 0; }
    int outputProfile() const { return profileLocked() ? Direct : profile; }
    struct Source {
        Opm::output_data score, effects;
        int md[2];
        int16_t raw;
        B pan, song;
        bool replace;
        double ad;
    };
    struct Stereo {
        double channel[2];
    };
    // Speaker responses are listening models, not measured cabinet impulses.
    struct Filter {
        double dc = 0, dc2 = 0, low = 0, low2 = 0;
        static double follow(double &state, double input, double hz) {
            state += (input - state) * (1 - std::exp(-6.283185307179586 * hz / sampleRate));
            return state;
        }
        double process(double x, int profile) {
            if (profile == Internal) {
                x -= follow(dc, x, 300);
                x -= follow(dc2, x, 300);
                return follow(low2, follow(low, x, 5200), 5200);
            }
            if (profile == Monitor) {
                x -= follow(dc, x, 145);
                return follow(low2, follow(low, x, 10500), 10500);
            }
            // Front jack with an approximate 32-ohm load and 100 uF coupling.
            x -= follow(dc, x, 49.74);
            return follow(low, x, 18500);
        }
    };
    struct Mixer {
        Line line[2];
        Filter speaker[2];
        int last = -1, lastTrack = -1, fade = 0;
        Stereo previous{}, origin{};
        Stereo render(const Source &src, const Audio &settings) {
            int mode = settings.outputProfile();
            if (last != mode || lastTrack != settings.soundtrack) {
                speaker[0] = speaker[1] = {};
                line[0] = line[1] = {};
                if (last != -1) {
                    origin = lastTrack == settings.soundtrack ? previous : Stereo{};
                    fade = 256;
                }
                last = mode;
                lastTrack = settings.soundtrack;
            }
            Stereo out;
            for (int i = 0; i < 2; ++i) {
                int bgm = src.score.data[i], fx = src.effects.data[i];
                double musicGain = settings.musicVolume * .01, fxGain = settings.fxVolume * .01;
                double fm;
                if (settings.soundtrack && src.replace)
                    fm = src.md[i] * musicGain + ymfm::roundtrip_fp(fx) * fxGain;
                else if (settings.musicVolume == settings.fxVolume)
                    fm = ymfm::roundtrip_fp(bgm + fx) * musicGain;
                else
                    fm = ymfm::roundtrip_fp(int(std::lround(bgm * musicGain + fx * fxGain)));
                double gain = (src.pan & (1 << i)) ? settings.adpcmVolume * .01 : 0;
                out.channel[i] = mode == Direct ? fm + src.raw * gain : line[i].process(fm, src.ad * gain);
            }
            double mid = (out.channel[0] + out.channel[1]) * .5;
            for (int i = 0; i < 2; i++) {
                auto &x = out.channel[i];
                if (mode == Internal)
                    x = mid;
                if (mode == Monitor)
                    x = .76 * x + .24 * mid;
                if (mode != LineOut && mode != Direct)
                    x = speaker[i].process(x, mode);
                if (fade)
                    x += (origin.channel[i] - x) * (fade / 256.0);
            }
            if (fade)
                --fade;
            return previous = out;
        }
    } live, preview;
    // Audition uses its own filters and never ticks the game or either player.
    std::vector<Source> recent;
    int writePos = 0, available = 0, cursor = 0;
    bool listening = false;
    void enablePreview() { recent.resize(6 * sampleRate); }
    void listen(bool on) {
        listening = on && available > 0;
        if (listening) {
            cursor = 0;
            preview = {};
        }
    }
    void output(int j, Stereo mix, double gain, bool audition) {
        for (int i = 0; i < 2; i++) {
            int v = int(std::lround(mix.channel[i] * gain / 200.0));
            block[2 * j + i] = std::clamp(v, -32768, 32767);
            if (!audition)
                peak = std::max(peak, std::abs(v));
        }
    }
    const Source &previewSample() const {
        return recent[(writePos - available + cursor + int(recent.size())) % int(recent.size())];
    }
    void audition() {
        if (!listening)
            return;
        for (int j = 0; j < frames; j++) {
            // A short fade on both ends avoids clicks at the loop boundary.
            double gain = std::min({cursor, available - 1 - cursor, 512}) / 512.0;
            output(j, preview.render(previewSample(), *this), volume * gain, true);
            if (++cursor == available) {
                cursor = 0;
                preview = {};
            }
        }
    }
    double z1 = 0, z2 = 0, z3 = 0, adDC = 0;
    double reconstruct() {
        // MSM6258 12-bit predictor, 10-bit DAC. Bilinear transform at 62.5 kHz
        // of the three 68 kOhm sections (560, 180 and 1200 pF).
        double input = (level & ~3) * 16;
        double b = input * 0.007667998;
        double y = b + z1;
        z1 = 3 * b + 1.96516398 * y + z2;
        z2 = 3 * b - 1.30912700 * y + z3;
        z3 = b + 0.28261904 * y;
        adDC += (y - adDC) * (1 - std::exp(-1.0 / (sampleRate * 3700 * 0.47e-6)));
        return y - adDC;
    }

    int produced = 0, peak = 0, fmPeak = 0, adPeak = 0;
    int pos = 0, remain = 0, divider = 0, phase = 0, pan = 0, index = 0, level = 0;
    Audio() : chip(*this) { chip.reset(); }
    void stopPCM() { remain = phase = divider = level = 0; }
    void play(U address, U mode, U length) {
        if (address >= sizeof m || length > sizeof m - address)
            stop("ADPCM range");
        static const int divs[] = {16, 12, 8, 6, 4};
        pos = address * 2;
        remain = length * 2;
        divider = divs[std::min(4u, (mode >> 8) & 7)];
        pan = mode & 3;
        phase = index = level = 0;
    }
    void decode() {
        static const int step[] = {16,  17,  19,  21,  23,  25,   28,   31,   34,   37,  41,  45,  50,
                                   55,  60,  66,  73,  80,  88,   97,   107,  118,  130, 143, 157, 173,
                                   190, 209, 230, 253, 279, 307,  337,  371,  408,  449, 494, 544, 598,
                                   658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552};
        static const int adjust[] = {-1, -1, -1, -1, 2, 4, 6, 8};
        int code = (m[pos / 2] >> ((pos & 1) * 4)) & 15;
        ++pos;
        --remain;
        int v = step[index],
            delta = v / 8 + ((code & 1) ? v / 4 : 0) + ((code & 2) ? v / 2 : 0) + ((code & 4) ? v : 0);
        level = std::clamp(level + (code & 8 ? -delta : delta), -2048, 2047);
        index = std::clamp(index + adjust[code & 7], 0, 48);
    }
    int beginSample = 0, sampleCount = frames;
    void sync() {
        int count = beginSample + cycle * sampleCount / ticks;
        while (produced < count) {
            Source src{};
            chip.split(src.score, src.effects, m[0x7802]);
            src.replace = replaceMusic;
            if (replaceMusic && music.state.song) {
                src.song = B(music.state.song);
                music.render(src.md[0], src.md[1]);
                int gain = m[0x7807] ? std::max(0, 48 - m[0x7809]) : 48;
                for (int &sample : src.md)
                    sample = sample * gain / 48;
            }
            // Hold the final high nibble for a full DAC period after the
            // transfer completes. An explicit IOCS stop still cuts it off.
            if (divider && ++phase >= divider) {
                phase = 0;
                if (remain)
                    decode();
                else
                    stopPCM();
            }
            src.raw = int16_t((level & ~3) * 16);
            src.pan = B(pan);
            src.ad = reconstruct();
            for (int i = 0; i < 2; ++i)
                fmPeak = std::max(fmPeak, abs(ymfm::roundtrip_fp(src.score.data[i] + src.effects.data[i])));
            adPeak = std::max(adPeak, abs(int(src.ad)));
            if (!recent.empty()) {
                recent[writePos] = src;
                if (++writePos == int(recent.size()))
                    writePos = 0;
                if (available < int(recent.size()))
                    ++available;
            }
            output(produced, live.render(src, *this), volume, false);
            produced++;
        }
    }
} audio;
static_assert(ticks * int64_t(Audio::rate) == 1125LL * clockHz);
