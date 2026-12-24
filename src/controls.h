#pragma once
#include <SDL2/SDL.h>
#include "lang.h"

namespace controls {
enum Device { Keyboard, Xbox, PlayStation, Switch, SwitchPosition, Count };
inline Device current=Keyboard;
inline int preview=-1;
inline Device identify(SDL_GameControllerType type) {
    switch(type){
    case SDL_CONTROLLER_TYPE_PS3: case SDL_CONTROLLER_TYPE_PS4: case SDL_CONTROLLER_TYPE_PS5:
        return PlayStation;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return SDL_GetHintBoolean(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS,SDL_TRUE)?Switch:SwitchPosition;
    default: return Xbox;
    }
}
inline int diagram(){return preview<0?int(current):preview;}
inline void cycle(int d){preview=(diagram()+Count+d)%Count;}
inline lang::S legend(lang::S name){
    bool ps=current==PlayStation, sw=current>=Switch;
    if(name=="LB/RB")return ps?"L1/R1":sw?"L/R":name;
    if(name=="LB")return ps?"L1":sw?"L":name;
    if(name=="RB")return ps?"R1":sw?"R":name;
    if(name=="LT")return ps?"L2":sw?"ZL":name;
    if(name=="RT")return ps?"R2":sw?"ZR":name;
    if(name=="VIEW")return ps?"CREATE":sw?"-":name;
    if(name=="START")return ps?"OPTIONS":sw?"+":"MENU";
    if(current==SwitchPosition) {
        if(name=="A")return "B";
        if(name=="B")return "A";
        if(name=="X")return "Y";
        if(name=="Y")return "X";
    }
    return name;
}
// One outlined key shape for the radar, pause menu, extras and score screens.
template<class Fill> void keycap(int x,int y,int w,int h,lang::S key,Fill fill) {
    constexpr U white=0xeaf6ff;
    fill(x,y,w,h,0x557992);
    fill(x+1,y+1,w-2,h-3,0x14293a);
    if(current==PlayStation && (key=="A" || key=="B" || key=="X" || key=="Y")) {
        int r=(h-10)/2;
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i){
            int a=abs(i),b=abs(j),d=i*i+j*j;
            bool line=key=="A"?abs(a-b)<=1:key=="B"?d<=r*r && d>=(r-2)*(r-2):
                      key=="X"?std::max(a,b)>=r-1:j>=r-2 || abs(2*a-r-j)<=2;
            if(line)fill(x+w/2+i,y+(h-2)/2+j,1,1,key=="A"?0x9ccaff:key=="B"?0xff9898:key=="X"?0xffb7e5:0x84e7bf);
        }
        return;
    }
    auto s=legend(key);
    // TAB is the physical key. Its menu label means a page of settings.
    if(s=="D-PAD" || s=="UP/DOWN" || s=="ARROWS" || s=="SHIFT" || s=="SPACE")
        s=lang::get(s);
    int font=std::min(24,h-5);
    lang::paint(s,x+4,y+(h-font-2)/2,w-8,font,[&](int i,int j){fill(i,j,1,1,white);},true);
}
} // namespace controls
