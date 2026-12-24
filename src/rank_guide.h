#pragma once

// The title has no live player. All examples and the calculator are local
// to this reader. The original routines at $5702A and $57074 remain untouched.
namespace extras::guide {
using namespace journal;
enum Topic { Basics, Stages, Difficulty, Lives, Gear, Death, Waves, Bullets, Side, Midboss, Limits, Myths, Topics };
struct Chapter {
    const char *name, *section, *heading, *first, *second, *tip;
};
inline constexpr Chapter chapters[] = {
    {"QUICK START", "THE METER", "WHAT IS RANK?",
     "Rank is the current difficulty, from 0 to 7. Higher rank can mean faster shots, more attacks and less time between waves.",
     "The game recalculates rank as you play. On Normal with three ships, stage 01 gives -1 and two spares give +1. The total is 0.",
     "Try picking up a satellite. Rank goes from 0 to 1."},
    {"STAGE PAIRS", "FACTOR 1 / 5", "ELEVEN STAGES, SIX STEPS",
     "Each top view stage shares its stage points with the side view stage that follows it. The next pair adds one point. Stage 11 stands alone.",
     "Top and side views keep separate gear. Imagine you have two satellites in 01 and no other upgrades. Enter 02 with no gear and your rank drops by two.",
     "Return to top view in 03 and your top gear counts again."},
    {"DIFFICULTY", "FACTOR 2 / 5", "YOUR STARTING SETTING",
     "The difficulty chosen in Configuration adds the same amount throughout the run. The lower row shows the starting rank on stage 01 with two spares.",
     "On Easy the total starts at -2. One satellite brings it to -1. A second brings it to 0. Only the next point will move the meter above zero.",
     "Very Hard starts at 7 with the usual three ships."},
    {"SPARE LIVES", "FACTOR 3 / 5", "COUNT THE PAIRS",
     "Count only ships in reserve. The STOCK setting includes your current ship. The in-game STOCK counter shows just the spares. Each complete pair adds one point.",
     "A 1UP takes you from one spare to two and adds a point. Going from two to three adds none. Score awards a ship at 20,000 points and every 50,000 after that.",
     "Extra ships come at 20,000, 70,000, 120,000 and so on."},
    {"POWER-UPS", "FACTORS 4 AND 5", "WHICH PICKUPS COUNT?",
     "Each satellite adds one point, up to two. LASER and HUNT share a single point. Owning either one activates it. Owning both still gives just one.",
     "Switching guns keeps the point. Other weapons, SAT SPEED and invincibility add zero. A 1UP only matters if it completes a pair of spares.",
     "Two satellites plus both guns give +3 in total."},
    {"LOSING A LIFE", "WORKED EXAMPLE", "WHY DID RANK DROP?",
     "Stage 05 on Normal. Start with two spares, two satellites and LASER. The stage gives 1, the spares give 1 and the gear gives 3. Your rank is 5.",
     "On death you lose both satellites. Using a spare breaks the pair. Respawning clears the weapons for this view. The drops can appear separately as they happen.",
     "With three spares, losing one leaves a pair intact."},
    {"TOP VIEW WAVES", "TOP VIEW", "WHEN CAN A WAVE APPEAR?",
     "The game checks your sector about once every 1.26 seconds at rank 0. At rank 7 it checks every frame. The times assume normal game speed.",
     "A check can fail. The sector needs a wave and the active enemy count must be below its LIMIT. Crossing a border only changes which sector gets checked next.",
     "NO WAVE can still have ground targets and incoming fire."},
    {"ENEMY BULLETS", "BOTH VIEWS", "WHEN DO SHOTS GET FASTER?",
     "Many aimed shots use four speeds. Each pair of ranks shares a speed. Crossing into rank 2, 4 or 6 makes these shots faster. The bars compare the same travel time.",
     "In top view the sector also sets a starting number of bullet slots. Each rank adds two more, up to 32. More slots let enemies fire while earlier shots are still flying.",
     "Stage 01, sector I13 has 16 slots at rank 0 and 30 at rank 7."},
    {"SIDE VIEW", "SIDE VIEW", "LESS TIME TO DODGE",
     "Side view enemies enter at scripted positions. Rank changes how some of them attack. The chart shows one aimed attack. A shorter wait means more chances to fire.",
     "At normal speed this attack tries to fire every 1.08 seconds at rank 0 and every 0.32 seconds at rank 7. Each slot can hold one bullet at a time.",
     "At rank 7 this attack can try more than three times as often."},
    {"MIDBOSSES", "SIDE VIEW", "A SHORTER WARNING",
     "Each column shows one midboss timer in seconds at normal speed. The paired ships in 06 wait less before winding up. Their windup still takes the same time.",
     "In 04, 08 and 10 these timers control attack attempts. The enemy must be in its attack phase and have room for the shots. Its health stays the same.",
     "Watch the pattern first. At high rank the gaps shrink."},
    {"RANK LIMITS", "WORKED EXAMPLE", "WHY DID THE METER STAY PUT?",
     "The meter stops at 0 and 7. The game still adds all five factors each time. If the total goes from 9 to 8, you still see rank 7. A total of 6 finally shows a drop.",
     "Red numbers above the ship mean rank went up. White means it went down. The number is the actual change after the limits. Recent Events explains the cause.",
     "Use the calculator to see the total behind the meter."},
    {"COMMON MYTHS", "PRACTICE", "CAN I WAIT IT OUT?",
     "Time, firing, auto fire, kills and base destruction give zero rank points on their own. Score matters when it earns a spare. A capsule matters when you collect its reward.",
     "In Cheats, ALL WEAPONS gives the full three gear points. INFINITE LIVES keeps your spare count on death. Hiding the meter leaves enemy behavior unchanged.",
     "Waiting never lowers rank. Try a different route or loadout."},
};
static_assert(std::size(chapters) == Topics);

struct Example {
    int stage = 1, difficulty = 1, spares = 2;
    int satellites[2]{}, weapons[2]{};
    int view() const { return !(stage & 1); }
    int factor(int i) const {
        constexpr int options[] = {-2, 0, 3, 7};
        switch (i) {
        case 0: return (stage + 1) / 2 - 2;
        case 1: return options[difficulty];
        case 2: return spares / 2;
        case 3: return satellites[view()];
        default: return weapons[view()] != 0;
        }
    }
    int total() const {
        return factor(0) + factor(1) + factor(2) + factor(3) + factor(4);
    }
    int rank() const { return std::clamp(total(), 0, 7); }
    void adjust(int row, int delta) {
        auto cycle = [=](int &value, int n) { value = (value + delta + n) % n; };
        switch (row) {
        case 0: stage = (stage - 1 + delta + 11) % 11 + 1; break;
        case 1: cycle(difficulty, 4); break;
        case 2: spares = std::clamp(spares + delta, 0, 99); break;
        case 3: cycle(satellites[view()], 3); break;
        case 4: cycle(weapons[view()], 4); break;
        }
    }
};
inline Example example;
inline bool editing;
inline int chapter, row;

inline bool input(U edge) {
    if (editing) {
        if (edge & 64)
            editing = false;
        else if (edge & 3)
            row = (row + (edge & 1 ? 4 : 1)) % 5;
        else if (edge & 12)
            example.adjust(row, edge & 4 ? -1 : 1);
        else if (edge & 32)
            example = {};
        return true;
    }
    if (edge & 64)
        return false;
    if (edge & 12) {
        tab = Tab((tab + (edge & 4 ? TabCount - 1 : 1)) % TabCount);
        return true;
    }
    if (tab != Rank)
        return false;
    if (edge & 3)
        chapter = (chapter + (edge & 1 ? Topics - 1 : 1)) % Topics;
    else if (edge & 32)
        editing = true;
    return true;
}

// The original 5x7 journal font is uppercase.
inline std::string caps(const char *s) {
    std::string str(s);
    for (auto &c : str)
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
    return str;
}
inline void middle(int x, int y, const char *s, U color, int size = 2) {
    text(x - int(strlen(s)) * 3 * size, y, s, color, size);
}
inline std::string points(int n) { return (n > 0 ? "+" : "") + std::to_string(n); }
inline U tint(int n) { return n > 0 ? waveRed : n < 0 ? ink : sub; }

// Read the same bank as the top view player. At the title the sprite
// hardware still holds the opening art, so use the disk and its GRB palette.
inline void sprite(int x, int y, int tile, int palette, int size = 3) {
    const B *image = disks[0] + 800 * 1024 + tile * 128;
    const B *colors = disks[0] + 1160 * 1024 + palette * 32;
    for (int j = 0; j < 16; ++j)
        for (int i = 0; i < 16; ++i) {
            int k = (image[(i / 8) * 64 + 4 * j + i % 8 / 2] >> (i % 2 ? 0 : 4)) & 15;
            if (k)
                fill(x + (i - 8) * size, y + (j - 8) * size, size, size,
                     rgb(colors[2 * k] * 256 + colors[2 * k + 1]));
        }
}
inline void meter(int x, int y, int rank, int pitch) {
    for (int i = 0; i < 7; ++i)
        fill(x + i * pitch, y, pitch - 5, 24, i < rank ? waveRed : edge);
    text(x + 7 * pitch + 16, y + 2, (std::to_string(rank) + "/7").c_str(), ink, 3);
}
inline int word(int address) {
    auto p = disks[0] + 16 * 1024 + address - 0x50000;
    return p[0] * 256 + p[1];
}
inline int wait(int rank) { return std::max(1, word(0x56416 + 2 * rank)); }
inline int fire(int rank) { return word(0x69022 + 2 * rank); }
inline int slots(int rank) { return word(0x68eb0 + 2 * rank) + 1; }
inline int speed(int rank) { return word(0x5e500 + 256 * (rank / 2)); }
// In order: $6B8EE, $6E03E / $6E1FC (strictly greater), $6D22E, $6F408.
inline int midbossTimer(int column, int rank) {
    const int intervals[] = {3 * (9 - rank), 8 * (10 - rank) + 1, 8 * (12 - rank), 4 * (12 - rank)};
    return intervals[column];
}
inline std::string seconds(int updates) {
    char value[16];
    snprintf(value, sizeof value, "%.2f", double(updates * ticks) / clockHz);
    return value;
}

inline void diagram() {
    fill(418, 214, 806, 184, deep);
    auto cell = [](int x, int w, const char *label, int n) {
        fill(x, 230, w, 75, rail);
        middle(x + w / 2, 243, label, sub);
        middle(x + w / 2, 272, points(n).c_str(), tint(n), 3);
    };
    if (chapter == Basics) {
        const char *labels[] = {"STAGE", "MODE", "SPARES", "SATELLITES", "WEAPONS"};
        for (int i = 0; i < 5; ++i)
            cell(432 + 157 * i, 150, labels[i], Example{}.factor(i));
        text(447, 345, "STARTING RANK", ink);
        meter(655, 340, 0, 65);
    } else if (chapter == Stages) {
        const char *groups[] = {"01-02", "03-04", "05-06", "07-08", "09-10", "11"};
        for (int i = 0; i < 6; ++i)
            cell(432 + 131 * i, 122, groups[i], i - 1);
        text(449, 344, "01  TOP", cyan);
        sprite(591, 350, 0x2f8, 13);
        sprite(641, 350, 0x2f8, 13);
        text(688, 344, "+2", waveRed);
        fill(795, 326, 2, 50, edge);
        text(850, 344, "02  SIDE", cyan);
        text(1004, 344, "NO GEAR   0", ink);
    } else if (chapter == Difficulty) {
        const char *labels[] = {"EASY", "NORMAL", "HARD", "VERY HARD"};
        for (int i = 0; i < 4; ++i) {
            Example demo;
            demo.difficulty = i;
            int x = 432 + 196 * i;
            cell(x, 188, labels[i], demo.factor(1));
            middle(x + 94, 344, ("RANK " + std::to_string(demo.rank())).c_str(), ink);
        }
    } else if (chapter == Lives) {
        for (int i = 0; i < 6; ++i) {
            int x = 432 + i * 131;
            fill(x, 230, 122, 152, rail);
            middle(x + 61, 244, (std::to_string(i) + (i == 1 ? " SPARE" : " SPARES")).c_str(), sub);
            for (int j = 0; j < i; ++j)
                sprite(x + 61 + (j % 3 - 1) * 34, 285 + 34 * (j / 3), 0x2f7, 10, 2);
            middle(x + 61, 348, points(i / 2).c_str(), tint(i / 2), 3);
        }
    } else if (chapter == Gear) {
        const int tiles[] = {0x2f8, 0x2fa, 0x2fe, 0x2f9, 0x2f6};
        const int palettes[] = {13, 11, 15, 13, 10};
        const char *names[] = {"SATELLITE", "LASER", "HUNT", "SAT SPEED", "INVINCIBLE"};
        for (int i = 0; i < 5; ++i) {
            int x = 507 + 157 * i;
            fill(x - 75, 230, 150, 100, rail);
            sprite(x, 268, tiles[i], palettes[i], 4);
            middle(x, 302, names[i], ink);
            if (i != 2) {
                int w = i == 1 ? 307 : 150;
                fill(x - 75, 336, w, 45, i < 2 ? 0x38212b : card);
                middle(x - 75 + w / 2, 352, i == 0 ? "+1 EACH" : i == 1 ? "+1 SHARED" : "0", i < 2 ? waveRed : sub);
            }
        }
    } else if (chapter == Death || chapter == Limits) {
        const bool loss = chapter == Death;
        const char *labels[] = {"BEFORE", "SATELLITES -2", "SPARES -1", "WEAPONS -1"};
        int values[] = {5, 3, 2, 1};
        for (int i = 0; i < 4; ++i) {
            int x = 432 + 196 * i, n = loss ? values[i] : 9 - i;
            fill(x, 231, 188, 148, rail);
            middle(x + 94, 250, loss ? labels[i] : ("TOTAL " + std::to_string(n)).c_str(), sub);
            int rank = std::min(n, 7);
            middle(x + 94, 290, ("RANK " + std::to_string(rank)).c_str(), ink, 3);
            for (int j = 0; j < 7; ++j)
                fill(x + 19 + 22 * j, 337, 18, 19, j < rank ? waveRed : edge);
        }
    } else if (chapter == Waves || chapter == Side) {
        bool top = chapter == Waves;
        text(444, 242, "RANK", sub);
        text(444, 301, "SECONDS", ink);
        text(444, 351, top ? "FRAMES" : "SLOTS", sub);
        for (int i = 0; i < 8; ++i) {
            int x = 636 + 76 * i;
            middle(x, 238, std::to_string(i).c_str(), i >= 6 ? waveRed : cyan, 3);
            int delay = top ? wait(i) : fire(i);
            fill(x - 33, 278, 66, 57, rail);
            middle(x, 300, seconds(delay).c_str(), ink);
            middle(x, 352, std::to_string(top ? delay : slots(i)).c_str(), sub);
        }
    } else if (chapter == Midboss) {
        text(444, 235, "SECONDS", sub);
        for (int i = 0; i < 4; ++i) {
            int x = 672 + i * 151;
            middle(x, 235, prefs::stages[3 + i * 2], cyan);
            for (int j = 0; j < 3; ++j) {
                int rank = 3 + 2 * j, y = 273 + 42 * j;
                if (!i)
                    text(444, y + 6, ("RANK " + std::to_string(rank)).c_str(), j == 2 ? waveRed : ink);
                fill(x - 72, y - 5, 144, 36, j == 2 ? 0x38212b : rail);
                middle(x, y + 6, seconds(midbossTimer(i, rank)).c_str(), j == 2 ? waveRed : ink);
            }
        }
    } else if (chapter == Bullets) {
        text(443, 232, "RANK", sub);
        text(624, 232, "DISTANCE IN THE SAME TIME", sub);
        for (int i = 0; i < 4; ++i) {
            int y = 273 + 33 * i, distance = 4 * speed(2 * i);
            text(444, y, (std::to_string(2 * i) + "-" + std::to_string(2 * i + 1)).c_str(), ink);
            fill(622, y + 4, distance, 6, i ? 0xad485b : cyan);
            sprite(622 + distance, y + 7, 0x59, 6, 2);
            text(1105, y, (std::to_string(100 * speed(2 * i) / speed(0)) + "%").c_str(), i ? waveRed : ink);
        }
    } else {
        const char *names[] = {"WAITING", "FIRING", "KILLS", "OPENING A POD"};
        for (int i = 0; i < 4; ++i)
            cell(432 + 196 * i, 188, names[i], 0);
        sprite(491, 350, 0x2f5, 15);
        text(550, 344, "OPEN", sub);
        text(674, 344, "0", ink);
        fill(795, 326, 2, 50, edge);
        sprite(867, 350, 0x2fa, 11);
        text(923, 344, "FIRST LASER", ink);
        text(1144, 344, "+1", waveRed);
    }
}
inline void paint() {
    text(46, 128, "CHAPTERS", sub);
    for (int i = 0; i < Topics; ++i) {
        int y = 159 + 40 * i;
        bool active = i == chapter;
        fill(46, y, 320, 36, active ? 0x173c4a : i % 2 ? deep : rail);
        if (active)
            fill(46, y, 5, 36, cyan);
        char index[8];
        snprintf(index, sizeof index, "%02d", i + 1);
        text(66, y + 11, index, active ? cyan : sub);
        text(112, y + 11, chapters[i].name, active ? ink : sub);
    }
    fill(389, 126, 1, 508, edge);
    const auto &c = chapters[chapter];
    text(418, 128, c.section, cyan);
    char index[16];
    snprintf(index, sizeof index, "%02d / %02d", chapter + 1, int(Topics));
    text(1140, 128, index, hot);
    text(418, 169, c.heading, ink, 3);
    diagram();
    paragraph(424, caps(c.first).c_str(), ink);
    paragraph(505, caps(c.second).c_str(), sub);
    fill(418, 588, 806, 46, rail);
    fill(418, 588, 4, 46, hot);
    text(436, 604, caps(c.tip).c_str(), hot);
    key(642, 660, pad ? "A" : "ENTER", 90);
    text(750, 671, "RANK CALCULATOR", hot);
}

inline void calculator() {
    text(46, 135, "RANK CALCULATOR", ink, 3);
    text(756, 140, "PRACTICE ONLY / YOUR GAME IS UNCHANGED", cyan);
    auto &e = example;
    int side = e.view();
    const char *names[] = {"STAGE", "DIFFICULTY", "SPARE LIVES", "SATELLITES", "WEAPONS"};
    const char *mode[] = {"EASY", "NORMAL", "HARD", "VERY HARD"};
    const char *guns[] = {"NEITHER", "LASER", "HUNT", "BOTH"};
    const char *tips[] = {"Each pair of stages shares a value. Switch views to compare your two sets of gear.",
                          "Easy subtracts 2. Normal adds 0. Hard adds 3. Very Hard adds 7.",
                          "Exclude your current ship. Gain a point on every even spare and lose it when the pair breaks.",
                          "Each satellite adds one point. You can have up to two in each view.",
                          "LASER and HUNT share a point. Once you own either gun, changing weapons has no effect."};
    text(68, 194, "FACTOR", sub);
    text(355, 194, "YOUR CHOICE", sub);
    text(594, 194, "POINTS", sub);
    for (int i = 0; i < 5; ++i) {
        int y = 224 + i * 61;
        bool active = row == i;
        fill(46, y, 650, 56, active ? 0x173c4a : rail);
        if (active) {
            fill(46, y, 5, 56, hot);
            for (int d : {-1, 1})
                for (int j = -7; j <= 7; ++j)
                    fill(420 + d * (130 - abs(j)), y + 27 + j, 4, 2, hot);
        }
        text(68, y + 21, names[i], active ? ink : sub);
        std::string choice = i == 0 ? prefs::stages[e.stage - 1] : i == 1 ? mode[e.difficulty] :
                             i == 2 ? std::to_string(e.spares) : i == 3 ? std::to_string(e.satellites[side]) :
                             guns[e.weapons[side]];
        middle(420, y + 21, choice.c_str(), active ? hot : cyan);
        middle(630, y + 21, points(e.factor(i)).c_str(), tint(e.factor(i)));
    }
    fill(720, 183, 516, 341, deep);
    text(748, 209, "TOTAL", sub);
    text(866, 206, std::to_string(e.total()).c_str(), ink, 3);
    text(998, 209, e.total() > 7 ? "CAPPED AT 7" : e.total() < 0 ? "HELD AT 0" : "IN RANGE", hot);
    text(748, 266, "RANK", ink, 3);
    int r = e.rank();
    meter(847, 264, r, 40);
    fill(748, 321, 460, 1, edge);
    text(748, 350, side ? "SIDE / AIMED ATTACK" : "TOP / SECTOR WAVES", cyan);
    text(748, 398, side ? "SHOT ATTEMPT" : "WAVE CHECK", sub);
    text(1004, 398, ("EVERY " + seconds(side ? fire(r) : wait(r)) + " SEC").c_str(), ink);
    text(748, 442, "BULLET SPEED", sub);
    text(1004, 442, (std::to_string(100 * speed(r) / speed(0)) + "% OF RANK 0").c_str(), ink);
    text(748, 486, "BULLET SLOTS", sub);
    text(1004, 486, (side ? std::to_string(slots(r)) : "SECTOR + " + std::to_string(2 * r)).c_str(), ink);
    fill(46, 543, 1190, 87, rail);
    text(68, 564, caps(tips[row]).c_str(), ink);
    text(68, 598, side ? "NORMAL SPEED / THIS IS ONE AIMED ATTACK. OTHER ATTACKS MAY DIFFER." :
                          "NORMAL SPEED / ADD TWO SLOTS PER RANK TO THE SECTOR VALUE, UP TO 32.", sub);
    key(46, 660, pad ? "D-PAD" : "ARROWS", 106);
    text(172, 671, "CHOOSE AND ADJUST", ink);
    key(532, 660, pad ? "A" : "ENTER", 94);
    text(642, 671, "RESET", hot);
    key(982, 660, pad ? "B" : "ESC", 70);
    text(1070, 671, "BACK TO GUIDE", ink);
}
} // namespace extras::guide
