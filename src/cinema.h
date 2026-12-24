#pragma once
namespace extras::journal {
inline void caption(int x,int y,int w,int h,lang::S key,U color,bool center=false) {
    lang::paint(lang::get(key),x,y,w,h,[=](int i,int j){surface[j][i]=color;},center,0,true);
}
// The photographs in the opening and ending share the title page's RLE format.
inline void still(int sector,int blocks,int x,int y,int zoom,int top=0,int lines=256) {
    diskPicture(sector,blocks,[=](int i,int j,U color,int){
        if (j>=top && j<top+lines)
            fill(x+i*zoom,y+(j-top)*zoom,zoom,zoom,color);
    });
}
inline void cinemaPage(){
    fill(62,118,516,516,edge);
    if(cinema::ending) still(258,41,64,120,2);
    else still(224,34,64,120,2);
    caption(633,146,555,22,"SHARP X68000  /  1988",cyan);
    caption(631,182,585,36,"DISK SEQUENCES",ink);
    for(int i:{0,1}){
        int y=246+120*i;
        bool selected=i==int(cinema::ending);
        fill(632,y,582,104,selected?0x163746:deep);
        fill(632,y,5,104,selected?cyan:edge);
        text(657,y+26,i?"02":"01",selected?cyan:sub);
        caption(716,y+14,360,34,i?"ENDING":"INTRO",selected?ink:sub);
        caption(716,y+62,474,22,i?"Epilogue and credits":"The attack on Leda",selected?cyan:sub);
        caption(1129,y+20,70,24,i?"03:32":"00:39",selected?cyan:sub);
    }
    fill(632,506,582,1,edge);
    key(632,542,pad?"A":"ENTER",94);
    auto action=lang::tr("PLAY")+" / "+lang::tr("PAUSE");
    caption(746,546,454,28,action,cyan);
}

enum Album { NoPhotos, Preview, Release };
struct Story {
    const char *name,*section,*source,*question,*first,*second;
    const char *issue=nullptr;
    Album album=NoPhotos;
};
// Editorial summaries. Bibliography and the native records are in HISTORY.md.
inline constexpr Story stories[]={
    {"NAOSUKE ARAI", "INTERVIEW NOTES", "FAMITSU  /  2016.10.08",
     "What impressed the team?",
     "Naosuke Arai of Technosoft remembers seeing Gradius on the X68000. The same computer could run an arcade-quality game and serve as a development machine.",
     "Arai says that building Thunder Force II on the Sharp gave the team experience it could put to work on later hardware."},
    {"NAOKI HORII", "INTERVIEW NOTES", "FAMITSU  /  2016.10.08",
     "What did a player remember?",
     "M2's Naoki Horii remembers playing Thunder Force II on the X68000. He already knew the series from his first computer, a Sharp X1.",
     "He even used to imitate the gravelly voice on the first game's title screen. That memory goes back to the X1, one generation before this adventure."},
    {"DISKS A AND B", "SHARP X68000  /  1988", "GAME PRESERVATION SOCIETY  /  GACN 8811008307006",
     "What came in the box?",
     "The 1988 game came on two 5.25-inch 2HD floppy disks. The Game Preservation Society lists them as A and B.",
     "Both films in Cinema read their pictures from disk A. When stage 01 loads, the game reads the map and enemy events from disk B."},
    {"SOUND CREDITS", "THUNDER FORCE II  /  X68000", "CINEMA  /  FAMITSU 2016  /  WAVE MASTER 2022",
     "Who made the sounds?",
     "Watch the credits in Cinema. Tomomi Otani is credited for the music and Naosuke Arai for sound effects.",
     "The CD booklet includes comments from Arai. His work at Technosoft also included the software used to edit and play FM music."},
    {"SOUNDTRACK", "WAVE MASTER  /  2022.02.24", "WAVE MASTER  /  WM-0840~1  /  2 CD",
     "Which CD has the original score?",
     "Wave Master released Technosoft Music Collection - Thunder Force I & II on 24 February 2022. The X68000 score made its CD debut with new recordings from real hardware.",
     "Look for tracks 08 to 33 on disc 1. Even the loading music has its own track, 08. The intro is 10 and the ending is 31. Disc 2 features the Mega Drive version."},
#include "press.inc"
};
inline int photo=-1;
inline int photoCount(Album a){return a==Preview?8:a==Release?5:0;}
inline bool photoInput(U edge){
    if(tab!=History)return false;
    int count=photoCount(stories[historyPage].album);
    if(!count)return false;
    if(photo<0){
        if(!(edge&32) || (edge&79))return false;
        photo=0;
    }else if(edge&64)photo=-1;
    else if(edge&47)photo=(photo+((edge&5)?count-1:1))%count;
    return true;
}
// Unretouched page photographs, BGR24. Sample at display time only.
inline void pressPhoto(Album a,int n,int x,int y,int w,int h){
    constexpr int offset=448*312*8*3;
    static const auto bank=[](){
        std::vector<B> data(offset+536*360*5*3);
        std::ifstream file("press.bgr", std::ios::binary);
        if (!file.read((char*)data.data(),data.size())) data.clear();
        return data;
    }();
    if (bank.empty()) return;
    int sw=a==Preview?448:536,sh=a==Preview?312:360;
    auto src=bank.data()+(a==Preview?0:offset)+n*sw*sh*3;
    fill(x-2,y-2,w+4,h+4,steel);
    for(int j=0;j<h;++j){
        auto line=src+(j*sh/h)*sw*3;
        for(int i=0;i<w;++i){
            auto c=line+(i*sw/w)*3;
            surface[y+j][x+i]=U(c[2])<<16|U(c[1])<<8|c[0];
        }
    }
}
inline constexpr const char *photoNotes[]={
    "Stage 1. A fortress towers over the player's ship.",
    "Fire at the control unit on the left to open the gate briefly.",
    "The first map seen from above, with lakes and forests.",
    "A miniboss in the only finished side-scrolling section of this build.",
    "The boss fires a laser down the corridor.",
    "The fight continues as red orbs fly toward the ship.",
    "One of the fortresses in the second overhead area.",
    "Flying into heavy fire in the third overhead area.",
    "The title screen of the finished game.",
    "The opening movie reveals the enemy superweapon.",
    "A planet under attack in the opening sequence.",
    "The second side-scrolling section takes the fight into the city.",
    "A miniboss further along the route. The writer recommends powering up first.",
};
inline void photoView(){
    auto &s=stories[historyPage];
    bool dev=s.album==Preview;
    int count=photoCount(s.album);
    caption(48,139,356,28,dev?"IN DEVELOPMENT":"FINAL VERSION",cyan);
    caption(48,192,356,28,s.name,ink);
    caption(48,232,356,24,s.section,sub);
    char pos[48];
    snprintf(pos,sizeof pos,"%s   /   P. %d",dev?"1988.11":"1988.12",dev?(photo<5?294:295):297);
    caption(48,270,352,24,pos,sub);
    fill(48,320,345,2,edge);
    snprintf(pos,sizeof pos,"%02d / %02d",photo+1,count);
    caption(48,346,344,34,pos,ink);
    for(int i=0;i<count;++i)fill(48+i*42,404,36,6,i==photo?cyan:edge);
    int y=450;
    for(auto line:lang::wrap(lang::get(photoNotes[photo+(dev?0:8)]),185)){
        caption(48,y,372,24,line,ink);
        y+=29;
    }
    pressPhoto(s.album,photo,489,152,660,dev?460:444);
    key(46,660,pad?"D-PAD":"< / >",104);
    key(168,660,pad?"A":"ENTER",94);
    caption(282,667,520,22,"NEXT PHOTO",ink);
    key(1072,660,pad?"B":"ESC",70);
    text(1164,671,"BACK",ink);
}
inline void historyArt(){
    fill(418,206,806,142,deep);
    if(historyPage<2){
        if(historyPage==0) still(224,34,438,208,2,78,69);
        else still(160,26,438,208,2,81,69);
        text(980,246,historyPage?"M2":"TECHNOSOFT",cyan);
        caption(980,284,230,24,stories[historyPage].name,ink);
    }else if(historyPage==2){
        for(int i:{0,1}){
            int x=532+i*338;
            fill(x,218,118,118,steel);
            fill(x+2,220,114,114,rail);
            fill(x+10,226,92,25,i?hot:cyan);
            text(x+17,232,i?"B":"A",deep);
            for(int j=-18;j<=18;++j){
                int dx=int(std::sqrt(324-j*j));
                fill(x+59-dx,276+j,2*dx+1,1,deep);
                if(abs(j)<=12){
                    dx=int(std::sqrt(144-j*j));
                    fill(x+59-dx,276+j,2*dx+1,1,steel);
                }
            }
            fill(x+53,300,12,27,deep);
            text(x+138,270,"2HD",sub);
        }
    }else if(historyPage==3){
        still(200,24,428,207,1,87,140);
        caption(722,234,220,22,"MUSIC",cyan);
        caption(722,263,220,24,"TOMOMI OTANI",ink);
        caption(961,234,252,22,"SOUND EFFECTS",cyan);
        caption(961,263,252,24,"NAOSUKE ARAI",ink);
        fill(722,312,464,2,edge);
    }else{
        for(int j=-61;j<=61;j++)for(int i=-61;i<=61;i++){
            int r=i*i+j*j;
            if(r>61*61 || r<10*10) continue;
            bool shine=abs(i+j*2)<15 || abs(2*i-j)<18;
            surface[277+j][526+i]=r<17*17?steel:r>57*57?ink:shine?cyan:sub;
        }
        caption(642,229,542,24,"TECHNOSOFT MUSIC COLLECTION",sub);
        caption(642,263,542,34,"THUNDER FORCE I & II",ink);
        caption(642,308,542,22,"X68000   /   CD 1   /   08 - 33",cyan);
    }
}
inline void historyPageView(){
    const auto &s=stories[historyPage];
    constexpr int total=int(std::size(stories)), visible=8;
    const int first=std::clamp(historyPage-3,0,total-visible);
    caption(46,128,205,22,s.issue?"PRESS ARCHIVE":"ARCHIVE",sub);
    char number[24];
    snprintf(number,sizeof number,"%02d / %02d",historyPage+1,total);
    caption(272,128,94,22,number,cyan);
    fill(375,165,3,466,rail);
    fill(375,165+first*466/total,3,visible*466/total,cyan);
    for(int i=first;i<first+visible;++i){
        int y=165+(i-first)*59;
        bool active=i==historyPage;
        fill(46,y,320,53,active?0x163746:rail);
        if(active)fill(46,y,5,53,cyan);
        snprintf(number,sizeof number,"%02d",i+1);
        text(62,y+20,number,active?cyan:sub);
        auto &row=stories[i];
        caption(103,y+(row.issue?4:14),252,24,row.name,active?ink:sub);
        if(row.issue)caption(104,y+29,250,18,row.issue,active?cyan:sub);
    }
    fill(389,126,1,494,edge);
    caption(418,125,490,22,s.section,cyan);
    if(s.album!=NoPhotos){
        caption(932,125,292,22,s.album==Preview?"IN DEVELOPMENT":"FINAL VERSION",hot,true);
        key(690,660,pad?"A":"ENTER",94);
        caption(804,667,252,22,lang::tr("PHOTOS")+"  /  "+std::to_string(photoCount(s.album)),cyan);
    }
    caption(418,158,806,32,s.question,ink);
    int y=369;
    if(!s.issue)historyArt();
    else if(s.album!=NoPhotos){
        int i=0;
        for(int n:{0,s.album==Preview?3:2,s.album==Preview?7:3})
            pressPhoto(s.album,n,420+274*i++,206,252,s.album==Preview?175:169);
        y=396;
    }else{
        // Cover dates, October 1988 through April 1989. Beep spans two issues.
        constexpr const char *months[]={"1988.10","1988.11","1988.12","1989.01","1989.02","1989.03","1989.04"};
        for(int i=0;i<7;++i){
            int x=418+116*i;
            bool selected=lang::S(s.issue).find(months[i])!=lang::S::npos;
            fill(x,224,110,52,selected?0x163746:rail);
            caption(x,237,110,22,months[i],selected?ink:sub,true);
            fill(x,276,110,4,selected?hot:edge);
        }
        y=323;
    }
    int pitchLimit=s.issue?(s.album==NoPhotos?32:25):26;
    int budget=582-y;
    int lines=int(lang::wrap(lang::get(s.first),400).size()+lang::wrap(lang::get(s.second),400).size());
    int pitch=std::min(pitchLimit,budget/lines);
    for(auto line:{s.first,s.second}){
        auto rows=lang::wrap(lang::get(line),400);
        for(auto row:rows){
            lang::paint(row,418,y,806,std::min(24,pitch-2),[&](int i,int j){surface[j][i]=line==s.first?ink:sub;},false,24,true);
            y+=pitch;
        }
        y+=12;
    }
    fill(418,596,806,40,rail);
    fill(418,596,4,40,cyan);
    caption(435,605,778,22,s.source,cyan);
}
} // namespace extras::journal
