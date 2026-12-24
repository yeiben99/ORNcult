#pragma once

// Original field notes for the PC edition. The first three entries follow
// the translated Disk A introduction. Press photos use the History albums.
namespace extras::manual {
namespace j = journal;
using namespace radar;
enum Art {
    Leda, Fortress, Launch, Route,
    Compass, MapKey, BombKey, Base,
    Gate, Grille, Squad, Border,
    City, Carrier, Pair, Boss,
    FireKey, Upgrade, SwitchKey, Orbit,
    Eight, Capsule, Shield, Life,
};
struct Card { Art art; const char *heading, *body; };
struct Chapter { const char *name; Card cards[4]; };
inline constexpr Chapter chapters[] = {
    {"MISSION", {
        {Leda, "LEDA",
         "A massive energy blast wiped out Leda, the best defended planet in the Federation, in an instant."},
        {Fortress, "PLEAREOS",
         "The attack came from Pleareos, the fearsome battle fortress built by the ORN Empire."},
        {Launch, "EXCELIZA",
         "Launch, Exceliza! Put an end to ORN's plans!"},
        {Route, "FLIGHT PATH",
         "Fly five pairs of stages. Each starts overhead and continues from the side. Stage 11 is the final overhead assault."},
    }},
    {"TOP VIEW", {
        {Compass, "STEERING",
         "Choose one of eight directions. Release the stick and the ship keeps flying that way. Turn early to clear walls."},
        {MapKey, "MAP",
         "Open the map to check your position and plan a route to the four bases. The map is unavailable in stage 11."},
        {BombKey, "BOMB",
         "Firing also drops a bomb ahead of you. Line up with a ground target and fire before you fly over it."},
        {Base, "BASE CORE",
         "Bomb the core at the center of each base. If it survives, turn back for another pass. Destroy all four in any order."},
    }},
    {"BARRIERS", {
        {Gate, "GATE",
         "In stage 01, hit the switches 11 times in total. All three gates open together. Cross before they close."},
        {Grille, "BREAKABLE",
         "Some grilles break under fire. Wait for a gap before crossing. A solid wall behind a grille still blocks your path."},
        {Squad, "WAVES",
         "Your position determines which squadrons can appear. Circling in the same sector can bring another wave."},
        {Border, "FINAL BASE",
         "After the fourth base in stage 11, you can no longer fly through the map edges. Stay inside and attack the final base."},
    }},
    {"SIDE VIEW", {
        {City, "DODGE AND SURVIVE",
         "The screen scrolls on its own. Look ahead for gaps and leave room behind you to dodge incoming fire."},
        {Carrier, "NEXT CARRIER",
         "Carriers arrive at fixed points along the route, regardless of your kill count. Shoot one and pick up its cargo."},
        {Pair, "MIDBOSS",
         "In stages 06 and 10 two ships attack together. Concentrate fire on one to give yourself room to move."},
        {Boss, "BOSS FIGHT",
         "Defeat the boss to finish the stage. The first boss has two phases. Keep dodging after the first explosion."},
    }},
    {"WEAPONS", {
        {FireKey, "TWIN  /  BACK",
         "Start with TWIN for targets ahead. Switch to BACK when enemies close in from behind."},
        {Upgrade, "LASER  /  WIDE  /  MEGA",
         "LASER upgrades TWIN. BACK upgrades to WIDE in top view and MEGA in side view."},
        {SwitchKey, "SWITCH WEAPON",
         "Each view has six weapon slots. Cycle through the weapons you own. Your old loadout returns when the view changes back."},
        {Orbit, "SATELLITES",
         "Up to two satellites orbit your ship and intercept bullets. SAT SPEED makes them spin faster."},
    }},
    {"SUPPLIES", {
        {Eight, "GROUND TARGETS",
         "In top view, every eight ground kills give you a chance to see a capsule. Flying enemies do not count."},
        {Capsule, "OPEN CAPSULE",
         "Shoot the capsule to open it. Fly over the item it releases to get the upgrade."},
        {Shield, "INVINCIBLE",
         "The invincibility item protects you briefly. You also get a short grace period each time you respawn."},
        {Life, "SPARE LIVES",
         "Earn a spare ship at 20,000 points, then every 50,000 more. A 1UP pickup gives you an extra ship right away."},
    }},
};
constexpr int count = int(std::size(chapters));
constexpr int lineWidth = 336;

inline void illustrate(Art art, int x, int y) {
    using j::fill;
    using guide::sprite;
    fill(x-68,y-46,136,92,deep);
    for(int v=-36; v<=36; v+=12)
        for(int u=-60; u<=60; u+=12) fill(x+u,y+v,2,2,0x173245);
    auto photo = [&](int n) {
        j::pressPhoto(j::Release,n,x-68,y-46,136,92);
        fill(x-70,y+45,140,3,cyan);
    };
    auto padKey = [&](const char *kbd,const char *button,const char *action) {
        j::key(x-49,y-31,pad?button:kbd,98);
        j::caption(x-64,y+11,128,21,action,cyan,true);
    };
    switch(art) {
    case Leda: photo(2); break;
    case Fortress: photo(1); break;
    case Launch:
        diskPicture(224,34,[=](int i,int k,U c,int){
            if (i>=60 && i<196 && k>=78 && k<170) j::surface[y+k-124][x+i-128]=c;
        });
        break;
    case Route:
        for(int n=0;n<11;++n){
            int u=x-55+n%5*24, v=y+(n<5?-36:n<10?-11:14);
            fill(u,v,21,21,n==10?hot:n%2?edge:cyan);
            j::caption(u,v+2,21,17,std::to_string(n+1),n%2?ink:deep,true);
        }
        fill(x-30,y+23,92,2,hot);
        break;
    case Compass:
        for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b)if(a||b) {
            for(int t=9;t<=29;++t)fill(x+a*t-1,y+b*t-1,3,3,edge);
            fill(x+a*30-4,y+b*30-4,9,9,b==-1&&!a?hot:cyan);
        }
        fill(x-4,y-4,9,9,ink);
        break;
    case MapKey: padKey("M","VIEW","MAP"); break;
    case BombKey: case FireKey: padKey("Z","X","FIRE"); break;
    case SwitchKey: padKey("X","B","WEAPON"); break;
    case Base: case Gate: case Boss:
        j::pressPhoto(j::Preview,art==Base?0:art==Gate?1:4,x-68,y-46,136,92);
        fill(x-70,y+45,140,3,amber);
        break;
    case Grille:
        for(int i=-54;i<=54;i+=12) {
            if(abs(i)>20) fill(x+i-4,y-28,8,56,steel);
            else for(int t=-28;t<28;t+=8)fill(x+i-4,y+t,8,4,lime);
        }
        break;
    case Squad:
        sprite(x-37,y-17,0x187,8);
        sprite(x+37,y-17,0x187,8);
        sprite(x,y+19,0x187,8);
        break;
    case Pair:
        j::caption(x-62,y-37,124,22,"06 / 10",sub,true);
        for(int u:{x-31,x+31}) {
            fill(u-21,y-6,42,38,edge);
            fill(u-18,y-3,36,32,deep);
            fill(u-6,y+7,12,12,rose);
        }
        break;
    case Border:
        fill(x-55,y-36,110,72,amber);
        fill(x-51,y-32,102,64,deep);
        fill(x-16,y-16,32,32,hot);
        j::caption(x-16,y-13,32,26,"F",deep,true);
        break;
    case City: photo(3); break;
    case Carrier: sprite(x,y,0x2f5,15,5); break;
    case Upgrade: sprite(x,y,0x2fa,11,5); break;
    case Orbit:
        sprite(x-29,y,0x2f8,13);
        sprite(x+29,y,0x2f9,13);
        break;
    case Eight:
        for(int i=0;i<8;i++)fill(x-57+i*14,y-34,11,10,hot);
        sprite(x,y+9,0x2f5,15);
        break;
    case Capsule:
        sprite(x-38,y,0x2f5,15);
        for(int i=0;i<10;i++) fill(x-5+i,y-10+i,3,22-i*2,hot);
        sprite(x+38,y,0x2fa,11);
        break;
    case Shield: sprite(x,y,0x2f6,10,5); break;
    case Life: sprite(x,y,0x2f7,10,5); break;
    }
}

