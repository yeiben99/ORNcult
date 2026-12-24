#pragma once
#include <deque>
#include <type_traits>

// One snapshot per playable frame, immediately before the next input poll.
// Like Naious, retain the previous contents of changed 64-byte lines only.
namespace timeline {
constexpr int capacity = 10 * clockHz / ticks;
struct Change {
    U address;
    B before[64];
};
struct State {
    std::vector<Change> undo;
    std::vector<B> fm;
    std::vector<B> mdState;
    bool replaceMusic;
    U registers[16], ip, flags, input, timerAddress, interval, fraction, handlers[256], blank, line, writes;
    Module *module;
    int clock, cycles;
    bool irqPending;
    Navigation navigation;
    Activity feed;
    pickups::Tracker items;
    hitboxes::Frame contacts;
    alerts::Tracker warnings;
    cheats::Clock timing;
    Audio::Mixer mixer;
    double z1, z2, z3, dc;
    int pos, remain, divider, phaseAD, pan, index, level, produced;

    template <bool saving> void sync() {
        auto field = []<class T>(T &value, T &stored) {
            static_assert(std::is_trivially_copyable_v<T>);
            if constexpr (saving)
                std::memcpy(&stored, &value, sizeof(T));
            else
                std::memcpy(&value, &stored, sizeof(T));
        };
        field(reg, registers);
        field(pc, ip);
        field(sr, flags);
        field(active, module);
        field(frame, clock);
        field(cycle, cycles);
        field(buttons, input);
        field(timer, timerAddress);
        field(period, interval);
        field(phase, fraction);
        field(vectors, handlers);
        field(vblank, blank);
        field(raster, line);
        field(pending, irqPending);
        field(events, writes);
        field(nav, navigation);
        field(activity, feed);
        field(pickups::guide, items);
        field(hitboxes::current, contacts);
        field(alerts::tracker, warnings);
        field(cheats::timing, timing);
        field(audio.live, mixer);
        field(audio.replaceMusic, replaceMusic);
        audio.music.sync(mdState, saving);
        field(audio.pos, pos);
        field(audio.remain, remain);
        field(audio.divider, divider);
        field(audio.phase, phaseAD);
        field(audio.pan, pan);
        field(audio.index, index);
        field(audio.level, level);
        field(audio.produced, produced);
        field(audio.z1, z1);
        field(audio.z2, z2);
        field(audio.z3, z3);
        field(audio.adDC, dc);
        ymfm::ymfm_saved_state state(fm, saving);
        audio.chip.save_restore(state);
        if constexpr (!saving) {
            // Preferences, including F2, belong to the current session.
            prefs::apply();
            if (!nav.enabled)
                pickups::guide = {};
        }
    }
};
class Buffer {
    std::deque<State> states;
    std::vector<B> mirror;

  public:
    int depth() const { return states.empty() ? 0 : int(states.size()) - 1; }
    void capture() {
        if (!prefs::inSession()) {
            states.clear();
            return;
        }
        if (nav.map)
            return;
        if (!states.empty() && (nav.section != states.back().navigation.section ||
                                nav.lateral != states.back().navigation.lateral))
            states.clear();
        auto &now = states.emplace_back();
        now.sync<true>();
        if (states.size() == 1) {
            mirror.assign(m, m + sizeof m);
            return;
        }
        for (U page = 0; page < sizeof m; page += 4096) {
            if (!std::memcmp(m + page, mirror.data() + page, 4096))
                continue;
            for (U a = page; a < page + 4096; a += 64) {
                auto *old = mirror.data() + a;
                if (!std::memcmp(m + a, old, 64))
                    continue;
                auto &change = now.undo.emplace_back();
                change.address = a;
                std::memcpy(change.before, old, 64);
                std::memcpy(old, m + a, 64);
            }
        }
        if (depth() > capacity)
            states.pop_front();
    }
    bool stepBack() {
        if (!depth())
            return false;
        int previous = states.back().clock;
        for (const auto &diff : states.back().undo) {
            std::memcpy(m + diff.address, diff.before, 64);
            std::memcpy(mirror.data() + diff.address, diff.before, 64);
        }
        states.pop_back();
        states.back().sync<false>();
        // Drop discarded sound from the pause preview, including any time
        // spent inside the native map between two playable frames.
        if (!audio.recent.empty()) {
            int size = int(audio.recent.size());
            int samples = int(std::min<int64_t>(size, int64_t(previous - frame) * Audio::frames));
            audio.writePos = (audio.writePos + size - samples) % size;
            audio.available = std::max(0, audio.available - samples);
        }
        return true;
    }
};
} // namespace timeline
