#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
#include "../vendor/ymfm_opn.h"
#include "../vendor/z80.h"

namespace md {
// Displayed numbers are the cartridge's MUSIC test numbers (one-based).
// The port follows the X68000 score, including its repeated side tracks.
struct Song {
    int sector;
    const char *name;
    const char *scene;
};
inline constexpr Song songs[] = {
    {480, "Knights of Legend", "Stage 01"},
    {488, "Exceed", "Stage 03"},
    {504, "Take Strict Precautions", "Stage 07"},
    {512, "Illusion", "Stage 09"},
    {520, "An Irrevocable Dream", "Stage 11"},
    {528, "A Ray of Hope", "Stages 02, 06, 10"},
    {532, "Cruise Control", "Stages 04, 08"},
    {496, "A Cloud of Dust", "Stage 05"},
    {0, "Dark Side Requiem", "Mega Drive exclusive"},
    {536, "Big na Okata 1", "Stage 02 boss"},
    {540, "Big na Okata 2", "Stage 04 boss"},
    {544, "Big na Okata 3", "Stage 06 boss"},
    {552, "Big na Okata 5", "Stage 10 boss"},
    {556, "Big na Okata 6", "Final boss"},
    {564, "The Wind Blew All Day Long", "Opening"},
    {572, "Mission 2", "Top view clear"},
    {576, "Stage Clear", "Side view clear"},
    {580, "Game Over", "Game over"},
    {584, "Take Off One's Gloves", "Ending"},
    {568, "Super Version Tan Tan", "Configuration"},
    {548, "Big na Okata 4", "Stage 08 boss"}
};
struct Cartridge {
    std::vector<uint8_t> bytes;
    const char *region = nullptr;
    std::filesystem::path source;
    bool enabled = true;
    bool load(const std::filesystem::path &path);
    bool configured();
    bool remember() const;
};
struct PSG {
    int latch = 0, period[4]{}, counter[4]{}, level[4]{}, amplitude[4]{}, noise = 0x8000;
    void write(uint8_t data);
    int tick();
};
struct State {
    z80_t cpu{};
    uint64_t pins = 0;
    uint8_t ram[8192]{};
    PSG psg;
    int bank = 0, clocks = 0, irq = 0, sample = 0, busy = 0;
    int timers[2]{};
    int song = 0, left = 0, right = 0, mono = 0;
    double dc[2]{};
};
struct Player : ymfm::ymfm_interface {
    Cartridge cart;
    State state;
    ymfm::ym2612 chip;
    std::vector<uint8_t> reset;
    Player();
    bool play(int number, bool loop);
    void stop() { state.song = 0; }
    void render(int &left, int &right);
    void sync(std::vector<uint8_t> &data, bool saving);
    void ymfm_set_busy_end(uint32_t cycles) override { state.busy = (cycles * 7 + 14) / 15; }
    bool ymfm_is_busy() override { return state.busy > 0; }
    void ymfm_set_timer(uint32_t index, int32_t cycles) override {
        state.timers[index] = cycles < 0 ? 0 : cycles * 7;
    }
private:
    void clock();
    bool command(std::initializer_list<uint8_t> bytes);
};
} // namespace md