inline void paint() {
    using j::fill;
    using j::caption;
    auto &chapter=chapters[manualPage];
    caption(47,124,288,26,"PILOT'S GUIDE",cyan);
    for(int i=0;i<count;++i) {
        bool selected=i==manualPage;
        int y=167+56*i;
        fill(46,y,285,49,selected?0x163746:j::rail);
        if(selected) fill(46,y,5,49,cyan);
        caption(62,y+13,32,22,"0"+std::to_string(i+1),selected?cyan:sub);
        caption(107,y+12,212,24,chapters[i].name,selected?ink:sub);
    }
    fill(46,513,285,118,deep);
    diskPicture(200,24,[](int i,int k,U c,int){
        if(k>=90 && k<170) j::surface[518+k-90][60+i]=c;
    });
    caption(55,601,268,22,"SHARP X68000  /  1988",sub,true);
    fill(351,123,1,509,edge);
    caption(375,119,700,34,chapter.name,ink);
    caption(1126,124,105,24,"0"+std::to_string(manualPage+1)+" / 0"+std::to_string(count),hot,true);
    bool preview=false, release=false;
    for(int i=0;i<4;i++) {
        const auto &card=chapter.cards[i];
        int y=165+i*118;
        fill(374,y,862,108,0x0d2030);
        illustrate(card.art,454,y+54);
        preview |= card.art==Base || card.art==Gate || card.art==Boss;
        release |= card.art==Leda || card.art==Fortress || card.art==City;
        auto lines=lang::wrap(lang::get(card.body),lineWidth);
        int top=y+(lines.size()<3?14:3);
        caption(543,top,674,24,card.heading,hot);
        for(auto line:lines) {
            top+=25;
            lang::paint(line,543,top,676,24,[](int x,int v){j::surface[v][x]=ink;},false,0,true);
        }
    }
    if(preview || release){
        caption(378,628,260,18,"Micom BASIC Magazine",sub);
        if(preview) caption(655,628,280,18,"11/1988  "+lang::tr("IN DEVELOPMENT"),amber);
        if(release) caption(preview?941:655,628,280,18,"12/1988  "+lang::tr("FINAL VERSION"),cyan);
    }
}
} // namespace extras::manual
