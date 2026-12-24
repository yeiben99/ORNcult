#pragma once
#include "radar.h"
namespace pauseui {
struct Menu {
    int tab = 0, selected = 0;
    bool pad = false, peek = false, focusMissingMD = false;
    bool prompt = false, yes = false;
    const char *warning = nullptr;
    bool leave() const { return selected == prefs::counts[tab]; }
    auto &row() {
        static prefs::Row quit{"RETURN TO TITLE", nullptr, "END THIS RUN AND RETURN TO THE MAIN MENU",
                               nullptr, nullptr, 0, 0};
        return leave() ? quit : prefs::pages[tab][selected];
    }
    static bool wallsUnavailable() {
        return prefs::mapMode == 0 || (prefs::mapMode == 1 && !field::bounded());
    }
    static bool locked(const prefs::Row &r) {
        return !r.max || (!r.value && !audio.available) ||
               (r.value == &audio.profile && audio.profileLocked()) ||
               (r.value == &prefs::walls && wallsUnavailable());
    }
    void page(int step) {
        focusMissingMD = false;
        tab = (tab + prefs::TabCount + step) % prefs::TabCount;
        if (tab == prefs::Cheats)
            cheats::stage = field::stageNumber() - 1;
        selected = 0;
        warning = nullptr;
        audio.listen(false);
    }
    void move(int step) {
        focusMissingMD = false;
        int n = prefs::counts[tab] + 1;
        selected = (selected + n + step) % n;
        warning = nullptr;
    }
    void adjust(int step) {
        if (leave()) {
            if (!step) {
                prompt = true;
                peek = yes = false;
                audio.listen(false);
            }
            return;
        }
        auto &r = row();
        warning = nullptr;
        if (r.value == &audio.soundtrack && !audio.music.cart.region) {
            // The focus may visit the locked choice. Only a verified cart
            // can switch the mixer or force the Direct output profile.
            focusMissingMD = step ? step > 0 : !focusMissingMD;
            return;
        }
        if (locked(r))
            return;
        if (!r.value) {
            if (r.max)
                audio.listen(step ? step > 0 : !audio.listening);
            return;
        }
        int &v = *r.value;
        if (r.value == &cheats::stage && !step) {
            prompt = true;
            peek = yes = false;
        } else if (r.value == &cheats::speed)
            v = step ? std::clamp(v + step, 0, r.max) : r.initial;
        else if (r.slider())
            v = step ? std::clamp(v + 5 * step, 0, 100) : r.initial;
        else if (r.max == 1)
            v = step ? step > 0 : !v;
        else
            v = (v + (step ? step : 1) + r.max + 1) % (r.max + 1);
        prefs::apply();
    }
    const char *tip() {
        using namespace prefs;
        if (warning)
            return warning;
        auto &r = row();
        if (r.value == &audio.soundtrack && !audio.music.cart.region)
            return "ADD A MEGA DRIVE ROM IN THE LAUNCHER";
        if (tab == Assists && selected && !aids)
            return "TURN ON ALL ASSISTS TO USE THIS";
        if (r.value == &hud) {
            constexpr const char *names[] = {"ORIGINAL HUD ON THE PLAYFIELD", "ORIGINAL HUD IN THE FRAME",
                                             "SCORE AND SIX WEAPON SLOTS"};
            return names[hud];
        }
        if (r.value == &side && side == 2)
            return "CENTER HIDES THE SIDE PANEL";
        if (r.value == &aspect) {
            if (aspect == Standard) return "CLASSIC CRT";
            if (aspect == Square) return "SQUARE PIXELS";
        }
        if (r.value == &mapMode) {
            constexpr const char *desc[] = {"HIDE THE MAP AND BASE LIST", "JUST YOUR SHIP AND THE BASES",
                                            "SHOW SECTORS AND WAVE ZONES", "SHOW ZONES AND ENEMY SPRITES"};
            return desc[mapMode];
        }
        if (r.value == &walls && wallsUnavailable())
            return "USE ZONES OR WAVES FOR WALLS";
        if (r.value == &items && items == 1)
            return "MARK ITEMS WITHOUT GUIDE LINES";
        if (r.value == &items && items == 2)
            return "SHOW RINGS AND ENTRY WARNINGS";
        if (r.value == &entryWarnings && entryWarnings)
            return entryWarnings == 1 ? "SIDE STAGES AND FINAL BOSS SHOTS" : "INCLUDE TOP VIEW ENEMY ENTRIES";
        if (r.value == &crt::strength && !crt::scan)
            return "ENABLE SCANLINES FOR INTENSITY";
        if (r.value == &audio.profile) {
            if (audio.profileLocked())
                return "MEGA DRIVE ALWAYS USES DIRECT";
            constexpr const char *names[] = {"STEREO LINE OUTPUT", "BUILT-IN MONO SPEAKER",
                                             "STEREO MONITOR SPEAKERS", "FRONT HEADPHONE JACK",
                                             "RAW CHIP MIX"};
            return names[audio.profile];
        }
        return r.tip;
    }
    // Section titles are drawn between rows. They never receive input.
    static void section(prefs::Area area, int y) {
        using namespace radar;
        U accent = area == prefs::Minimap ? cyan : area == prefs::Action ? amber : 0xc2afff;
        const char *name = area == prefs::Minimap  ? "MINIMAP"
                           : area == prefs::Action ? "ACTION SCREEN"
                                                   : "SIDE PANEL";
        int x = 36, cy = y + 15;
        if (area == prefs::Minimap) {
            for (int j = -9; j <= 9; ++j)
                for (int i = -9; i <= 9; ++i) {
                    int d = i * i + j * j;
                    if ((d >= 56 && d <= 90) || (!i && abs(j) <= 4) || (!j && abs(i) <= 4))
                        box(x + i, cy + j, 1, 1, accent);
                }
            box(x + 3, cy - 5, 3, 3, accent);
        } else if (area == prefs::Action) {
            static constexpr int ship[] = {0x010, 0x010, 0x038, 0x038, 0x07c, 0x0ee, 0x1ff, 0x1bb, 0x111};
            for (int j = 0; j < 9; ++j)
                for (int i = 0; i < 9; ++i)
                    if (ship[j] & (1 << i))
                        box(x - 9 + 2 * i, cy - 9 + 2 * j, 2, 2, accent);
        } else {
            for (int i = -1; i <= 1; i++) {
                box(x - 9, cy + i * 6 - 1, 4, 3, accent);
                box(x - 3, cy + i * 6 - 1, 13, 3, accent);
            }
        }
        label(58, cy - 7, name, accent);
        int start = 70 + 13 * int(strlen(name));
        box(start, cy - 1, 558 - start, 2, crt::shade(accent, 95));
    }
    void compose() {
        using namespace radar;
        box(0, 0, PW, PH, deep);
        for (int x : {25, 36})
            box(x, 81, 6, 21, cyan);
        heading(62, 81, "PAUSED", ink);
        box(282, 76, 268, 30, leave() ? cyan : card);
        for (int j = 0; j < 7; ++j)
            box(303 - j, 83 + j, 2 * j + 1, 1, leave() ? deep : cyan);
        box(302, 90, 3, 8, leave() ? deep : cyan);
        center(426, 84, "RETURN TO TITLE", leave() ? deep : ink);
        for (int i = 0; i < prefs::TabCount; i++) {
            int x = 18 + 135 * i;
            box(x, 110, 133, 33, tab == i ? 0x173b4a : card);
            center(x + 66, 119, prefs::tabs[i], tab == i ? ink : sub);
            box(x, 141, 133, 3, tab == i ? cyan : edge);
        }
        const bool assists = tab == prefs::Assists;
        const int pitch = assists ? 19 : tab == prefs::Sound ? 43 : 49;
        int y = assists ? 148 : 154;
        prefs::Area area = prefs::General;
        for (int i = 0; i < prefs::counts[tab]; ++i) {
            auto &opt = prefs::pages[tab][i];
            bool current = i == selected;
            if (opt.area != area) {
                area = opt.area;
                section(area, y);
                y += 30;
            }
            int baseline = y + (pitch - 16) / 2;
            int value = opt.value ? *opt.value : int(audio.listening);
            if (opt.value == &audio.profile)
                value = audio.outputProfile();
            bool fixed = locked(opt);
            bool dim = fixed || (tab == prefs::Assists && i && !prefs::aids) ||
                       (opt.value == &crt::strength && !crt::scan);
            U color = current ? hot : dim ? faded : value || opt.max > 1 ? cyan : sub;
            box(18, y, 540, pitch - 3, current ? 0x21384a : i % 2 ? 0x0b1a27 : 0x102231);
            if (current)
                box(18, y, 5, pitch - 3, hot);
            U nameColor = current ? ink : dim ? faded : 0xb8cdda;
            if (!localized(41, baseline, opt.name, nameColor, 2, 0,
                           opt.value == &audio.profile && fixed ? 130 : opt.value == &audio.soundtrack ? 188 : 246))
                label(41, baseline, opt.name, nameColor);
            if (opt.value == &audio.profile && fixed)
                label(178, baseline, "LOCKED", sub);
            if (opt.value == &audio.soundtrack) {
                bool missing = !audio.music.cart.region;
                int focus = missing && current && focusMissingMD ? 1 : value;
                for (int k = 0; k < 2; ++k) {
                    int x = k ? 366 : 238, w = k ? 183 : 124;
                    bool unavailable = k && missing;
                    bool active = k == value && !unavailable;
                    box(x,y+3,w,34,active ? 0x184553 : 0x111d29);
                    if (current && focus == k)
                        box(x,y+35,w,2,hot);
                    if (unavailable) {
                        box(x+12,baseline+4,12,10,0x939ba2);
                        box(x+14,baseline-2,8,7,0x939ba2);
                        box(x+16,baseline,4,4,0x111d29);
                    }
                    center(x+w/2+(unavailable ? 10 : 0),baseline,opt.choices[k],
                           unavailable ? 0x939ba2 : active ? cyan : sub);
                }
            } else if (opt.slider()) {
                for (int k = 0; k < 20; k++)
                    box(314 + 7 * k, baseline, 5, 14, k * 5 < value ? color : edge);
                char s[8];
                snprintf(s, sizeof s, "%d", value);
                right(509, baseline, s, color);
            } else {
                auto name = !opt.max     ? "X68000"
                            : !opt.value ? (!audio.available  ? "NO AUDIO"
                                            : audio.listening ? "PLAYING"
                                                              : "OFF")
                                         : opt.choices[value];
                if (opt.value == &prefs::walls && wallsUnavailable())
                    name = "--";
                if (opt.value == &prefs::aspect)
                    lang::paint(name,315,baseline-6,202,26,[&](int x,int y){panel[y][x]=color;},true);
                else if (!localized(416, baseline, name, color, 2, 1, 202))
                    center(416, baseline, name, color);
            }
            if (current && !fixed && opt.value != &audio.soundtrack)
                for (int d : {-1, 1})
                    for (int j = -6; j <= 6; j++)
                        if ((opt.max > 1 && !opt.slider() && opt.value != &cheats::speed) ||
                            (d < 0 ? value > 0 : value < opt.max))
                            box(415 + d * (119 - abs(j)), baseline + 6 + j, 3, 2, hot);
            y += pitch;
        }
        if (tab == prefs::Cheats || prompt) {
            box(18, 455, 540, 133, card);
            if (prompt) {
                char s[44];
                snprintf(s, sizeof s, "%s STAGE %s?", cheats::stage + 1 == field::stageNumber() ?
                         "RESTART" : "JUMP TO", prefs::stages[cheats::stage]);
                center(288, 475, leave() ? "RETURN TO TITLE?" : s, hot);
                for (int i = 0; i < 2; ++i) {
                    int x = 89 + i * 206;
                    box(x, 516, 192, 48, i == yes ? cyan : edge);
                    center(x + 96, 533, i ? "YES" : "NO", i == yes ? deep : ink);
                }
            } else {
                label(33, 470, "STAGE SELECT", ink);
                right(540, 470, "11 STAGES", sub);
                for (int i = 0; i < 11; ++i) {
                    int x = 26 + i * 48;
                    bool target = cheats::stage == i && row().value == &cheats::stage;
                    box(x, 499, 44, 44, target ? hot : 0x1b3444);
                    char n[] = {char('0' + (i + 1) / 10), char('0' + (i + 1) % 10), 0};
                    center(x + 22, 512, n, target ? deep : i % 2 ? amber : cyan);
                    if (field::stageNumber() == i + 1)
                        box(x, 545, 44, 3, ink);
                }
                label(34, 560, "TOP", cyan);
                label(109, 560, "SIDE", amber);
                right(540, 560, "SESSION ONLY", sub);
            }
        }
        if (tab == prefs::Sound && !prompt) {
            box(18, 462, 540, 112, card);
            int song = audio.listening ? audio.previewSample().song : audio.music.state.song;
            bool replaced = audio.listening ? audio.previewSample().replace : audio.replaceMusic;
            if (audio.soundtrack && replaced && song) {
                label(40, 483, "MD", amber);
                char name[40];
                snprintf(name, sizeof name, "%02d  %s", song, md::songs[song - 1].name);
                for (auto &c : name) {
                    if (!c)
                        break;
                    if (c >= 'a' && c <= 'z')
                        c -= 'a' - 'A';
                }
                label(110, 483, name, ink);
            } else if (audio.soundtrack && replaced) {
                label(40, 483, "MD", amber);
                label(110, 483, "NO TRACK", sub);
            } else {
                label(40, 483, "X68000", cyan);
                label(161, 483, "YM2151 / MSM6258", ink);
            }
            char duration[12];
            snprintf(duration, sizeof duration, "%.1f SEC", double(audio.available) / Audio::rate);
            label(40, 527, duration, sub);
            for (int k = 0; k < 30; k++)
                box(163 + 12 * k, 527, 9, 14,
                    audio.available > k * (Audio::rate / 5) ? audio.listening ? lime : cyan : edge);
            if (audio.listening)
                box(163 + 360 * audio.cursor / (6 * Audio::rate), 523, 3, 22, ink);
        }
        box(18, 601, 540, 1, edge);
        if (prompt) {
            center(288, 625, leave() ? "CURRENT RUN AND REWIND WILL BE LOST" : "RESETS STAGE PROGRESS AND REWIND", hot);
            center(288, 658, leave() ? "KEEP SETTINGS AND HIGH SCORE" : "KEEPS LIVES, SCORE AND EQUIPMENT", ink);
        } else if (leave()) {
            center(288, 628, row().tip, hot);
        } else if (row().value == &prefs::hitboxView && !warning && prefs::aids) {
            auto swatch = [](int x, int y, const char *name, hitboxes::Kind kind) {
                box(x, y, 14, 14, hitboxes::colors[kind]);
                label(x + 21, y, name, ink);
            };
            swatch(26, 617, "SHIP", hitboxes::Ship);
            swatch(139, 617, "SHOTS", hitboxes::Shot);
            swatch(268, 617, "ENEMIES", hitboxes::Enemy);
            swatch(425, 617, "BULLETS", hitboxes::Bullet);
            swatch(26, 644, "WALLS", hitboxes::Wall);
            swatch(139, 644, "GROUND TARGETS", hitboxes::Ground);
            swatch(380, 644, "SATELLITES", hitboxes::Satellite);
            if (nav.overhead) {
                swatch(26, 673, "BREAKABLE", hitboxes::Breakable);
                label(186, 673, "DASHED SHIP MEANS INVINCIBLE", sub);
            } else
                label(26, 673, "DASHED SHIP MEANS INVINCIBLE", sub);
        } else if (row().value == &prefs::zoneOverlay && !warning && prefs::aids) {
            box(27, 626, 16, 16, zones::red);
            label(56, 628, "WAVE ZONE", waveRed);
            box(260, 626, 16, 16, zones::blue);
            label(289, 628, "NO WAVE", chill);
            label(27, 659, "TOP VIEW ONLY", sub);
        } else {
            auto shortcut=[&](int y,const char* code,const char* action){
                keycap(27,y,106,32,code);
                lang::paint(lang::get(action),147,y+3,400,24,[](int x,int y){panel[y][x]=chill;});
            };
            if(!warning && prefs::aids && row().value==&prefs::focusMove)
                shortcut(617,pad?"LB":"SHIFT","HOLD FOR HALF SPEED");
            else if (!localized(27,628,tip(),warning ? waveRed : chill,2,0,520))
                label(27, 628, tip(), warning ? waveRed : chill);
            if (row().value == &audio.soundtrack && !audio.music.cart.region)
                label(27,659,"THUNDER FORCE II  /  MEGA DRIVE",sub);
            else if (row().slider() || row().value == &cheats::speed)
                shortcut(657,pad?"A":"ENTER","RESET");
            else if (row().value == &cheats::stage)
                shortcut(657,pad?"A":"ENTER","GO TO STAGE");
            else if (tab == prefs::Sound && audio.listening)
                label(27, 659, "PREVIEW PLAYING", lime);
            else if (tab == prefs::Sound && audio.available)
                label(27, 659, "TURN ON PREVIEW TO LISTEN", sub);
            else
                shortcut(657,pad?"VIEW":"TAB","HOLD TO PREVIEW");
        }
        box(0, 701, PW, 99, 0x102231);
        auto key = [&](int x, int y, const char *s, const char *name) {
            int w = std::max(40,13 * int(controls::legend(s).size()) + 16);
            keycap(x,y,w,28,s);
            if (!localized(x+w+10,y+7,name,sub,2,0,(x==22?225:285)-w))
                label(x + w + 10, y + 7, name, sub);
        };
        if (prompt) {
            key(22, 714, pad ? "D-PAD" : "ARROWS", "CHOOSE");
            key(22, 755, pad ? "A" : "ENTER", "CONFIRM");
            key(263, 755, pad ? "B" : "ESC", "CANCEL");
            return;
        }
        key(22, 714, pad ? "LB/RB" : "Q/E", "TAB");
        key(263, 714, pad ? "D-PAD" : "ARROWS", locked(row()) ? "MOVE" : "ADJUST");
        if (leave() || !locked(row()))
            key(22, 755, pad ? "A" : "ENTER",
                row().slider() || row().value == &cheats::speed ? "RESET" : "SELECT");
        key(263, 755, pad ? "B" : "ESC", "RESUME");
    }
};
} // namespace pauseui
