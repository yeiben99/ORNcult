#pragma once
#include "extras.h"
#include "standby.h"

namespace extras {
// The menu uses the physical output resolution. The CRT only receives the
// title artwork, never the translated words or selection indicator.
inline void titleArt(){
    memmove(pixels[4], pixels[44], 187 * sizeof pixels[0]);
    for(int y=0;y<4;++y)std::fill_n(pixels[y],W,0u);
    for(int y=191;y<H;++y)std::fill_n(pixels[y],W,0u);
    // A skipped intro can leave the graphics page completely blank.
    for(int y=4; y<191; ++y)
        for(auto c:pixels[y]) if(c) return;
    radar::titleLogo([](int x,int y,U color){if(y>=44 && y<=230) pixels[y-40][x]=color;});
}
struct TitleMenu {
    SDL_Texture *texture=nullptr;
    struct Key {
        int side,height,row,profile,language;
        bool operator==(const Key &) const = default;
    } last{};
    void close(){
        if(texture) SDL_DestroyTexture(texture);
        texture=nullptr;
    }
    static int height(int side){return (side+1)/3;}
    static SDL_Rect logo(SDL_Rect area){
        int size=(area.h-height(area.h))*256/197;
        int width=(area.w*size+area.h/2)/area.h;
        return {area.x+(area.w-width)/2,area.y,width,size};
    }
    void render(SDL_Renderer *renderer, SDL_Rect area){
        int base=std::clamp(area.h,216,2160), h=height(base);
        int w=(area.w*base+area.h/2)/area.h;
        Key key{w,h,titleRow(),prefs::chosen,lang::index};
        if(!texture || w!=last.side || h!=last.height){
            close();
            texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,w,h);
            if(!texture) stop(SDL_GetError());
            SDL_SetTextureScaleMode(texture,SDL_ScaleModeLinear);
            last={};
        }
        if(key!=last){
            void *data;
            int pitch;
            if(SDL_LockTexture(texture,nullptr,&data,&pitch)) stop(SDL_GetError());
            auto row=[&](int y){return (U*)data+y*(pitch/4);};
            int unit=std::max(1,w/300);
            for(int y=0;y<h;++y)std::fill_n(row(y),w,y<unit?radar::edge:radar::deep);
            const char *names[RowCount]={"GAME START","EXTRA MODES","CONFIGURATION MODE","EXTRAS","HOW TO PLAY","LANGUAGE"};
            int pad=h/40, line=(h-2*pad)/RowCount;
            int font=std::max(12,lang::asian()?line*4/5:line*9/10);
            int stroke=lang::asian()?1:1+font/27;
            for(int i=0;i<RowCount;++i){
                bool selected=key.row==i;
                int top=(h-line*RowCount)/2+i*line, mid=top+line/2;
                if(selected){
                    for(int y=top;y<top+line;++y){
                        std::fill_n(row(y),w,0x153d51);
                        std::fill_n(row(y),2*unit,radar::cyan);
                        int n=line/4-abs(y-mid);
                        if(n>0)std::fill_n(row(y)+line/2,n+unit,radar::hot);
                    }
                }
                std::string name=lang::tr(names[i]);
                if(i==Start) name+="  < "+lang::tr(prefs::profiles[key.profile])+" >";
                if(i==Language) name+="  < "+std::string(lang::catalogs[key.language].title)+" >";
                U color=selected?radar::hot:radar::ink;
                lang::paint(name,line,top+(line-font)/2,w-2*line,font,
                    [&](int x,int y){std::fill_n(row(y)+x,stroke,color);},true,lang::asian()?font:font*7/6);
            }
            SDL_UnlockTexture(texture);
            last=key;
        }
        int band=height(area.h);
        SDL_Rect dst{area.x,area.y+area.h-band,area.w,band};
        SDL_RenderCopy(renderer,texture,nullptr,&dst);
    }
};

