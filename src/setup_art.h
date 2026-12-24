// Included beside the launcher canvas. The first run has no game data.
// Draw two 5.25-inch sleeves with an index hole, hub and head window.
namespace setupArt {
inline void rect(int x,int y,int w,int h,U c){
    for(int j=y;j<y+h;j++)std::fill_n(&art[j][x],w,c);
}
inline void circle(int x,int y,int r,U c){
    for(int j=-r;j<=r;j++){
        int dx=int(std::sqrt(r*r-j*j));
        rect(x-dx,y+j,2*dx+1,1,c);
    }
}
inline void disk(int center,int top,int id) {
    int x=center-109,y=top;
    U accent=id?0xff654b:0x58dcff;
    U stripe=id?0xc62832:0x165cca;
    rect(x+4,y+5,218,216,0x030912);
    rect(x+2,y,214,218,0x667589);
    rect(x,y+2,218,214,0x576577);
    for(int j=2;j<216;j++){
        U c=mix(0x303a49,0x111823,j);
        rect(x+2,y+j,214,1,c);
        if(j%4==0)rect(x+5,y+j,208,1,mix(c,0x06080e,34));
    }
    rect(x+7,y+6,204,2,0x121823);
    rect(x+7,y+208,204,2,0x0d121f);
    rect(x+8,y+9,2,197,0x192331);
    rect(x+207,y+9,2,197,0x121825);
    rect(x+207,y+47,12,16,0x101a2d);
    rect(x+207,y+62,11,2,0x798795);
    // Label stock and alternating colour bands.
    rect(x+17,y+14,175,53,0x111622);
    rect(x+16,y+12,175,52,0xe3ebed);
    rect(x+16,y+53,175,11,stripe);
    rect(x+16,y+53,175,3,accent);
    for(int j=0;j<41;j++){
        rect(x+137-j/3,y+12+j,54+j/3,1,stripe);
        rect(x+129-j/3,y+12+j,5,1,accent);
    }
    for(int i=0;i<8;i++)rect(x+22+i*12,y+58,8,2,0xe7f5ff);
    // Platter, reinforcement ring, spindle and small timing aperture.
    int a=x+109,b=y+109;
    circle(a,b,35,0x424e60);circle(a,b-1,34,0x0b111c);
    circle(a,b,31,0x212531);circle(a,b,26,0x555f70);
    circle(a,b,24,0x222c39);circle(a,b,20,0x090f1a);
    circle(a,b,18,0x142444);
    circle(a+44,b-16,6,0x545e6d);circle(a+44,b-17,6,0x070b13);
    for(int i=0;i<3;i++){
        circle(a,y+162,13-i,i==0?0x495567:i==1?0x0a0e17:0x191a24);
        rect(a-13+i,y+162,27-2*i,32,i==0?0x495567:i==1?0x0a0e17:0x191a24);
        circle(a,y+194,13-i,i==0?0x495567:i==1?0x0a0e17:0x191a24);
    }
    for(int j=-9;j<=9;j++)
        rect(a+j,y+160,1,38,mix(0x14121b,0x534659,120-j*11));
    for(int i=0;i<3;i++)rect(x+21,y+187+i*5,25-i*4,2,0x485367);
    for(int j=0;j<11;j++) rect(x+185-j/2,y+183+j,1+j,1,0x8495a9);
    rect(x+184,y+194,3,6,0x8495a9);
}
inline void wordmark(){
    // Slanted block lettering with a reflected steel face and a red numeral.
    constexpr int letters[][7]={
        {31,31,4,4,4,4,4}, {17,17,17,31,17,17,17}, {17,17,17,17,17,17,31},
        {17,25,25,21,19,19,17}, {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31},
        {30,17,17,30,20,18,17}, {31,16,16,30,16,16,16}, {14,17,17,17,17,17,14},
        {15,16,16,16,16,16,15}
    };
    constexpr int order[]={0,1,2,3,4,5,6,7,8,6,9,5};
    for(int layer=0;layer<=1;layer++)for(int j=0;j<63;j++){
        int x=144+(62-j)/4,y=29+j+(layer?0:6);
        U c=j<21?mix(0xffffff,0x7cc9ff,12*j):j<32?mix(0x7cc9ff,0xe9ffff,(j-21)*23):
            j<51?mix(0x055fc6,0x54dfff,(j-32)*13):mix(0x54dfff,0xf0fffe,(j-51)*22);
        if(!layer)c=0x102f67;
        for(int i=0;i<12;i++){
            if(i==7)x+=17;
            int bits=letters[order[i]][j/9];
            for(int k=0;k<5;k++)if(bits&(16>>k))rect(x+9*k,y,11,1,c);
            x+=54;
        }
        for(int k=0;k<2;k++){
            bool cap=j<7||j>=56;
            rect(x+7+26*k+(cap?0:5),y,cap?25:15,1,!layer?0x6f142f:
                j<32?mix(0xffdb94,0xff4733,8*j):mix(0xe62842,0xff9886,8*(j-32)));
        }
    }
    for(int x:{90,934}){
        for(int j=-10;j<=10;j++){
            rect(x,60+j,1,1,mix(0xffffff,0x11336c,24*abs(j)));
            rect(x+j,60,1,1,mix(0xffffff,0x11336c,24*abs(j)));
        }
    }
}
inline void empty(){
    wordmark();
    disk(276,170,0);
    disk(748,170,1);
}
inline void decals(HDC dc,int center,int i){
    int x=center-109;
    label(dc,box(x+22,184,106,23),L"TF  II",21,RGB(12,29,55),900,DT_LEFT,0);
    label(dc,box(x+22,205,96,15),L"X68000",13,RGB(49,62,81),700,DT_LEFT,0);
    label(dc,box(x+137,181,52,41),i?L"02":L"01",30,RGB(255,255,255),800,DT_CENTER,0);
}
} // namespace setupArt
