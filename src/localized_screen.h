#pragma once
#include "tutorial.h"
namespace localized {
using namespace radar;
struct Caption { U record; int top, end; const char *key; };
inline Caption current() {
    // The guest clears the text planes between photographs. Keep all the
    // Japanese lettering and every author's name on the original path.
    if (!nav.caption || lang::index == 1) return {};
    constexpr Caption cues[] = {
        {0x5922e,180,254,"A massive energy blast wiped out Leda, the best defended planet in the Federation, in an instant."},
        {0x5931c,180,235,"The attack came from Pleareos, the fearsome battle fortress built by the ORN Empire."},
        {0x593d4,0,74,"Federation Command ordered every combat unit near ORN to destroy Pleareos."},
        {0x594c2,0,38,"Launch, Exceliza! Put an end to ORN's plans!"},
        {0x5960e,180,235,"With one desperate shot, Exceliza pierced the core of Pleareos!"},
        {0x596ce,216,254,"Pleareos vanished into the darkness of space..."},
        {0x59762,230,254,"\"Mission complete. Returning to base!\""},
        {0x59856,126,144,"STAFF"}, {0x5988c,108,126,"PROGRAM"},
        {0x598e0,108,144,"GRAPHICS AND DESIGN"}, {0x5996e,108,126,"STAGE DESIGN"},
        {0x599c8,108,126,"MUSIC"}, {0x59a26,108,126,"SOUND EFFECTS"},
        {0x59a84,108,126,"SCRIPT"}, {0x59af8,108,144,"SPECIAL THANKS"}
    };
    for (auto c : cues)
        if (nav.caption == c.record) return c;
    return {};
}
inline void fill(int x,int y,int w,int h,U c) {
    for (int j=std::max(y,0);j<std::min(H,y+h);++j)
        std::fill_n(pixels[j]+x,w,c);
}
inline void line(lang::S s,int x,int y,int w,int h,U c,bool middle=true) {
    lang::paint(s,x,y,w,h,[=](int i,int j){if(unsigned(j)<H) pixels[j][i]=c;},middle,0,true);
}
inline void screen(Caption c) {
    if (c.record) {
        auto body = lang::get(c.key);
        bool credit = c.record >= 0x59856;
        auto lines = lang::wrap(body,credit ? 240 : 234);
        int h = std::min(credit ? 17 : 13,(c.end-c.top)/int(lines.size()));
        int y = (c.top+c.end-int(lines.size())*h)/2;
        for (auto t : lines) {
            for (int d : {-1,1}) {
                line(t,6+d,y,244,h,0x030619);
                line(t,6,y+d,244,h,0x030619);
            }
            line(t,6,y,244,h,0xffffff);
            y += h;
        }
    }
    if (!lang::index) return;
    if (nav.config) {
        const char *rows[]={"EXIT","STAGE","DIFFICULTY","STOCK","SHOT","MUSIC","SOUND","VOICE"};
        const char *modes[]={"NORMAL","HARD","VERY HARD","EASY"};
        U bg=pixels[57][37];
        fill(35,60,186,16,bg);
        line(lang::get("CONFIGURATION MODE"),36,62,184,12,hot);
        for (int i=0;i<8;i++) {
            int y=80+i*16;
            bool selected=false;
            for (int j=0;j<8;j++) for(int x=40;x<78;x++)
                selected |= pixels[y+j][x]==rgb(rw(0xe82216));
            fill(35,y-2,68,12,selected ? hot : bg);
            line(lang::get(rows[i]),38,y-2,63,12,selected ? deep : ink,false);
            if (i==2 || i==4) {
                fill(103,y-2,116,12,bg);
                const char *v=i==2 ? modes[rw(0x5ac5c)&3] : rw(0x5ade0) ? "FULL AUTO" : "NORMAL SHOT";
                line(lang::get(v),104,y-2,114,12,ink,false);
            }
        }
    } else if (nav.mapReady) {
        constexpr const char *areas[]={"PLANET OF NEPURA","UNDERGROUND CITY","DUMP ZONE","UNDEVELOPED REGION","ANCIENT RUINS"};
        auto mapLabel=[](const char *name,int x,int y,int w,U color) {
            fill(x,y-2,w,12,deep);
            line(lang::get(name),x+1,y-2,w-2,12,color);
        };
        mapLabel(areas[std::clamp(int(rw(0x704a))-1,0,4)],14,16,152,ink);
        mapLabel("BASES",174,160,68,waveRed);
        mapLabel("REMAINING",178,176,44,lime);
        mapLabel("LOCATION",174,200,68,cyan);
    } else if (nav.message) {
        auto banner=[](const char *key,int y,U color,int h=12) {
            fill(54,y-2,156,h,0);
            line(lang::get(key),54,y-2,156,h,color);
        };
        if (nav.message==1) {
            banner("STAGE CLEAR",112,hot);
            banner("GOTO NEXT STAGE",128,ink);
        } else {
            banner("GAME OVER",120,0xff6532,22);
            if (nav.message==2) {
                banner("CONTINUE",224,ink);
                line(std::to_string(m[0x50266]-'0'),174,222,16,12,hot);
                if (nav.firePrompt) banner("PUSH FIRE TRIGGER",240,ink);
            }
        }
    } else if (rw(0x52686) && nav.hudPresent && (nav.overhead || nav.lateral)) {
        fill(77,230,112,12,deep);
        line(lang::get("DEMONSTRATION"),77,230,112,12,ink);
    }
}
inline void movie() {
    auto &p=tutorial::movie;
    int n=(p.start()+(p.choosing ? (p.side ? 2200 : 2900) : p.elapsed))/40;
    const char *heads[]={"DESTROY ALL 4 BASES","PRESS FIRE","KEEP FIRING","1 DOWN, 3 TO GO","DODGE AND SURVIVE","REACH THE BOSS"};
    const char *tips[]={"FIND A, B, C AND D ON YOUR RADAR","YOU ALSO DROP AN AIR-TO-GROUND BOMB",
        "BOMB GROUND ENEMIES AND BASE CORES","DESTROY ALL FOUR TO MOVE ON","AVOID WALLS AND ENEMY FIRE","DEFEAT IT TO CLEAR THE STAGE"};
    int k=n<100 ? 0 : n<200 ? 1 : n<263 ? 2 : n<300 ? 3 : n<400 ? 4 : 5;
    fill(13,0,243,19,deep);
    line(lang::dynamic(p.side ? "STAGE 02" : "STAGE 01"),16,4,104,12,ink,false);
    line(lang::get(p.side ? "SIDE VIEW" : "TOP VIEW"),130,4,122,12,p.side?amber:cyan);
    fill(0,215,256,41,deep);
    line(lang::get(heads[k]),4,217,248,19,ink);
    line(lang::get(tips[k]),3,240,250,12,hot);
    if (n<100 || n>=263) return;
    // The moving callouts in the lossless film have a solid 13-line frame.
    for (auto s:{"BOMB",n<200?"GROUND ENEMY":"BASE CORE"}) {
        bool bomb=s[0]=='B' && s[1]=='O';
        int w=6*int(strlen(s))+6, x=bomb?148:(n<200?95:96)-w;
        U fade=std::max(0,7-std::min(n-100,300-n))*32;
        U col=zones::blend(bomb?cyan:hot,deep,fade);
        for (int y=20;y<202;y++) {
            if ((pixels[y][x]&0xffffff)!=col || (pixels[y-1][x]&0xffffff)==col) continue;
            bool match=true;
            for (int i=0;i<w;i++) match &= (pixels[y][x+i]&0xffffff)==col;
            if (!match) continue;
            fill(x,y,w,13,col);
            line(lang::get(s),x,y,w,12,zones::blend(outline,deep,fade));
            break;
        }
    }
}
} // namespace localized
