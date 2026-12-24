// Private silent film. Render the player's own disks in a separate process.
// No gameplay state, demo input or timing is changed by watching the result.
#define main gameEntry
#include "../src/main.cpp"
#undef main
#include <webp/encode.h>
#include <webp/mux.h>
#include <cassert>

namespace film {
using namespace radar;
constexpr int frames = 500, ms = 40;
static_assert(frames * ms == tutorial::duration);
WebPAnimEncoder *encoder;
WebPConfig config;
int written;
U map[192][192], core[24][24];
SDL_Point bases[4];
void fill(int x, int y, int w, int h, U c) {
    assert(x >= 0 && y >= 0 && x + w <= W && y + h <= H);
    for (int j = 0; j < h; ++j)
        std::fill_n(pixels[y + j] + x, w, c);
}
void text(int x, int y, const char *s, U c, int size = 1) {
    glyphsAt(s, [&](int n, int i, int j) { fill(x + (n * 6 + i) * size, y + j * size, size, size, c); });
}
void centered(int y, const char *s, U c, int size = 1) {
    text(128 - (6 * int(strlen(s)) - 1) * size / 2, y, s, c, size);
}
void aim(int x, int y, int w, int h, U c) {
    for (int sx : {-1, 1})
        for (int sy : {-1, 1}) {
            int u = x + sx * w, v = y + sy * h;
            for (int i = 0; i < 2; ++i) {
                fill(u - (sx > 0 ? 6 : 0) - 1 + i, v - 1 + i, 9 - i * 2, 4 - 2 * i, i ? c : outline);
                fill(u - 1 + i, v - (sy > 0 ? 6 : 0) - 1 + i, 4 - i * 2, 9 - 2 * i, i ? c : outline);
            }
        }
}
void tag(int x, int y, const char *name, U c, bool left = false) {
    int w = int(strlen(name)) * 6 + 6, u = left ? x - 13 - w : x + 13;
    fill(left ? u + w : x, y - 1, 13, 3, outline);
    fill(left ? u + w : x, y, 13, 1, c);
    fill(u - 1, y - 7, w + 2, 15, outline);
    fill(u, y - 6, w, 13, c);
    text(u + 3, y - 3, name, outline);
}
void send(const char *headline, const char *subtitle) {
    bool top = written < 300;
    U c = top ? cyan : amber;
    fill(0, 0, W, 20, deep);
    fill(0, 19, W, 1, edge);
    fill(8, 5, 3, 10, c);
    text(16, 7, top ? "STAGE 01" : "STAGE 02", ink);
    const char *view = top ? "TOP VIEW" : "SIDE VIEW";
    text(249 - int(strlen(view)) * 6, 7, view, c);
    fill(0, 214, W, 42, deep);
    fill(0, 214, W, 1, edge);
    centered(221, headline, ink, 2);
    centered(242, subtitle, hot);
    // Brief dip to black between camera views. Never blink the instructions.
    int d = std::min({written, abs(written - 100), abs(written - 300), abs(written - 400), frames - written});
    if (d < 7)
        for (int y = 20; y < 214; ++y)
            for (auto &p : pixels[y])
                p = zones::blend(p, deep, (7 - d) * 32);
    WebPPicture pic;
    assert(WebPPictureInit(&pic));
    pic.width = W;
    pic.height = H;
    pic.use_argb = 1;
    assert(WebPPictureImportBGRX(&pic, reinterpret_cast<B *>(pixels), W * 4));
    assert(WebPAnimEncoderAdd(encoder, &pic, written * ms, &config));
    WebPPictureFree(&pic);
    ++written;
}
void overview() {
    // Restore the geography and objective positions from the stage tilemap
    // and DEFENSER records, shifting the wrap seam away from the four bases.
    auto s = locate();
    assert(s.count == 4);
    for (auto &t : s.targets)
        bases[t.id] = {32 + ((s.x + t.dx - 1632) & 2047) * 192 / 2048,
                       21 + ((s.y + t.dy - 1300) & 2047) * 192 / 2048};
    for (int j = 0; j < 192; ++j)
        for (int i = 0; i < 192; ++i) {
            int u = ((i * 2048 / 192 + 1632) & 2047) / 8;
            int v = ((j * 2048 / 192 + 1300) & 2047) / 8;
            int tile = rw(0xa0000 + (v * 256 + u) * 2) & 511;
            U color = rgb(rw(0xe82000 + 2 * m[0x90000 + tile * 128 + 0x39]));
            map[j][i] = zones::blend(color, deep, 121);
        }
    for (int n = 0; n < 100; ++n) {
        fill(0, 0, W, H, deep);
        for (int j = 0; j < 192; ++j)
            for (int i = 0; i < 192; ++i) {
                U c = map[j][i];
                if (!(j % 24) || !(i % 24))
                    c = zones::blend(c, sub, 68);
                pixels[21 + j][32 + i] = c;
            }
        for (int k = 0; k < 4; ++k) {
            if (n < 5 + k * 11)
                continue;
            auto [x,y] = bases[k];
            for (int j = 0; j < 24; ++j)
                std::copy_n(core[j], 24, pixels[y + j - 12] + x - 12);
            int r = 14 + std::max(0, 9 - (n - 5 - k * 11)) / 2;
            aim(x, y, r, r, hot);
            char id[] = {char('A' + k), 0};
            int u = x < 128 ? x + 21 : x - 34;
            fill(u - 1, y - 7, 15, 15, outline);
            fill(u, y - 6, 13, 13, hot);
            text(u + 4, y - 3, id, deep);
        }
        send("DESTROY ALL 4 BASES", "FIND A, B, C AND D ON YOUR RADAR");
    }
}
void advance(int mask) {
    buttons = mask;
    runFrame();
    ++frame;
}
void aerial() {
    // Run the same short pass twice. First take a clean thumbnail of the
    // core for the opening map, then replay from the same checkpoint.
    timeline::Buffer rewind;
    rewind.capture();
    for (int i = 415; i <= 580; ++i)
        advance(i < 495 ? 4 : 1);
    draw(true);
    int y = 128 + locate().targets[3].dy;
    for (int j = 0; j < 24; ++j)
        for (int i = 0; i < 24; ++i)
            core[j][i] = pixels[y - 24 + j * 2][104 + i * 2];
    overview();
    rewind.capture();
    assert(rewind.stepBack());
    int t = 414;
    for (int n = 0; n < 200; ++n) {
        // Slow the two releases down so the orange bomb and its landing
        // point can be followed separately from the forward-facing guns.
        int until = n < 100 ? 540 + n / 3 : 574 + (n - 100) / 3;
        while (t < until) {
            ++t;
            advance((t < 495 ? 4 : 1) | (t == 548 || t == 576 ? 32 : 0));
        }
        draw(true);
        if (n < 100) {
            int ty = 0;
            for (int a = 0x81800; a < 0x82000; a += 64)
                if (m[a] && rw(a + 16) == 128 && rw(a + 2) == 1 && rw(a + 18) < 120)
                    ty = rw(a + 18) - 8;
            if (t <= 562 && ty > 8 && ty < 110) {
                aim(128, ty, 19, 10, hot);
                tag(108, ty, "GROUND ENEMY", hot, true);
            }
            if (t >= 548 && t <= 562) {
                int by = int(rw(0x80580 + 18)) - 8;
                aim(128, by, 5, 5, cyan);
                tag(135, by, "BOMB", cyan);
            }
            send("PRESS FIRE", "YOU ALSO DROP AN AIR-TO-GROUND BOMB");
        } else {
            if (t < 591) {
                int cy = 128 + locate().targets[3].dy;
                aim(128, cy, 17, 18, hot);
                tag(109, cy, "BASE CORE", hot, true);
                if (t >= 576 && t < 589)
                    tag(135, rw(0x805c0 + 18) - 8, "BOMB", cyan);
            }
            if (t < 595)
                send("KEEP FIRING", "BOMB GROUND ENEMIES AND BASE CORES");
            else
                send("1 DOWN, 3 TO GO", "DESTROY ALL FOUR TO MOVE ON");
        }
    }
    assert(rw(0x711e) == 2 && rw(0x716a) == 3);
}
void horizontal() {
    cheats::power = 0;
    cheats::destination = 1;
    for (int i = 0; i < 500 && (cheats::destination >= 0 || !prefs::playing()); ++i)
        advance(0);
    assert(field::stageNumber() == 2);
    for (int t = 0; t <= 7974; ++t) {
        int action = t < 425 ? 0 : t < 438 ? 8 : t < 467 ? 32 : t < 484 ? 34 :
                     t < 515 ? 32 : t < 544 ? 33 : t < 582 ? 32 : t < 603 ? 34 :
                     t < 690 ? 32 : t < 710 ? 4 : t < 7790 ? 0 : 32;
        advance(action);
        if (t % 2)
            continue;
        if (t >= 438 && t < 638) {
            draw(true);
            send("DODGE AND SURVIVE", "AVOID WALLS AND ENEMY FIRE");
        } else if (t >= 7776) {
            draw(true);
            send("REACH THE BOSS", "DEFEAT IT TO CLEAR THE STAGE");
        }
    }
    assert(flight::boss(1).max == 501);
}
int record() {
    WebPAnimEncoderOptions opts;
    assert(WebPAnimEncoderOptionsInit(&opts));
    opts.anim_params.loop_count = 1;
    encoder = WebPAnimEncoderNew(W, H, &opts);
    assert(encoder && WebPConfigInit(&config));
    config.lossless = 1;
    config.method = 1;
    config.quality = 40;
    // Editing aids only. Isolate the last hit of the core and skip the
    // uneventful trip between the corridor and the first boss.
    cheats::invincible = cheats::power = 1;
    aerial();
    assert(written * ms == tutorial::sideStart);
    horizontal();
    assert(written == frames && WebPAnimEncoderAdd(encoder, nullptr, written * ms, nullptr));
    WebPData data{};
    assert(WebPAnimEncoderAssemble(encoder, &data));
    FILE *f = fopen("how-to-play.webp", "wb");
    assert(f && fwrite(data.bytes, 1, data.size, f) == data.size && !fclose(f));
    printf("HOW TO PLAY: %d ms, %zu bytes\n", written * ms, data.size);
    WebPDataClear(&data);
    WebPAnimEncoderDelete(encoder);
    return 0;
}
} // namespace film
int main(int argc, char **argv) {
    if(argc != 3 || strcmp(argv[1],"--make-tutorial"))
        return gameEntry(argc,argv);
    char test[]="--test", frames[]="415";
    char *args[]={argv[0],test,frames,argv[2],nullptr};
    if (int status=gameEntry(4,args)) return status;
    testing = false;
    logFile = stderr;
    return film::record();
}
