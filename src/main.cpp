#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "audio.h"
#include <vector>
#include <filesystem>
#include <string>
using Native = U (*)();
struct Module {
    const char *name;
    U base, size, drive, sector;
    Native *table;
    const B *sizes;
};
#include "../build/map.inc"

constexpr U diskSize = 77 * 2 * 8 * 1024;
B m[1 << 24], disks[2][diskSize];
U reg[16], pc = 0x2000, sr = 0x2000, buttons, history[32], steps;
constexpr U autoFireButton = 1u << 8; // host-only modifier for the normal fire bit
constexpr U focusButton = 1u << 9;
int cycle, frame;
bool pending;
U timer, period, phase, vectors[256], vblank, raster, events;
FILE *logFile;
bool testing;
B visited[0x80000 / 2];
U coverage = 0;
Module *active;
void irq(U addr);
#include "boot.h"
#include "navigation.h"
#include "activity.h"
#include "window.h"
void dump() {
    auto f = fopen("memory.bin", "wb");
    if (f) {
        fwrite(m, 1, sizeof m, f);
        fclose(f);
    }
}
[[noreturn]] void stop(const char *msg) {
    fprintf(logFile, "F%d %s module=%s pc=%06x op=%04x sr=%04x\n", frame, msg, active ? active->name : "?",
            pc, rw(pc), sr);
    for (int i = 0; i < 16; ++i)
        fprintf(logFile, "%c%d=%08x%c", i < 8 ? 'D' : 'A', i % 8, reg[i], i % 4 == 3 ? '\n' : ' ');
    for (int i = 0; i < 32; ++i)
        fprintf(logFile, " %06x", history[(steps + i) % 32]);
    fprintf(logFile, "\n");
    fflush(logFile);
    dump();
    exit(2);
}
extern "C" U invalid() { stop("uncompiled opcode"); }
U io(U a) {
    switch (a) {
    case 0xe9a001:
        // Keep the modifier with the sampled joystick even across a frame boundary.
        nav.autoFire = (buttons & autoFireButton) != 0;
        return ~buttons & 255;
    case 0xe9a003:
        return 255;
    case 0xe88001:
        return (cycle < 15500 ? 16 : 0) | (cycle & 8 ? 128 : 0);
    case 0xe90003:
        return 0;
    case 0xe80481:
        return 0;
    }
    return m[a];
}
void outio(U a, U x) {
    if (a == 0xe90003) {
        audio.sync();
        audio.chip.write_address(m[0xe90001]);
        audio.chip.write_data(x);
        events++;
    }
    if (a == 0xe80481 && (x & 2)) {
        for (int i = 0; i < 4; i++)
            if (m[0xe8002b] & (1 << i))
                memset(m + 0xc00000 + i * 0x80000, 0, 0x80000);
    }
    m[a] = x;
}
void load(U drive, U sector, U len, U dest) {
    fprintf(logFile, "F%d %x disk %u sector %u len %x dest %x\n", frame, pc, drive + 1, sector, len, dest);
    if (drive > 1 || sector >= 1232 || len > diskSize - sector * 1024 || dest > sizeof m ||
        len > sizeof m - dest)
        stop("disk range");
    boot::disk.read(drive, sector, len);
    memcpy(m + dest, disks[drive] + sector * 1024, len);
}
U trap(U id, U next) {
    U n = reg[0] & 255, arg = reg[1], a = reg[9], ch = reg[2];
    static int seen[256];
    if (seen[n]++ < 4)
        fprintf(logFile, "F%d %x TR%u:%02x d1=%x d2=%x d3=%x a1=%x\n", frame, pc, id, n, arg, ch, reg[3], a);
    if (id != 15)
        stop("trap");
    reg[0] = 0;
    switch (n) {
    case 0xb8: // IOCS LINE, the original map uses solid horizontal and vertical lines
    case 0xb9:
    case 0xba: {
        int left = rw(a), top = rw(a + 2), right = rw(a + 4), bottom = rw(a + 6);
        if ((n == 0xb8 && left != right && top != bottom) || right >= 512 || bottom >= 512 ||
            rw(a + 10) != 65535)
            stop("IOCS box");
        for (int y = top; y <= bottom; ++y)
            for (int x = left; x <= right; ++x)
                if (n == 0xba || x == left || x == right || y == top || y == bottom)
                    ww(0xc00000 + 1024 * y + 2 * x, rw(a + 8));
        break;
    }
    case 0x46:
        if ((ch >> 24) != 3 || ((ch >> 8) & 255) > 1 || !(ch & 255) || (ch & 255) > 8)
            stop("CHS");
        load((arg >> 8) & 15, ((ch >> 16) & 255) * 16 + ((ch >> 8) & 1) * 8 + (ch & 255) - 1, reg[3],
             a & 0xffffff);
        break;
    case 0x16: {
        int hi = (arg >> 8) & 255, lo = arg & 255;
        int row = (hi - (hi < 0xa0 ? 0x81 : 0xc1)) * 2 + (lo >= 0x9f);
        int col = lo >= 0x9f ? lo - 0x9f : lo - 0x40 - (lo >= 0x80);
        if (row >= 15)
            row -= 7;
        int index = row * 94 + col;
        if (index < 0 || index >= 7168)
            stop("font range");
        reg[0] = 0xf00000 + index * 32;
        break;
    }
    case 0x67:
        audio.sync();
        audio.stopPCM();
        break;
    case 0x60:
        audio.sync();
        audio.play(a & 0xffffff, arg, ch);
        break;
    case 0x66:
        audio.sync();
        reg[0] = audio.remain ? 2 : 0;
        break;
    case 0x10:
        m[0xe82401] = 1;
        break;
    case 0x2a:
        memset(m + 0xe00000, 0, 0x80000);
        break;
    case 0x80:
        reg[0] = vectors[arg & 255];
        vectors[arg & 255] = a;
        wl(4 * (arg & 255), a);
        break;
    // MFP Timer A, prescaler 200. One host step spans a nominal microsecond.
    case 0x6b:
        if (a && (arg & 0x700) != 0x700)
            stop("Timer A divider");
        timer = a;
        period = 50000 * ((arg & 255) ? arg & 255 : 256);
        break;
    case 0x6c:
        vblank = a;
        break;
    case 0x6d:
        raster = a;
        break;
    case 0x6e:
    case 0x6f:
    case 0x72:
    case 0x7d:
    case 0x90:
    case 0xaf:
    case 4:
        break;
    default:
        stop("IOCS");
    }
    return next;
}
void irq(U addr) {
    if (!addr || (sr & 0x700) >= 0x600)
        return;
    push(pc);
    reg[15] -= 2;
    ww(reg[15], sr);
    sr = (sr & ~0x700) | 0x2600;
    pc = addr;
}
#ifdef TF2_ROUTE_TEST
#include "../tests/route.h"
#endif
// Match the actual X68000 music buffer, not the current stage. The game
// also plays these scores from the sound test and loads bosses separately.
void musicCommand() {
    if (pc != 0x5c004) {
        // The timer clears the native play mask when a paced fade finishes.
        if (pc == 0x5c6f6 || !(reg[0] & 255)) {
            audio.sync();
            audio.music.stop();
        }
        return;
    }
    U address = reg[8] & 0xffffff;
    int number = 0;
    for (auto &song : md::songs) {
        if (song.sector && address <= sizeof m - 128 &&
            !memcmp(m + address, disks[0] + 1024 * song.sector, 128)) {
            number = int(&song - md::songs) + 1;
            break;
        }
    }
    audio.startMusic(number, (reg[0] & 255) != 0);
    if (testing)
        fprintf(logFile, "F%d music=%d from=%x stage=%d loop=%d\n", frame, number, address,
                field::stageNumber(), int(reg[0] & 255));
}
inline void step() {
#ifdef TF2_ROUTE_TEST
    routeProbe();
#endif
    pc &= 0xffffff;
    // Let the game reload the title music and configuration normally. Supply
    // just the two skip edges, never an action on the first menu option.
    if (cheats::destination == cheats::toTitle) {
        if (pc == 0x59cac || pc == 0x5a750)
            ww(pc == 0x59cac ? 0x70e8 : 0x5b1de, 32);
        if (pc == 0x5a7dc)
            cheats::destination = -1;
    }
    if ((pc == 0x5c004 || pc == 0x5c008 || pc == 0x5c6f6) && audio.music.cart.region)
        musicCommand();
    if (prefs::challenge && pc >= 0x50086 && pc <= 0x50230)
        ranked::observe(pc);
    if (extras::cinema::playing)
        extras::cinema::observe();
    else if (extras::simulation() || (pc >= 0x5a7dc && pc <= 0x5a856))
        extras::observe(pc);
    nav.observe(pc);
    if (pc == 0x531c4 || pc == 0x54318)
        nav.beginMovement(buttons & focusButton);
    if (nav.focused && pc >= 0x53204 && pc <= 0x543b0)
        nav.halveMovement(pc);
    if (cheats::enabled() && pc >= 0x50156 && pc <= 0x57e0a && !extras::simulation() &&
        !rw(0x52686))
        cheats::intercept();
    // Sample at the vblank sprite transfer, before contact handlers consume
    // shots or recycle parts. Also keep a sample for enabling the view in pause.
    if (pc == 0x534e2 || pc == 0x5454a) {
        hitboxes::current.capture(pc == 0x5454a);
        alerts::tracker.update(pc == 0x5454a);
    }
    activity.observe(pc);
    if (testing && pc == 0x562f8)
        fprintf(logFile, "F%d spawn=%x grid=%x rank=%u tick=%u\n", frame, reg[10],
                field::record(128 + rw(0x7000) / 32, 128 + rw(0x7002) / 32), rw(0x7048), rw(0x7040));
    if (!active || pc - active->base >= active->size) {
        active = nullptr;
        for (auto &v : modules)
            if (pc - v.base < v.size) {
                active = &v;
                break;
            }
        if (!active)
            stop("unknown PC");
    }
    if (pc & 1)
        stop("unaligned PC");
    history[steps++ % 32] = pc;
    U off = pc - active->base;
    if (testing && !visited[pc / 2]) {
        visited[pc / 2] = 1;
        ++coverage;
    }
    auto src = disks[active->drive] + active->sector * 1024 + off;
    U bytes = active->sizes[off / 2];
    if (!bytes || off + bytes > active->size)
        stop("invalid instruction");
    if (memcmp(m + pc, src, bytes))
        stop("modified instruction");
    pc = active->table[off / 2]();
}
void machineTick(U timerStep) {
    if (rw(0x80000) != 0)
        nav.clearFocus();
    cycle = 0;
    nav.keyboard();
    for (cycle = 0; cycle < ticks; cycle++) {
        if (cycle == 15500 && vblank)
            pending = true;
        if (pending && (sr & 0x700) < 0x600) {
            irq(vblank);
            pending = false;
        }
        if (timer && (phase += timerStep) >= period && (sr & 0x700) < 0x600) {
            phase -= period;
            irq(timer);
        }
        if (boot::disk.active() && boot::disk.wait(pc))
            continue;
        step();
    }
    audio.sync();
    if (nav.lateral)
        activity.trackShip();
    pickups::guide.update();
}
// One fixed-size output block per presentation, including at 50% and 200%.
// Share the FM/ADPCM sample budget across ticks. Carry taps and elapsed timer
// time across a held frame instead of dropping a weapon-switch input.
void runFrame() {
    auto &clock = cheats::timing;
    bool practice = prefs::playing() && !extras::simulation() && cheats::destination < 0;
    if (!practice || cheats::speed == 2)
        clock.fraction = 0;
    clock.fraction += practice ? cheats::speed + 2 : 4;
    int count = clock.fraction / 4;
    clock.fraction %= 4;
    audio.produced = 0;
    if (!count) {
        clock.latched |= buttons & ~focusButton;
        clock.skipped = true;
        cycle = ticks;
        audio.sync();
        return;
    }
    U held = buttons;
    if (practice)
        buttons |= clock.latched;
    U timerStep = (clock.skipped ? 2000 : 1000) / count;
    clock.latched = 0;
    clock.skipped = false;
    for (int i = 0; i < count; ++i) {
        audio.beginSample = Audio::frames * i / count;
        audio.sampleCount = Audio::frames * (i + 1) / count - audio.beginSample;
        machineTick(timerStep);
        buttons = held;
    }
    audio.beginSample = 0;
    audio.sampleCount = Audio::frames;
}
int main(int argc, char **argv) {
    SDL_SetMainReady();
    char *dir = SDL_GetBasePath();
    std::filesystem::current_path(std::u8string(reinterpret_cast<const char8_t*>(dir)));
    SDL_free(dir);
    logFile = fopen("runtime.log", "w");
    if (!logFile)
        return 1;
    auto f = fopen("disks.bin", "rb");
    if (!f || fread(disks, 1, sizeof disks, f) != sizeof disks)
        stop("missing disks");
    if (fread(m + 0xf00000, 1, 0x38000, f) != 0x38000)
        stop("font");
    fclose(f);
    load(0, 0, 1024, 0x2000);

    int limit = 0, displayFrames = 0;
    std::vector<U> replay;
    FILE *trace = nullptr;
    std::vector<int> captures;
    Window win;
    lang::select("en");
    if (argc > 2 && !strcmp(argv[1], "--test")) {
        if (const char *code = std::getenv("TF2_TEST_LANGUAGE"))
            lang::select(code);
        testing = true;
        prefs::apply();
        limit = atoi(argv[2]);
        if (limit <= 0 || limit > 1000000)
            return 1;
        trace = fopen("trace.jsonl", "w");
        if (!trace)
            stop("trace file");
        replay.resize(limit);
        if (argc > 3 && strcmp(argv[3], "-")) {
            auto input = fopen(argv[3], "r");
            if (!input)
                stop("replay missing");
            int first, last, mask;
            while (fscanf(input, "%d%d%d", &first, &last, &mask) == 3) {
                if (first < 0 || last <= first || (mask & ~239))
                    stop("replay range");
                for (int i = first; i < std::min(last, limit); i++)
                    replay[i] |= mask;
            }
            if (!feof(input))
                stop("invalid replay");
            fclose(input);
        }
        for (int i = 4; i < argc; i++)
            captures.push_back(atoi(argv[i]));
    } else {
        if (argc == 3 && !strcmp(argv[1], "--window-test"))
            displayFrames = atoi(argv[2]);
        win.open(displayFrames > 0);
    }
    boot::disk = {};
    boot::disk.enabled = limit ? std::getenv("TF2_TEST_BOOT") != nullptr
                               : !displayFrames && !(argc > 1 && !strcmp(argv[1], "--fast-boot"));
    for (frame = 0; !limit || frame < limit; ++frame) {
        if (limit) {
            if ((replay[frame] & 128) && (!frame || !(replay[frame - 1] & 128)))
                nav.request();
            buttons = replay[frame] & 111;
            if (buttons & 32)
                boot::disk.enabled = false;
        } else {
            if (!extras::simulation() && prefs::rewindAllowed())
                win.timeline.capture();
            do {
                if (!win.poll()) {
                    fclose(logFile);
                    return 0;
                }
            } while (win.paused || win.rewound || extras::reading || extras::watching || win.combatSuspended || ranked::overlay());
        }
        runFrame();
        // Fast-forward only the stage loader. Poll events regularly, including pause to exit.
        for (int i = 0; i < 15 && extras::loading && extras::result == extras::None; ++i) {
            ++frame;
            runFrame();
        }
        if (limit) {
            fprintf(trace,
                    "{\"tick\":%d,\"module\":\"%s\",\"pc\":%u,\"input\":%u,\"scroll\":[%u,%u],"
                    "\"audioEvents\":%u,\"stage\":%u,\"side\":%u,\"demo\":%u,\"score\":%u,\"lives\":%u,"
                    "\"state\":%u,\"gameTick\":%u,\"sprite\":%u}\n",
                    frame, active->name, pc, buttons, rw(0xe80018), rw(0xe8001a), events, rw(0x704a),
                    rw(0x7120), rw(0x52686), rl(0x7052), rw(0x704e), rw(0x80000), rw(0x7040), rw(0xeb0004));
            if (std::find(captures.begin(), captures.end(), frame) != captures.end()) {
                fprintf(logFile, "F%d xy=%d,%d nav=%d map=%d key=%d left=%d pc=%x\n", frame, rw(0x7000) / 32,
                        rw(0x7002) / 32, nav.overhead, nav.map, m[0x7069], rw(0x716a), pc);
                if (nav.overhead || nav.lateral)
                    fprintf(logFile, "F%d rank=%d mode=%d stock=%u sat=%d bonus=%d hits=%d gate=%d\n", frame,
                            field::rank(), int16_t(rw(0x704c)), rw(0x704e), field::orbiters(),
                            field::weaponBonus(), field::hitsLeft(), field::gateTimer());
                if (nav.overhead || nav.lateral)
                    for (auto &entry : activity.lines)
                        if (entry.name)
                            fprintf(logFile, "F%d feed=%s delta=%+d age=%d\n", frame, entry.name, entry.delta,
                                    activity.tick - entry.tick);
                for (const auto &h : pickups::guide.hints)
                    if (h.live)
                        fprintf(logFile, "F%d guide=%s item=%x center=%d,%d\n", frame,
                                h.kind == pickups::Soon    ? "soon"
                                : h.kind == pickups::Shoot ? "shoot"
                                                           : "collect",
                                h.tile, h.x, h.y);
                if (nav.overhead) {
                    const auto scene = radar::locate();
                    if (scene.nearest >= 0) {
                        auto t = scene.targets[scene.nearest];
                        for (int i = 0; i < scene.count; ++i) {
                            auto &base = scene.targets[i];
                            fprintf(logFile, "F%d base=%c distance=%dm hp=%d/%d\n", frame, base.letter(),
                                    base.meters(), base.hp, base.maxHp);
                        }
                        fprintf(logFile, "F%d bases=%d nearest=%d,%d\n", frame, scene.count, t.dx, t.dy);
                    }
                    for (int i = 0x81800; i < 0x82000; i += 64)
                        if (m[i] && rw(i + 2) == 15)
                            fprintf(logFile, "F%d def=%x pos=%d,%d life=%u record=%x\n", frame, i,
                                    rw(i + 24) / 32, rw(i + 26) / 32, rw(i + 12), rl(i + 52));
                }
                auto path = "frame-" + std::to_string(frame) + ".bmp";
                screenshot(path.c_str());
                if (std::getenv("TF2_TEST_DISPLAY"))
                    screenshotDisplay(("display-" + path).c_str());
            }
        } else {
            win.present();
            if (displayFrames == frame + 1) {
                ++frame;
                break;
            }
        }
    }
    if (trace) {
        fclose(trace);
        auto map = fopen("coverage.txt", "w");
        if (!map)
            stop("coverage");
        for (auto &v : modules)
            for (U off = 0; off < v.size; off += 2)
                if (visited[(v.base + off) / 2])
                    fprintf(map, "%s %06x L%s%u\n", v.name, v.base + off, v.name, off / 2);
        fclose(map);
        fprintf(logFile, "coverage=%u\n", coverage);
    }
    fprintf(logFile, "frames=%d fmWrites=%u fmPeak=%d adPeak=%d mixPeak=%d\n", frame, events, audio.fmPeak,
            audio.adPeak, audio.peak);
    fclose(logFile);
    return 0;
}
