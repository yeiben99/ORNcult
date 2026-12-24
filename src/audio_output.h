#pragma once
#include <vector>

// Convert the 4 MHz / 64 chip stream once, at the device boundary.
// Keep both the FIR history and the rational clock across video frames.
struct AudioOutput {
    static constexpr int taps = 64, phases = 1024;
    int rate = 0, phase = 0, head = 0;
    double samples[taps][2]{};
    std::vector<double> kernel;
    std::vector<int16_t> result;
    bool playing = false;
    void configure(int hz) {
        rate = hz;
        if (rate == Audio::sampleRate)
            return;
        kernel.resize(taps * phases);
        result.reserve(2 * (1 + int64_t(Audio::frames) * rate / Audio::sampleRate));
        constexpr double pi = 3.14159265358979323846;
        double cutoff = 0.93 * std::min(1.0, double(rate) / Audio::sampleRate);
        for (int p = 0; p < phases; p++) {
            auto k = kernel.data() + p * taps;
            double sum = 0;
            for (int i = 0; i < taps; i++) {
                double x = i - (taps / 2 - 1) - double(p) / phases;
                double theta = 2 * pi * x / taps;
                double window = .42 + .5 * std::cos(theta) + .08 * std::cos(2 * theta);
                k[i] = window * (x == 0 ? cutoff : std::sin(pi * cutoff * x) / (pi * x));
                sum += k[i];
            }
            for (int i = 0; i < taps; i++)
                k[i] /= sum;
        }
    }
    void convert(const int16_t *src, int frames) {
        if (rate == Audio::sampleRate) {
            result.assign(src, src + 2 * frames);
            return;
        }
        result.clear();
        for (int n = 0; n < frames; n++) {
            head = (head + taps - 1) % taps;
            samples[head][0] = *src++;
            samples[head][1] = *src++;
            phase += rate;
            while (phase >= Audio::sampleRate) {
                phase -= Audio::sampleRate;
                auto k = kernel.data() + (int64_t(phase) * phases / rate) * taps;
                double l = 0, r = 0;
                for (int i = 0; i < taps; i++) {
                    auto s = samples[(head + i) % taps];
                    l += s[0] * k[i];
                    r += s[1] * k[i];
                }
                for (double v : {l, r})
                    result.push_back(int16_t(std::clamp(std::lround(v), -32768L, 32767L)));
            }
        }
    }
    void pause(SDL_AudioDeviceID dev) {
        if (playing) {
            SDL_PauseAudioDevice(dev, 1);
            playing = false;
        }
    }
    void endPreview(SDL_AudioDeviceID dev) {
        pause(dev);
        SDL_ClearQueuedAudio(dev);
        phase = head = 0;
        std::memset(samples, 0, sizeof samples);
    }
    void queue(SDL_AudioDeviceID &dev, bool smoke, uint64_t &target, double hz) {
        convert(audio.block, Audio::frames);
        U before = SDL_GetQueuedAudioSize(dev);
        if (!before && playing)
            pause(dev);
        U bytes = U(result.size() * sizeof(int16_t));
        if (SDL_QueueAudio(dev, result.data(), bytes) != 0) {
            SDL_CloseAudioDevice(dev);
            dev = 0;
            return;
        }
        U queued = before + bytes;
        if (!playing && queued >= 2 * bytes) {
            SDL_PauseAudioDevice(dev, 0);
            playing = true;
        }
        if (smoke || !playing)
            return;
        // Absorb small differences between the device and host clocks by
        // pacing the next frame, never by dropping audio or bending the pitch.
        if (queued > 4 * bytes)
            target += hz * .001;
        if (queued < 2 * bytes)
            target -= hz * .001;
        if (queued > 6 * bytes) {
            U start = SDL_GetTicks();
            while (SDL_GetQueuedAudioSize(dev) > 4 * bytes) {
                // A disconnected or stalled device must not freeze the game.
                if (SDL_GetTicks() - start > 200 || SDL_GetAudioDeviceStatus(dev) != SDL_AUDIO_PLAYING) {
                    SDL_CloseAudioDevice(dev);
                    dev = 0;
                    break;
                }
                SDL_Delay(1);
            }
            target = SDL_GetPerformanceCounter();
        }
    }
};
