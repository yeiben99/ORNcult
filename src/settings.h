#pragma once
#include "video.h"
#include "crt.h"
#include <fstream>
#include <charconv>
#include "lang.h"

// Preferences belong to the port. No menu state is written to the guest.
namespace prefs {
inline int hud = 2, side = 0, fullscreen = 0, vsync = 1;
enum Aspect { Standard, Square, Wide, Wider };
inline int aspect = Standard, focusMove = 1;
inline constexpr const char *aspects[] = {"4:3", "1:1", "7:5", "3:2"};
inline constexpr int aspectNum[] = {4,1,7,3}, aspectDen[] = {3,1,5,2};
inline int zoneOverlay = 0, barriers = 1, entryWarnings = 1;
inline int shipProtection = 1, panelProtection = 1;
inline int hitboxView = hitboxes::Off;
inline const char *hitboxNames[] = {"OFF", "OUTLINE", "FILLED"};
inline int sideMap = 2, nextLife = 1, stageInfo = 1;
inline const char *sideZoom[] = {"OFF", "WIDE", "NORMAL", "CLOSE"};
inline const char *zoneLevels[] = {"OFF", "LIGHT", "MEDIUM", "STRONG"};
inline int aids = 1, mapMode = 3, walls = 1, arrows = 2, items = 2, forecasts = 1, rank = 1, popup = 1,
           history = 1;
inline const char *hudNames[] = {"HUD IN", "HUD OUT", "HUD OUT EX"};
inline const char *sides[] = {"LEFT", "RIGHT", "CENTER"};
inline const char *toggles[] = {"OFF", "ON"};
inline const char *maps[] = {"OFF", "BASES", "ZONES", "WAVES"};
inline const char *targets[] = {"OFF", "FOCUS", "ALL"};
inline const char *guides[] = {"OFF", "RINGS", "GUIDED"};
inline const char *warningModes[] = {"OFF", "HORI + BOSS", "ALL ENEMIES"};
inline bool inSession() { return (nav.overhead || nav.lateral) && !rw(0x52686); }
inline bool playing() { return !nav.map && inSession(); }
inline bool challenge = false;
inline bool outside() { return !challenge && hud != 0 && nav.hudPresent; }
inline void apply() { nav.enabled = !challenge && aids != 0 && !(testing && std::getenv("TF2_TEST_NO_RADAR")); }
enum Tab { Visual, Assists, Sound, Cheats, TabCount };
enum Area { General, Minimap, Action, Panel };
struct Row {
    const char *name, *key, *tip;
    int *value;
    const char *const *choices;
    int max, initial;
    Area area = General;
    bool slider() const { return max == 100; }
};
inline Row visual[] = {
    {"HUD", "hud", "MOVE SCORE AND WEAPONS OUTSIDE", &hud, hudNames, 2, 2},
    {"GAME SIDE", "game_side", "POSITION THE PLAYFIELD", &side, sides, 2, 0},
    {"SCANLINES", "scanlines", "SELECT THE CRT SCAN PATTERN", &crt::scan, crt::scans, 2, crt::defaultScan},
    {"INTENSITY", "scan_strength", "SET THE SCANLINE STRENGTH", &crt::strength, nullptr, 100, crt::defaultStrength},
    {"PHOSPHOR MASK", "phosphor", "SET THE PHOSPHOR PATTERN", &crt::mask, crt::masks, 2, crt::defaultMask},
    {"CURVATURE", "curvature", "ADJUST THE CURVE OF THE GLASS", &crt::curve, crt::curves, 2, crt::defaultCurve},
    {"FULLSCREEN", "fullscreen", "SWITCH WINDOW MODE WITH F11", &fullscreen, toggles, 1, 0},
    {"V-SYNC", "vsync", "SYNC TO THE DISPLAY REFRESH", &vsync, toggles, 1, 1},
    {"ASPECT RATIO", "aspect_ratio", "ADJUST THE PLAYFIELD SHAPE", &aspect, aspects, 3, Standard},
};
inline Row assists[] = {
    {"ALL ASSISTS", "assists", "F2 TOGGLES YOUR SAVED SET", &aids, toggles, 1, 1},
    {"RADAR", "radar", "CHOOSE HOW MUCH THE MAP SHOWS", &mapMode, maps, 3, 3, Minimap},
    {"WALLS AND GATES", "walls", "SHOW SOLID TERRAIN ON RADAR", &walls, toggles, 1, 1, Minimap},
    {"SIDE RADAR", "side_radar", "SET THE SIDE VIEW MAP ZOOM", &sideMap, sideZoom, 3, 2, Minimap},
    {"BASE ARROWS", "arrows", "SHOW BASE DIRECTIONS IN PLAY", &arrows, targets, 2, 2, Action},
    {"ZONE OVERLAY", "zone_overlay", "TINT THE TOP VIEW BY WAVE ZONE", &zoneOverlay, zoneLevels, 3, 0,
     Action},
    {"POWER-UPS", "pickups", "MARK CAPSULES AND LOOSE ITEMS", &items, guides, 2, 2, Action},
    {"RANK POP-UPS", "rank_popup", "SHOW RANK CHANGES ON THE SHIP", &popup, toggles, 1, 1, Action},
    {"HITBOX VIEW", "hitbox_view", "F3 CYCLES HITBOX VIEW", &hitboxView, hitboxNames, 2, 0, Action},
    {"BARRIERS", "barriers", "MARK WALLS, LIMITS AND SWITCHES", &barriers, toggles, 1, 1, Action},
    {"ENTRY WARNINGS", "entry_warnings", "WARN OF AMBUSHES AND ENTRIES", &entryWarnings, warningModes, 2, 1, Action},
    {"INVINCIBILITY BAR", "ship_protection", "SHOW TIME LEFT UNDER YOUR SHIP", &shipProtection, toggles, 1, 1, Action},
    {"FOCUS MOVE", "focus_move", "HOLD LB OR SHIFT FOR HALF SHIP SPEED", &focusMove, toggles, 1, 1, Action},
    {"NEXT ITEM", "forecast", "SHOW THE NEXT REWARD ON PANEL", &forecasts, toggles, 1, 1, Panel},
    {"RANK METER", "rank", "SHOW CURRENT DIFFICULTY LEVEL", &rank, toggles, 1, 1, Panel},
    {"RECENT EVENTS", "events", "KEEP THE LAST THREE ACTIONS", &history, toggles, 1, 1, Panel},
    {"NEXT 1-UP", "next_life", "POINTS LEFT TO AN EXTRA LIFE", &nextLife, toggles, 1, 1, Panel},
    {"STAGE AND BOSS", "stage_info", "PROGRESS, MIDBOSS AND BOSS HP", &stageInfo, toggles, 1, 1, Panel},
    {"INVINCIBILITY BAR", "panel_protection", "SHOW TIME LEFT ON THE PANEL", &panelProtection, toggles, 1, 1, Panel},
};
inline const char *scores[] = {"X68000", "MEGA DRIVE"};
// Previewing a preset never edits a live run or its Continue. Keep audio,
// display filters and the X68000 Configuration independent of the preset.
enum Preset { Original, Light, Enhanced, Relaxed, PresetCount };
inline Preset chosen = Light, active = Light;
inline bool presetChanged = false;
constexpr int presetOverlay(Preset p) { return p == Enhanced ? 1 : 0; }
inline const char *profiles[] = {"ORIGINAL", "LIGHT ASSISTS", "ENHANCED", "RELAXED"};
inline bool rewindAllowed() { return active != Original && !challenge; }
inline void startPreset() {
    presetChanged |= active != chosen;
    active = chosen;
    for (auto &row : assists)
        *row.value = active >= Enhanced ? row.initial : 0;
    side = active == Original ? 2 : 0;
    hud = active == Original ? 0 : active == Light ? 1 : 2;
    zoneOverlay = presetOverlay(active);
    if (active == Light) {
        aids = mapMode = arrows = nextLife = stageInfo = 1;
    }
    if (active == Relaxed)
        hitboxView = hitboxes::Filled;
    cheats::infinite = cheats::weapons = active == Relaxed;
    cheats::power = cheats::invincible = 0;
    cheats::speed = 2;
    cheats::timing = {};
    apply();
}
inline Row sound[] = {
    {"SOUNDTRACK", nullptr, "CHANGE MUSIC AND KEEP X68000 EFFECTS", &audio.soundtrack, scores, 1, 0},
    {"PROFILE", "audio_profile", "CHOOSE AN OUTPUT PROFILE", &audio.profile, Audio::names,
     Audio::ProfileCount - 1, Audio::LineOut},
    {"MASTER VOLUME", "volume", "ADJUST OVERALL OUTPUT LEVEL", &audio.volume, nullptr, 100, 80},
    {"MUSIC VOLUME", "music_volume", "ADJUST THE SELECTED SOUNDTRACK", &audio.musicVolume, nullptr, 100, 100},
    {"FM EFFECTS", "fx_volume", "ADJUST X68000 FM SOUND EFFECTS", &audio.fxVolume, nullptr, 100, 100},
    {"VOICE / SAMPLES", "adpcm_volume", "ADJUST X68000 ADPCM VOLUME", &audio.adpcmVolume, nullptr, 100, 100},
    {"PREVIEW", nullptr, "LOOP UP TO SIX SECONDS OF AUDIO", nullptr, toggles, 1, 0}};
inline const char *stages[] = {"01 TOP", "02 SIDE", "03 TOP", "04 SIDE", "05 TOP", "06 SIDE",
                              "07 TOP", "08 SIDE", "09 TOP", "10 SIDE", "11 TOP"};
inline const char *rates[] = {"50%", "75%", "100%", "125%", "150%", "175%", "200%"};
inline Row practice[] = {
    {"INFINITE LIVES", nullptr, "RESPAWN WITHOUT LOSING A LIFE", &cheats::infinite, toggles, 1, 0},
    {"INVINCIBILITY", nullptr, "TAKE NO DAMAGE", &cheats::invincible, toggles, 1, 0},
    {"GO TO STAGE", nullptr, "SELECT ONE OF THE 11 STAGES", &cheats::stage, stages, 10, 0},
    {"ALL WEAPONS", nullptr, "ALL SIX WEAPONS AND TWO SATELLITES", &cheats::weapons, toggles, 1, 0},
    {"BIG POWER", nullptr, "ONE HIT PER TARGET OR BOSS PHASE", &cheats::power, toggles, 1, 0},
    {"GAME SPEED", nullptr, "MUSIC KEEPS ITS NORMAL PITCH", &cheats::speed, rates, 6, 2}};
inline const char *tabs[] = {"VISUAL", "ASSISTS", "AUDIO", "CHEATS"};
inline Row *pages[] = {visual, assists, sound, practice};
constexpr int counts[] = {int(std::size(visual)), int(std::size(assists)), int(std::size(sound)),
                          int(std::size(practice))};
inline void load(const char *path = "settings.ini") {
    std::ifstream in(path);
    int legacyFM = -1;
    bool hasMusic = false, hasFX = false;
    for (std::string line; std::getline(in, line);) {
        if (line.starts_with("language=")) {
            lang::select(line.substr(9));
            continue;
        }
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        int v = 0;
        auto num = std::from_chars(line.data() + eq + 1, line.data() + line.size(), v);
        if (num.ec != std::errc{} || num.ptr != line.data() + line.size())
            continue;
        if (line.compare(0, eq, "preset") == 0) {
            if (v >= 0 && v < PresetCount)
                chosen = active = Preset(v);
            continue;
        }
        if (line.compare(0, eq, "fm_volume") == 0)
            legacyFM = std::clamp(v, 0, 100);
        hasMusic |= line.compare(0, eq, "music_volume") == 0;
        hasFX |= line.compare(0, eq, "fx_volume") == 0;
        for (int p = 0; p < TabCount; ++p)
            for (int i = 0; i < counts[p]; ++i) {
                auto &row = pages[p][i];
                if (row.key && line.compare(0, eq, row.key) == 0)
                    *row.value = std::clamp(v, 0, row.max);
            }
    }
    if (legacyFM >= 0) {
        if (!hasMusic)
            audio.musicVolume = legacyFM;
        if (!hasFX)
            audio.fxVolume = legacyFM;
    }
    apply();
}
inline bool save(const char *path = "settings.ini") {
    std::ofstream out(path);
    lang::load();
    out << "language=" << lang::catalogs[lang::index].code << '\n';
    out << "preset=" << int(active) << '\n';
    for (int p = 0; p < TabCount; ++p)
        for (int i = 0; i < counts[p]; ++i) {
            auto &row = pages[p][i];
            if (row.key)
                out << row.key << '=' << *row.value << '\n';
        }
    out.close();
    return bool(out);
}
} // namespace prefs