struct Entry {
    const char *name, *category, *heading, *note, *detail;
};
constexpr Entry entries[] = {
    {"FIRE SERPENT", "UNUSED ENEMY  /  0F", "THE FIRE SERPENT",
     "THE HEAD TRACKS YOUR SHIP. EACH OF THE SEVEN BODY SEGMENTS COPIES ITS MOVEMENT A LITTLE LATER.",
     "NONE OF THE 1,204 EVENTS IN THE FIVE SIDE STAGES CALL THIS ENEMY. TRY IT HERE IN A FIXED ARENA."},
    {"PLATFORMS", "UNUSED VARIANT  /  2B", "THE OTHER WAY DOWN",
     "IN SIDE STAGE 3, NINE METAL PLATFORMS RISE AS YOU FLY PAST. THE GAME ALSO HAS A ROUTINE THAT MOVES THEM DOWN.",
     "BOTH VERSIONS USE THE SAME EIGHT SPRITES. ONLY THE RISING VERSION APPEARS IN THE STAGE DATA."},
    {"ERROR SCREEN", "DIAGNOSTICS  /  51DC8", "BASS ERR",
     "AT STARTUP THE GAME INSTALLS ITS OWN ERROR SCREEN. IT SHOWS THE ADDRESS, THE INSTRUCTION AND THE REGISTERS OF THE 68000.",
     "THE ORIGINAL MESSAGE SAYS BASS ERR INSTEAD OF BUS ERR. THE GAME STOPS THERE SO THE VALUES STAY ON SCREEN."},
    {"HIDDEN KEYS", "ORIGINAL HARDWARE  /  KEYBOARD", "PAUSE SHORTCUTS",
     "ON THE X68000, BREAK PAUSES THE GAME. WHILE PAUSED, Q ENABLES FULL AUTO, W RESTORES NORMAL SHOT AND F6 ENDS THE RUN.",
     "PRESSING 1 AT THE TITLE SETS NORMAL DIFFICULTY, THREE LIVES AND FULL AUTO. THESE ARE THE ORIGINAL KEY BINDINGS."},
    {"TWO STICKS", "ORIGINAL HARDWARE  /  58F3A", "TWO STICKS, ONE SHIP",
     "THE X68000 ROUTINE READS BOTH JOYSTICK PORTS AND COMBINES THE BUTTONS AND DIRECTIONS INTO ONE SET OF COMMANDS.",
     "TWO PEOPLE COULD SHARE A SINGLE SHIP. ONE COULD STEER WHILE THE OTHER FIRED AND SWITCHED WEAPONS."},
};
constexpr int count = int(std::size(entries));

// Sprite data and GRB palettes from the player's first disk.
template <class Plot> void strip(bool serpent, int x, int y, int scale, Plot plot) {
    constexpr int snake[] = {0xed000,0xed180,0xed180,0xed180,0xed180,0xed180,0xed180,0xed300};
    constexpr int lift[] = {0xfd500,0xfd980,0xfd580,0xfd580,0xfd580,0xfd580,0xfd980,0x102b80};
    const B *pal = disks[0] + (serpent ? 0x122360 : 0x1223a0);
    for (int n = 0; n < 8; ++n) {
        const B *tile = disks[0] + (serpent ? snake[n] : lift[n]);
        int top = y + (serpent ? (7 - n) * scale : 0);
        for (int j = 0; j < 16; ++j)
            for (int i = 0; i < 16; ++i) {
                int k = (tile[(i / 8) * 64 + 4 * j + i % 8 / 2] >> (i % 2 ? 0 : 4)) & 15;
                if (k)
                    plot(x + (16 * n + i) * scale, top + j * scale, scale, scale,
                         rgb(pal[2 * k] * 256 + pal[2 * k + 1]));
            }
    }
}
inline void combatPanel() {
    using namespace radar;
    box(0, 0, PW, PH, deep);
    heading(26, 85, "EXTRAS", cyan);
    protectionMeter(167, 83);
    right(550, 89, "COMBAT SIMULATION", sub);
    box(26, 120, 524, 140, 0x0d2132);
    strip(true, 96, 154, 3, box);
    heading(26, 286, "FIRE SERPENT", ink);
    char value[24];
    if (respawnDelay)
        strcpy(value, "NEXT INBOUND");
    else
        snprintf(value, sizeof value, "%d%%", (hp() * 100 + 39) / 40);
    right(550, 290, value, hot);
    box(26, 330, 524, 18, edge);
    box(26, 330, 524 * std::clamp(hp(), 0, 40) / 40, 18, hot);
    for (int i = 1; i < 10; ++i)
        box(26 + 524 * i / 10, 330, 3, 18, deep);
    heading(26, 398, "SERPENTS DEFEATED", sub);
    snprintf(value, sizeof value, "%u", defeated);
    heading(550 - int(strlen(value)) * 18, 398, value, cyan);
    box(26, 476, 524, 1, edge);
    label(26, 513, "ENDLESS MODE  /  UNLIMITED SHIPS", ink);
    label(26, 554, "A NEW SERPENT FOLLOWS EACH KILL.", sub);
    keycap(26,665,98,36,pad?"X":"Z");
    label(136,676,"FIRE",cyan);
    keycap(260,665,98,36,pad?"A":"SPACE");
    label(372,676,"FULL AUTO",cyan);
    keycap(26,715,98,36,pad?"START":"P");
    label(136,726,"EXIT SIMULATION",ink);
    box(0, PH - 3, PW, 3, edge);
}

