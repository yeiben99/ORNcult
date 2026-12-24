#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <type_traits>
#define CHIPS_IMPL
#include "md.h"

namespace md {
bool Cartridge::load(const std::filesystem::path &path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    constexpr int size = 512 * 1024;
    if (!file || (file.tellg() != size && file.tellg() != size + 512))
        return false;
    file.seekg(-size, std::ios::end);
    std::vector<uint8_t> data(size);
    if (!file.read(reinterpret_cast<char *>(data.data()), size))
        return false;
    if (!std::memcmp(data.data() + 256, "ESAG", 4)) {
        for (int i = 0; i < size; i += 2)
            std::swap(data[i], data[i + 1]);
    } else if (std::memcmp(data.data() + 256, "SEGA", 4)) {
        auto smd = data;
        for (int i = 0; i < size; i += 16384)
            for (int k = 0; k < 8192; ++k) {
                data[i + 2*k] = smd[i + 8192 + k];
                data[i + 2*k + 1] = smd[i + k];
            }
    }
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0))
        return false;
    uint8_t digest[32];
    BCRYPT_HASH_HANDLE hash{};
    bool failed = BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) ||
                  BCryptHashData(hash, data.data(), size, 0) ||
                  BCryptFinishHash(hash, digest, sizeof digest, 0);
    if (hash)
        BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (failed)
        return false;
    char hex[65];
    for (int i = 0; i < 32; ++i)
        snprintf(hex + i * 2, 3, "%02x", digest[i]);
    if (!strcmp(hex, "18f3de9df459b0b1e398f373c00d3004b4b247a2e683ff5577bf4cc30a732a39"))
        region = "USA / Europe";
    else if (!strcmp(hex, "4b3a8becebfddafb70781dd10c28d007fec7655d7200d0502e77deeccfed73c1"))
        region = "Japan";
    else
        return false;
    bytes.swap(data);
    source = path;
    enabled = true;
    return true;
}
bool Cartridge::configured() {
    std::ifstream config("megadrive.ini");
    std::string path;
    if (!std::getline(config, path) || path.empty())
        return false;
    try {
        if (!load(std::u8string(path.begin(), path.end())))
            return false;
        std::string mode;
        enabled = !std::getline(config, mode) || mode != "X68000";
        return true;
    } catch (const std::filesystem::filesystem_error &) {
        return false;
    }
}
bool Cartridge::remember() const {
    std::ofstream out("megadrive.tmp", std::ios::binary);
    auto str = source.u8string();
    out.write(reinterpret_cast<const char *>(str.data()), str.size());
    out << (enabled ? "\nMD\n" : "\nX68000\n");
    out.close();
    return out && MoveFileExW(L"megadrive.tmp", L"megadrive.ini", MOVEFILE_REPLACE_EXISTING);
}

// Mega Drive PSG, clocked once per 16 Z80 cycles.
void PSG::write(uint8_t data) {
    if (data & 128)
        latch = data >> 4 & 7;
    int channel = latch / 2;
    if (latch & 1) {
        static constexpr int volume[] = {1000,794,631,501,398,316,251,200,158,126,100,79,63,50,40,0};
        amplitude[channel] = volume[data & 15];
    } else if (channel == 3) {
        noise = 0x8000;
        period[3] = data & 7;
    } else {
        int &tone = period[channel];
        tone = data & 128 ? (tone & 1008) | (data & 15) : (tone & 15) | ((data & 63) << 4);
    }
}
int PSG::tick() {
    int sum = 0;
    for (int i = 0; i < 4; ++i) {
        if (--counter[i] <= 0) {
            if (i == 3) {
                int mode = period[3] & 3;
                counter[i] = mode == 3 ? 2 * std::max(1, period[2]) : 32 << mode;
                int feed = noise ^ ((period[3] & 4) ? noise >> 3 : 0);
                noise = (noise >> 1) | ((feed & 1) << 15);
                level[i] = noise & 1;
            } else {
                counter[i] = std::max(1, period[i]);
                level[i] ^= 1;
            }
        }
        sum += level[i] ? amplitude[i] : -amplitude[i];
    }
    return sum;
}

