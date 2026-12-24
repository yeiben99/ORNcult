#pragma once
#include <webp/decode.h>

namespace extras::journal {
inline void controlScreen(){
    static constexpr B keyboard[]={
#embed "../art/controls/keyboard.webp"
    }, xbox[]={
#embed "../art/controls/xbox.webp"
    }, playstation[]={
#embed "../art/controls/ps.webp"
    }, pro[]={
#embed "../art/controls/switch.webp"
    }, position[]={
#embed "../art/controls/switch-position.webp"
    };
    struct Diagram {const B* bytes;size_t size;const char* title;};
    static constexpr Diagram diagrams[]={
        {keyboard,sizeof keyboard,"KEYBOARD"},{xbox,sizeof xbox,"XBOX"},
        {playstation,sizeof playstation,"PLAYSTATION"},{pro,sizeof pro,"SWITCH PRO  /  LABELS"},
        {position,sizeof position,"SWITCH PRO  /  POSITION"}
    };
    static_assert(std::size(diagrams)==controls::Count);
    constexpr int w=1192,h=464;
    int index=controls::diagram();
    static int loaded=-1;
    static std::vector<U> pixels(w*h);
    auto &art=diagrams[index];
    if(loaded!=index){
        int width=0,height=0;
        if(!WebPGetInfo(art.bytes,art.size,&width,&height) || width!=w || height!=h ||
           !WebPDecodeBGRAInto(art.bytes,art.size,(B*)pixels.data(),w*h*4,4*w))
            stop("controls art");
        loaded=index;
    }
    for(int y=0;y<h;++y)std::copy_n(pixels.data()+y*w,w,surface[110+y]+44);
    auto title=[](int x,int y,int end,const char* s,U c=ink,int size=23){
        caption(44+x,110+y-size/2,end-x,size,s,c);
    };
    caption(501,113,278,26,art.title,cyan,true);
    if(!index){
        title(207,56,329,"ASSISTS");title(388,56,484,"HITBOXES");
        title(543,56,708,"CHANGE HUD");title(783,56,1068,"FULLSCREEN");
        title(76,116,209,"QUIT / BACK");title(59,168,209,"MAP ZOOM");
        title(76,222,210,"NEXT BASE");title(76,277,224,"FOCUS MOVE");title(59,329,218,"FIRE");
        title(1038,118,1190,"REWIND");title(1055,175,1190,"VOLUME");title(1038,226,1190,"PAUSE");
        title(1055,273,1190,"CONFIRM");title(1055,325,1190,"MOVE");
        title(335,403,460,"WEAPON");title(537,403,708,"FULL AUTO");title(776,403,985,"MAP");
        title(168,444,384,"CHANGE TAB");
        key(464,535,"1-4",80);
        title(511,444,741,"LOCK BASE");
        key(817,535,"R",54);
        title(839,444,1185,"HOLD UP TO 10 S",sub,20);
    }else{
        bool ps=index==controls::PlayStation,sw=index>=controls::Switch;
        auto call=[&](bool right,int y,const char* main,const char* note){
            int x=right?1011:66,end=right?1190:231;
            title(x,y-11,end,main,ink,23);
            title(x,y+14,end,note,sub,19);
        };
        call(false,44,"REWIND","HOLD UP TO 10 S");call(false,104,"FOCUS MOVE","HOLD FOR HALF SPEED");
        call(false,165,"MAP","TOP VIEW");
        call(false,251,ps?"D-PAD":"LEFT STICK","STEER AND NAVIGATE");
        call(false,352,ps?"LEFT STICK":"D-PAD","STEER AND NAVIGATE");
        call(true,44,"MAP ZOOM","SIDE VIEW");call(true,104,"NEXT BASE","TOP VIEW");
        call(true,165,"PAUSE",ps?"OPTIONS BUTTON":sw?"OPEN PAUSE MENU":"MENU BUTTON");
        constexpr const char* actions[]={"CHANGE HUD","SWITCH WEAPON","FULL AUTO","FIRE"};
        constexpr const char* notes[]={"IN, OUT OR OUT EX","BACK IN MENUS","CONFIRM IN MENUS","SHOT SETTING"};
        constexpr int top[]={225,286,347,411};
        for(int i=0;i<4;i++){int j=index==controls::Switch?3-i:i;call(true,top[i],actions[j],notes[j]);}
    }
    fill(44,580,1192,61,rail);
    fill(44,580,4,61,hot);
    caption(64,599,250,24,"FOCUS MOVE",hot);
    caption(322,599,430,24,"HOLD FOR HALF SPEED",ink);
    lang::paint(lang::tr("ENHANCED")+" / "+lang::tr("RELAXED"),764,599,452,24,
                [](int x,int y){surface[y][x]=cyan;},true,0,true);
    key(46,660,pad?"D-PAD":"UP/DOWN",106);
    caption(166,667,224,22,"DEVICE",ink);
    key(408,660,pad?"LB/RB":"Q/E",96);
    caption(520,667,232,22,"CHANGE TAB",ink);
    key(1000,660,pad?"B":"ESC",98);
    caption(1110,667,118,22,"BACK",ink);
}
} // namespace extras::journal