namespace journal {
using namespace radar;
constexpr int width = 1280, height = 720;
inline U surface[height][width];
constexpr U rail = 0x11283a, plate = 0x0a1724;
inline void fill(int x, int y, int w, int h, U c) {
    for (int j = y; j < y + h; ++j)
        std::fill_n(surface[j] + x, w, c);
}
inline void text(int x, int y, const char *s, U color, int size = 2) {
    if (lang::index && *s && lang::dynamic(s) != s) {
        const int h = (lang::asian() ? 10 : 12) * size;
        int w = std::max(4, int(strlen(s))) * size * 6;
        if (x == 112) w = 248;
        if (x == 418 || x == 436) w = 780;
        if (x == 68 && y > 550) w=1140;
        if (x == 748 && y >= 398) w=242;
        if (x == 642 && y == 671) w=178;
        lang::paint(lang::dynamic(s), x, y + (7 * size - h)/2, w, h, [&](int i,int j) {
            if (unsigned(i)<width && unsigned(j)<height) surface[j][i] = color;
        }, x!=112 && x!=418 && x!=436 && x!=68 && x!=748 && x!=642);
        return;
    }
    glyphsAt(s, [&](int n, int i, int j) {
        fill(x + (n * 6 + i) * size, y + j * size, size, size, color);
    });
}
inline void key(int x, int y, const char *s, int w) {
    controls::keycap(x,y,w,36,s,fill);
}
inline void paragraph(int top, const char *s, U color) {
    if (lang::index) {
        auto t = lang::get(s);
        auto lines = lang::wrap(t, 400);
        int pitch = std::min(26, 78 / std::max(1,int(lines.size())));
        for (auto line : lines) {
            lang::paint(line,418,top-5,800,pitch-2,[&](int i,int j){surface[j][i]=color;},false,24,true);
            top += pitch;
        }
        return;
    }
    std::string line;
    while (*s) {
        auto n = strcspn(s, " ");
        if (line.size() + 1 + n > 65) {
            text(418, top, line.c_str(), color);
            top += 26;
            line.clear();
        }
        if (!line.empty())
            line += ' ';
        line.append(s, n);
        s += n;
        if (*s)
            ++s;
    }
    text(418, top, line.c_str(), color);
}
inline void exhibit() {
    fill(418, 213, 806, 144, deep);
    for (int y = 225; y < 357; y += 16)
        for (int x = 430; x < 1220; x += 16)
            fill(x, y, 2, 2, 0x183143);
    if (page == 0) {
        strip(true, 565, 239, 4, fill);
    } else if (page == 1) {
        strip(false, 483, 245, 2, fill);
        strip(false, 900, 245, 2, fill);
        text(512, 303, "2A  /  RISES", cyan);
        text(934, 303, "2B  /  FALLS", hot);
    } else if (page == 2) {
        text(462, 235, "BASS ERR", hot, 3);
        text(462, 281, "READ    ACCESS CODE", ink);
        text(462, 315, "ACCESS ADDRESS 00080012", ink);
        text(902, 281, "SR 2004", sub);
        text(902, 315, "PC 00052372", sub);
    } else if (page == 3) {
        const char *keys[] = {"BREAK", "Q", "W", "F6"};
        const char *uses[] = {"PAUSE", "FULL AUTO", "NORMAL SHOT", "GAME OVER"};
        for (int i = 0; i < 4; ++i) {
            int x = 526 + i * 196;
            key(x - 46, 247, keys[i], 92);
            text(x - 6 * int(strlen(uses[i])), 306, uses[i], i == 3 ? amber : cyan);
        }
    } else {
        for (int i = 0; i < 2; ++i) {
            int x = 555 + 524 * i;
            fill(x - 56, 278, 112, 16, edge);
            fill(x - 34, 248, 8, 30, sub);
            fill(x - 44, 236, 28, 22, i ? hot : cyan);
            fill(x + 15, 268, 23, 10, i ? hot : cyan);
            text(x - 36, 313, i ? "PORT 2" : "PORT 1", ink);
            fill(i ? 875 : 623, 284, 140, 2, edge);
        }
        text(801, 277, "OR", cyan, 3);
    }
}
} // namespace journal
} // namespace extras

