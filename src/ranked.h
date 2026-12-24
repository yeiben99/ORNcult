#pragma once
#include <sstream>
#include <tuple>

// The overlay owns input and freezes the guest everywhere except a run or
// its ending. Each run borrows the same title checkpoint as the other extras.
namespace ranked {
enum Route { Full, Side, Top, Routes };
enum Screen { Closed, Choose, Name, Play, Pause, Quit, Credits, Scores };
inline Screen screen = Closed;
inline bool overlay() { return screen != Closed && screen != Play && screen != Credits; }
inline constexpr const char *names[] = {"1CC", "1CC SIDE ONLY", "1CC TOP ONLY", "RANKINGS"};
inline constexpr const char *paths[] = {"01 02 03 04 05 06 07 08 09 10 11", "02 04 06 08 10", "01 03 05 07 09 11"};
inline constexpr int rows=10, all=12;
inline constexpr lang::S keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.";
struct Entry { std::string pilot; U score; int stage; };
inline std::vector<Entry> best[Routes];
inline int cursor, table, slot=-1, keyIndex, reached;
inline std::string pilot;
inline const char *notice=nullptr;
inline bool starting, finished, cleared, submitted, quitting;
inline U points;
inline bool valid(lang::S name) {
    return !name.empty() && name.size()<=10 && name.find_first_not_of(keys)==lang::S::npos;
}
inline bool onRoute(int route,int stage) {
    return stage==all || (stage>=1 && stage<=11 && (route==Full || (stage%2==0)==(route==Side)));
}
inline int add(int route,const Entry &entry) {
    auto &list=best[route];
    auto pos=std::upper_bound(list.begin(),list.end(),entry,[](const Entry &a,const Entry &b){
        return std::tie(a.score,a.stage)>std::tie(b.score,b.stage);
    });
    int rank=int(pos-list.begin());
    if (rank>=rows) return -1;
    list.insert(pos,entry);
    if (list.size()>rows) list.pop_back();
    return rank;
}
inline void read() {
    for(auto &list:best)list.clear();
    std::ifstream in("rankings.txt");
    for(std::string line;std::getline(in,line);){
        std::istringstream row(line);
        Entry e{};
        int route;
        std::string extra;
        if(row>>route>>e.pilot>>e.score>>e.stage && !(row>>extra) &&
           route>=0 && route<Routes && valid(e.pilot) && e.score<=99999990 &&
           e.score%10==0 && onRoute(route,e.stage))add(route,e);
    }
}
inline void submit() {
    if(submitted || !prefs::challenge || !valid(pilot))return;
    submitted=true;
    read();
    Entry e{pilot,points,cleared?all:reached};
    slot=add(table,e);
    if(slot<0)return;
    std::ofstream out("rankings.txt",std::ios::app);
    out<<table<<' '<<pilot<<' '<<points<<' '<<e.stage<<'\n';
    out.close();
    if(!out){
        notice="COULD NOT SAVE RANKING";
        slot=-1;
        read();
    }
}
inline void open() {
    screen=Choose;
    cursor=table=0;
    notice=nullptr;
    submitted=false;
    slot=-1;
    read();
}
inline auto practice() {
    return std::tie(cheats::infinite,cheats::invincible,cheats::weapons,cheats::power,cheats::speed,
                    cheats::destination,cheats::stage);
}
inline std::tuple<int,int,int,int,int,int,int> previous;
inline void begin() {
    if(!valid(pilot)){notice="ENTER A NAME";return;}
    extras::saveTitle();
    previous=practice();
    practice()=std::make_tuple(0,0,0,0,2,-1,0);
    cheats::timing={};
    prefs::challenge=true;
    prefs::apply();
    notice=nullptr;
    starting=true;
    submitted=finished=cleared=quitting=false;
    points=0;
    slot=-1;
    reached=table==Side?2:1;
    screen=Play;
    buttons=0;
}
inline void leave(bool result) {
    practice()=previous;
    prefs::challenge=false;
    extras::restoreTitle();
    extras::reading=false;
    extras::focus=extras::Modes;
    screen=result?Scores:Choose;
    starting=finished=false;
    if(!result){slot=-1;submitted=false;}
}
// Hook only the outer stage dispatcher. Never re-run $5031C between stages:
// it clears the score, next extend and both independent weapon banks.
inline void observe(U at) {
    if(finished)return;
    switch(at){
    case 0x50134:
        starting=false;
        ww(0x704a,1);
        ww(0x7120,table==Side);
        ww(0x704c,0); // Normal
        ww(0x704e,2); // two reserves and the ship in flight
        ww(0x502ec,0); // no credits left after this one
        ww(0x571ec,0);
        ww(0x52688,0);
        break;
    case 0x50164:
        // The sixth top view has its own final core and ending.
        if(table==Top && rw(0x704a)<6)pc=0x501aa;
        break;
    case 0x501fe:
        if(table==Side)ww(0x7120,1);
        break;
    case 0x50144:
    case 0x50180:
        reached=field::stageNumber();
        break;
    case 0x501aa:
        if(table==Side && rw(0x704a)==5){
            points=rl(0x7052)%10000000u*10;
            finished=cleared=true;
        }
        break;
    case 0x50202:
        points=rl(0x7052)%10000000u*10;
        break;
    case 0x50230:
        finished=true;
        break;
    case 0x50176:
        points=rl(0x7052)%10000000u*10;
        cleared=true;
        screen=Credits;
        break;
    case 0x5017c:
        finished=true;
        break;
    }
}
// Commit at the end of the frame, never in the middle of a guest instruction.
inline void present() {
    if(finished || screen==Credits){
        submit();
        if(finished)leave(true);
    }
}
inline void type(char c) {
    if(screen!=Name)return;
    notice=nullptr;
    if(c=='\b'){if(!pilot.empty())pilot.pop_back();}
    else if(pilot.size()<10 && keys.find(c)!=lang::S::npos)pilot+=c;
}
enum Action { Up, Down, Left, Right, Confirm, Back, Start, Erase };
inline void input(Action a) {
    int delta=a==Up||a==Left?-1:a==Down||a==Right?1:0;
    bool ok=a==Confirm||a==Start;
    switch(screen){
    case Choose:
        if(a==Back)screen=Closed;
        else if(delta)cursor=(cursor+delta+4)%4;
        else if(ok){
            notice=nullptr;slot=-1;submitted=false;
            if(cursor==Routes){screen=Scores;table=0;read();}
            else{screen=Name;table=cursor;keyIndex=0;pilot.clear();}
        }
        break;
    case Name:
        if(a==Back)screen=Choose;
        else if(a==Erase)type('\b');
        else if(a==Up||a==Down)keyIndex=(keyIndex+10*delta+40)%40;
        else if(delta)keyIndex=keyIndex/10*10+(keyIndex%10+delta+10)%10;
        else if(a==Start||(ok && keyIndex==39))begin();
        else if(ok){
            type(keyIndex==38?'\b':keys[keyIndex]);
            if(pilot.size()==10)keyIndex=39;
        }
        break;
    case Play:
        if(!starting && (a==Start||a==Back)){quitting=false;screen=Pause;}
        break;
    case Pause:
        if(a==Back || a==Start)screen=Play;
        else if(delta)quitting=!quitting;
        else if(ok){ screen=quitting?Quit:Play; quitting=false; }
        break;
    case Quit:
        if(a==Back||a==Start){screen=Pause;quitting=false;}
        else if(delta)quitting=!quitting;
        else if(ok){
            if(quitting)leave(false);
            else screen=Pause;
        }
        break;
    case Credits:
        if(ok||a==Back)leave(true);
        break;
    case Scores:
        if(ok||a==Back){screen=Choose;slot=-1;notice=nullptr;submitted=false;}
        else if(delta){table=(table+Routes+delta)%Routes;slot=-1;notice=nullptr;submitted=false;}
        break;
    default:break;
    }
}
} // namespace ranked
