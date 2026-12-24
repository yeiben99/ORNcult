#pragma once
#include "journal.h"

namespace ranked {
namespace j=extras::journal;
using radar::cyan;
using radar::ink;
using radar::sub;
using radar::edge;
using radar::deep;
using radar::hot;
using radar::lime;
using radar::amber;
using j::caption;
using j::fill;
using j::key;
inline constexpr U colors[]={cyan,amber,lime,hot};
inline std::string number(U n,int digits=2) {
    char text[24];
    snprintf(text,sizeof text,"%0*u",digits,n);
    return text;
}
inline void titlePanel(bool compact){
    using radar::box;
    int p=prefs::chosen;
    bool modes=extras::titleRow()==extras::Modes;
    constexpr U accents[]={0xa6c8ff,lime,cyan,hot};
    U accent=modes?amber:accents[p];
    auto label=[](int x,int y,int w,int h,lang::S s,U color,bool center=false){
        lang::paint(lang::get(s),x,y,w,h,[=](int i,int j){radar::panel[j][i]=color;},center,0,true);
    };
    box(0,0,576,800,deep);
    box(24,105,6,26,accent);
    label(44,104,385,29,modes?"EXTRA MODES":"GAME START",accent);
    label(23,151,534,42,modes?"ONE CREDIT":prefs::profiles[p],ink);
    for(int i=0;i<4;i++)box(24+i*133,214,124,5,modes?colors[i]:i==p?accent:edge);
    if(!modes)label(446,104,104,29,number(p+1)+" / 04",accent);
    if(!compact || modes)radar::diskPicture(modes?200:224,modes?24:34,[&](int i,int k,U c,int){
        int y=k-(modes?93:84);
        if(unsigned(y)<72)box(32+i*2,(modes?242:230)+y*2,2,2,c);
    });
    if(modes){
        for(int i=0;i<4;i++){
            int y=407+i*72;
            box(24,y,528,62,j::rail);
            box(24,y,4,62,colors[i]);
            label(50,y+18,60,24,number(i+1),colors[i]);
            label(115,y+16,423,28,names[i],ink);
        }
        label(18,732,540,24,"LOCAL TOP 10",accent,true);
        return;
    }
    bool aid=p!=prefs::Original, more=p>=prefs::Enhanced, relax=p==prefs::Relaxed;
    int step=compact?46:32, height=compact?36:28;
    int y=735-step*11;
    auto row=[&](const char *name,const char *value,bool button=false){
        box(24,y,528,1,edge);
        int top=y+(step-height)/2;
        label(30,top,313,height,name,0xc0d9e7);
        if(button){
            radar::keycap(433,top,113,height,value);
            y+=step;
            return;
        }
        auto s=lang::get(value);
        int w=std::min(190,(lang::units(s)*height+6)/12);
        label(546-w,top,w,height,value,!strcmp(value,"OFF")?sub:accent);
        y+=step;
    };
    row("HUD",more?"HUD OUT EX":aid?"HUD OUT":"HUD IN");
    row("RADAR",more?"WAVES":aid?"BASES":"OFF");
    row("BASE ARROWS",more?"ALL":aid?"FOCUS":"OFF");
    row("ZONE OVERLAY",prefs::zoneLevels[prefs::presetOverlay(prefs::chosen)]);
    row("ENTRY WARNINGS",more?"ON":"OFF");
    row("POWER-UPS",more?"GUIDED":"OFF");
    row("HITBOX VIEW",relax?"FILLED":"OFF");
    row("FOCUS MOVE",more?(extras::pad?"LB":"SHIFT"):"OFF",more);
    row("REWIND",aid?(extras::pad?"LT":"R"):"OFF",aid);
    row("INFINITE LIVES",relax?"ON":"OFF");
    row("ALL WEAPONS",relax?"ON":"OFF");
    box(24,742,528,38,j::rail);
    label(32,761-height/2,512,height,"<   "+lang::tr("CHANGE PRESET")+"   >",accent,true);
}
inline void raw(int x,int y,int w,int h,lang::S s,U color,bool center=false){
    lang::paint(s,x,y,w,h,[=](int i,int k){j::surface[k][i]=color;},center,0,true);
}
inline void prompt(int x,const char *button,const char *label,int width){
    key(x,660,button,98);
    caption(x+110,667,width,22,label,ink);
}
inline void menu(){
    int c=cursor;
    for(int i=0;i<4;i++){
        int y=130+126*i;
        fill(46,y,475,110,i==c?0x173b4a:deep);
        fill(46,y,5,110,i==c?colors[i]:edge);
        raw(73,y+21,50,24,number(i+1),i==c?colors[i]:sub);
        caption(131,y+15,367,32,names[i],i==c?ink:sub);
        if(i==Routes)caption(131,y+63,356,22,"LOCAL TOP 10",i==c?colors[i]:sub);
        else raw(131,y+63,356,22,paths[i],i==c?colors[i]:sub);
    }
    fill(551,128,1,495,edge);
    int sector[]={224,200,160,258};
    int blocks[]={34,24,26,41};
    int crop[]={90,86,79,56};
    j::still(sector[c],blocks[c],647,129,2,crop[c],78);
    caption(588,314,626,36,c==Routes?"LOCAL TOP 10":"ONE CREDIT",colors[c]);
    fill(588,367,626,1,edge);
    const char *details[]={"NORMAL  /  3 SHIPS","NO CONTINUES","NO ASSISTS OR CHEATS","NO REWIND"};
    const char *boards[]={"ONE TABLE PER ROUTE","HIGHEST SCORE FIRST","TIES GO TO THE LATER STAGE","ALL = ROUTE CLEARED"};
    for(int i=0;i<4;++i){
        fill(589,400+i*47,7,7,colors[c]);
        caption(612,391+i*47,596,24,c==Routes?boards[i]:details[i],ink);
    }
    if(c!=Routes && !best[c].empty())
        caption(589,591,617,24,lang::tr("BEST")+"   "+number(best[c].front().score,8),colors[c]);
}
inline void nameEntry(){
    caption(120,126,1040,24,names[table],colors[table]);
    caption(120,172,600,36,"PILOT NAME",ink);
    raw(930,179,210,24,number(U(pilot.size()))+" / 10",sub,true);
    for(int i=0;i<10;i++){
        int x=120+104*i;
        fill(x,230,94,66,deep);
        fill(x,294,94,3,i==int(pilot.size())?colors[table]:edge);
        if(i<int(pilot.size()))raw(x,243,94,38,lang::S(pilot).substr(i,1),ink,true);
    }
    for(int i=0;i<40;i++){
        int x=120+i%10*104,y=330+i/10*65;
        bool selected=i==keyIndex;
        fill(x,y,94,54,selected?colors[table]:j::rail);
        raw(x+4,y+14,86,26,i==39?"START":i==38?"DEL":keys.substr(i,1),
            selected?deep:i>=38?hot:ink,true);
    }
    caption(56,603,1168,24,notice?notice:"TYPE OR USE THE ON-SCREEN KEYBOARD",notice?amber:sub,true);
}
inline void scores(){
    for(int i=0;i<Routes;i++){
        int x=60+i*388;
        fill(x,121,380,54,i==table?j::rail:deep);
        fill(x,172,380,3,i==table?colors[i]:edge);
        caption(x+6,133,368,28,names[i],i==table?colors[i]:sub,true);
    }
    raw(119,193,118,22,"#",sub);
    caption(278,193,330,22,"PILOT NAME",sub);
    caption(672,193,226,22,"SCORE",sub,true);
    caption(960,193,198,22,"STAGE",sub,true);
    for(int i=0;i<rows;i++){
        int y=228+i*36;
        bool mine=i==slot;
        U color=mine?hot:i==0?colors[table]:ink;
        fill(60,y,1156,33,mine?0x453921:i%2?j::plate:deep);
        if(mine)fill(60,y,5,33,hot);
        raw(120,y+4,90,24,number(i+1),mine?hot:sub);
        if(i>=int(best[table].size())){
            raw(278,y+4,320,24,"---",edge);
            continue;
        }
        const auto &e=best[table][i];
        raw(278,y+4,320,24,e.pilot,color);
        raw(672,y+4,226,24,number(e.score,8),color,true);
        raw(960,y+4,198,24,e.stage==all?"ALL":number(e.stage),e.stage==all?lime:color,true);
    }
    if(notice)caption(60,604,1156,24,notice,amber,true);
    else if(submitted) {
        auto label=cleared?"ALL":lang::tr("GAME OVER")+"   "+lang::tr("STAGE")+" "+number(reached);
        raw(60,604,1156,24,label+"     /     "+pilot+"     /     "+number(points,8),hot,true);
    }else caption(60,604,1156,24,"ALL = ROUTE CLEARED",sub,true);
}
inline void pauseView(){
    caption(60,157,1160,36,names[table],colors[table],true);
    raw(60,227,1160,30,pilot+"     /     "+lang::tr("STAGE")+" "+number(reached)+"     /     "+number(rl(0x7052)*10,8),ink,true);
    bool confirm=screen==Quit;
    caption(64,306,1152,28,confirm?"QUIT WITHOUT SAVING?":"ONE CREDIT",confirm?amber:sub,true);
    for(int i:{0,1}){
        bool selected=i==int(quitting);
        int y=383+i*90;
        fill(350,y,580,72,selected?j::rail:deep);
        fill(350,y,5,72,selected?colors[table]:edge);
        caption(360,y+20,560,32,confirm?(i?"YES":"NO"):(i?"QUIT RUN":"RESUME"),selected?ink:sub,true);
    }
}
inline void paint(){
    fill(0,0,1280,720,0x040a11);
    fill(18,16,1244,688,edge);
    fill(20,18,1240,684,j::plate);
    fill(46,45,6,28,cyan);
    caption(70,40,728,38,screen==Scores?"RANKINGS":screen==Pause||screen==Quit?"PAUSED":"EXTRA MODES",ink);
    raw(882,48,348,24,"THUNDER FORCE II  /  X68000",sub,true);
    fill(44,103,1192,1,edge);
    fill(44,651,1192,1,edge);
    bool pad=extras::pad;
    if(screen==Name){
        nameEntry();
        prompt(46,pad?"A":"SPACE","SELECT",202);
        prompt(376,pad?"X":"BKSP","DELETE",196);
        prompt(702,pad?"START":"ENTER","GAME START",188);
    }else if(screen==Scores){
        scores();
        prompt(46,pad?"LB/RB":"Q/E","CHANGE TAB",440);
    }else{
        if(screen==Choose)menu();else pauseView();
        prompt(46,pad?"A":"ENTER","SELECT",422);
    }
    prompt(1000,pad?"B":"ESC","BACK",130);
}
} // namespace ranked