#include "rank_guide.h"
#include "cinema.h"
#include "control_screen.h"
#include "manual.h"

namespace extras::journal {
inline void paint() {
    fill(0, 0, width, height, 0x040a11);
    fill(18, 16, 1244, 688, edge);
    fill(20, 18, 1240, 684, plate);
    fill(46, 48, 6, 25, cyan);
    text(66, 49, "EXTRAS", ink, 3);
    auto section = [](int x, int w, const char *name, Tab id) {
        bool selected = tab == id;
        fill(x, 33, w, 60, selected ? rail : deep);
        fill(x, 91, w, 3, selected ? cyan : edge);
        caption(x+8,51,w-16,24,name,selected ? cyan : sub,true);
    };
    section(190, 154, "CONTROLS", Controls);
    section(350, 138, "MANUAL", Manual);
    section(494, 244, "CUT CONTENT JOURNAL", Journal);
    section(744, 174, "RANK BIBLE", Rank);
    section(924, 141, "CINEMA", Cinema);
    section(1071, 165, "HISTORY", History);
    fill(44, 103, 1192, 1, edge);
    fill(44, 651, 1192, 1, edge);
    if (tab == Controls) return controlScreen();
    if (tab == Rank && guide::editing) {
        guide::calculator();
        return;
    }
    if(tab==History && photo>=0)return photoView();
    key(46, 660, pad ? "D-PAD" : "UP/DOWN", 106);
    caption(168,667,134,22,tab == Rank || tab == Manual ? "CHAPTER" : tab == Cinema ? "SELECT" : "ENTRY",ink);
    key(310, 660, pad ? "LB/RB" : "Q/E", 94);
    text(420, 671, "CHANGE TAB", ink);
    key(1072, 660, pad ? "B" : "ESC", 70);
    text(1164, 671, "BACK", ink);
    if (tab == Manual) return manual::paint();
    if (tab == Cinema) return cinemaPage();
    if (tab == History) return historyPageView();
    if (tab == Rank) {
        guide::paint();
        return;
    }
    text(46, 134, "ARCHIVE", sub);
    for (int i = 0; i < count; ++i) {
        int y = 173 + i * 66;
        fill(46, y, 320, 56, i == page ? 0x163746 : rail);
        if (i == page)
            fill(46, y, 5, 56, cyan);
        char number[] = {'0', char('1' + i), 0};
        text(66, y + 21, number, i == page ? cyan : sub);
        text(112, y + 21, entries[i].name, i == page ? ink : sub);
    }
    text(46, 601, "X68000  /  1988", edge);
    fill(389, 126, 1, 494, edge);
    auto &file = entries[page];
    text(418, 134, file.category, cyan);
    char number[] = {'0', char('1' + page), ' ', '/', ' ', '0', char('0' + count), 0};
    text(1140, 134, number, hot);
    text(418, 170, file.heading, ink, 3);
    exhibit();
    paragraph(387, file.note, ink);
    paragraph(480, file.detail, sub);
    if (!page) {
        fill(418, 565, 326, 56, hot);
        key(428,575,pad?"A":"ENTER",78);
        caption(516,581,218,24,"FIGHT SERPENT",deep,true);
        char summary[48];
        snprintf(summary, sizeof summary, "SERPENTS DEFEATED  /  %u", defeated);
        const char *hint = pad ? "ENDLESS  /  START TO EXIT" : "ENDLESS  /  P TO EXIT";
        if (result == Failed)
            hint = "COULD NOT LOAD ARENA";
        text(778, 586, result == Left ? summary : hint, result == Left ? cyan : sub);
    }
}
} // namespace extras::journal