Player::Player() : chip(*this) {
    chip.reset();
    ymfm::ymfm_saved_state base(reset, true);
    chip.save_restore(base);
}
void Player::sync(std::vector<uint8_t> &data, bool saving) {
    if (!cart.region)
        return;
    static_assert(std::is_trivially_copyable_v<State>);
    if (!saving) {
        if (data.size() != reset.size() + sizeof(State)) {
            stop();
            return;
        }
        memcpy(&state, data.data() + reset.size(), sizeof state);
    }
    ymfm::ymfm_saved_state stream(data, saving);
    chip.save_restore(stream);
    if (saving) {
        auto *bytes = reinterpret_cast<const uint8_t *>(&state);
        data.insert(data.end(), bytes, bytes + sizeof state);
    } else
        chip.invalidate_caches();
}
void Player::clock() {
    auto &s = state;
    // Both music and modulation use the OPN2 timers, polled at Z80 $0A7E.
    for (int i = 0; i < 2; ++i)
        if (s.timers[i] && (s.timers[i] -= 15) <= 0) {
            s.timers[i] = 0;
            m_engine->engine_timer_expired(i);
        }
    if (s.busy)
        --s.busy;
    if (--s.irq <= 0)
        s.irq = 59736; // 3420 master cycles x 262 lines / 15
    if (s.irq > 59736 - 228)
        s.pins |= Z80_INT;
    else
        s.pins &= ~Z80_INT;
    s.pins = z80_tick(&s.cpu, s.pins);
    if (s.pins & Z80_MREQ) {
        uint16_t a = Z80_GET_ADDR(s.pins);
        if (s.pins & Z80_RD) {
            uint8_t v = a < 0x4000 ? s.ram[a & 8191] :
                        a < 0x6000 ? chip.read_status() :
                        a >= 0x8000 && s.bank < 16 ? cart.bytes[s.bank * 32768 + (a & 32767)] : 0xff;
            Z80_SET_DATA(s.pins, v);
        } else if (s.pins & Z80_WR) {
            uint8_t v = Z80_GET_DATA(s.pins);
            if (a < 0x4000)
                s.ram[a & 8191] = v;
            else if (a < 0x6000)
                chip.write(a & 3, v);
            else if (a < 0x6100)
                s.bank = (s.bank >> 1) | ((v & 1) << 8);
            else if (a == 0x7f11)
                s.psg.write(v);
        }
    }
    s.clocks = (s.clocks + 1) % 1008;
    if (!(s.clocks % 16))
        s.mono = s.psg.tick();
    if ((s.clocks * 15) % 1008 < 15) {
        ymfm::ym2612::output_data out;
        chip.generate(&out);
        s.left = out.data[0];
        s.right = out.data[1];
    }
}
bool Player::command(std::initializer_list<uint8_t> bytes) {
    for (int i = 0; state.ram[3] && i < 200000; ++i)
        clock();
    if (state.ram[3])
        return false;
    std::copy(bytes.begin(), bytes.end(), state.ram + 3);
    return true;
}
bool Player::play(int number, bool loop) {
    stop();
    if (!cart.region || number < 1 || number > int(std::size(songs)))
        return false;
    state = {};
    ymfm::ymfm_saved_state base(reset, false);
    chip.save_restore(base);
    chip.invalidate_caches();
    state.pins = z80_init(&state.cpu);
    // $6186 copies the original sound driver. Send its own boot commands,
    // then the same bank index and play mode as the MUSIC test at $70A2.
    memcpy(state.ram, cart.bytes.data() + 0x1a800, 0x1980);
    if (!command({10,0,7,128,0}) || !command({7,128,0}) || !command({8,243,0}) ||
        !command({9,0,uint8_t(number-1)}) || !command({1,uint8_t(loop ? 255 : 0)}))
        return false;
    state.song = number;
    return true;
}
void Player::render(int &left, int &right) {
    auto &s = state;
    s.sample += 53693175;
    while (s.sample >= 15 * 62500) {
        s.sample -= 15 * 62500;
        clock();
    }
    int out[2] = {s.left, s.right};
    for (int i = 0; i < 2; ++i) {
        s.dc[i] += (out[i] - s.dc[i]) * .001;
        out[i] = int((out[i] - s.dc[i]) * 1.65) + s.mono;
    }
    left = out[0];
    right = out[1];
}
} // namespace md
