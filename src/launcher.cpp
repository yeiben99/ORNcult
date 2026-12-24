#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include "md.h"
using U = uint32_t;
using B = uint8_t;
#include "lang.h"
#include "launcher_disks.h"

namespace {
using Str = std::wstring;
enum Id { Start=101, Browse, Forget, Intro, Folder, Language, Disk1, Disk2 };
constexpr int width=1024, height=820;
constexpr COLORREF ink=RGB(11,14,21), paper=RGB(237,242,250), muted=RGB(175,186,202),
                   steel=RGB(108,132,165), ready=RGB(124,225,172), blue=RGB(137,201,255);
HWND window;
md::Cartridge cart;
bool missing, intro=true, installed=false;
originals::Selection media;
double scale=1;
int ox,oy;
struct Button {
    Id id;
    int x,y,w,h;
    HWND handle=nullptr;
    bool hover=false;
};
Button buttons[]={{Start,318,704,388,66},{Browse,722,532,259,50},{Forget,722,585,259,31},
                  {Intro,36,632,952,50},{Folder,25,708,252,58},{Language,747,708,252,58},
                  {Disk1,120,435,312,44},{Disk2,592,435,312,44}};
Button &item(Id id) { return buttons[id-Start]; }
Str wide(lang::S s) {
    Str result(MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0),0);
    MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),result.data(),int(result.size()));
    return result;
}
Str t(lang::S s) { return wide(lang::get(s)); }
#include "../launcher/offline.h"
constexpr auto setupError="Setup failed. Check free space, folder permissions and build.log.";
constexpr auto saveError="Could not save your settings. Check the game folder permissions.";
constexpr auto gameError="Keep Launcher.exe, ThunderForceII.exe and disks.bin in the same folder.";
constexpr auto invalidRom="Select an uncompressed Thunder Force II ROM for Mega Drive or Genesis (Japan, USA or Europe).";
void error(const char *msg) {
    MessageBoxW(window,t(msg).c_str(),L"Thunder Force II",MB_ICONWARNING | MB_OK);
}
int px(int n) {return int(std::lround(n*scale));}
RECT box(int x,int y,int w,int h) {return {ox+px(x),oy+px(y),ox+px(x+w),oy+px(y+h)};}
void fill(HDC dc,RECT r,COLORREF color) {
    SetDCBrushColor(dc,color);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void label(HDC dc,RECT r,const Str &s,int size,COLORREF color,int weight=400,
           UINT align=DT_LEFT,int language=-1) {
    if(s.empty()) return;
    if(language<0) language=lang::index;
    auto family=language==1?L"Yu Gothic UI":language==6?L"Microsoft YaHei UI":
                language==7?L"Microsoft JhengHei UI":language==8?L"Malgun Gothic":L"Segoe UI";
    int h=std::max(11,px(size));
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    for (;;) {
        auto font=CreateFontW(-h,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,family);
        auto prev=SelectObject(dc,font);
        SIZE extent{};
        GetTextExtentPoint32W(dc,s.data(),int(s.size()),&extent);
        bool draw=extent.cx<=r.right-r.left || h<=std::max(11,px(size*4/5));
        if(draw)
            DrawTextW(dc,s.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
        SelectObject(dc,prev);
        DeleteObject(font);
        if(draw)break;
        --h;
    }
}
// The same palette and RLE pages used by the X68000 title and fourth intro scene.
// Read only the player's local disk. No separate image pack is needed.
struct Page {
    U data[256][256]{};
    bool read(int sector,int blocks) {
        std::ifstream in("disks.bin",std::ios::binary);
        std::vector<B> bytes(blocks*1024);
        if(!in.seekg(sector*1024) || !in.read((char*)bytes.data(),bytes.size())) return false;
        int n=0;
        for(size_t i=512;i+1<bytes.size() && n<65536;i+=2){
            int k=2*bytes[i],word=256*bytes[k]+bytes[k+1];
            auto channel=[&](int bit){return (((word>>bit)&31)*2+(word&1))*255/63;};
            U c=(channel(6)<<16)|(channel(11)<<8)|channel(1);
            for(int j=0;j<=bytes[i+1] && n<65536;j++,n++)data[n>>8][n&255]=c;
        }
        return n==65536;
    }
};
constexpr int artH=410;
U art[artH][width];
bool hasArt;
U mix(U a,U b,int n){
    U c=0;
    for(int k:{0,8,16})c|=((((a>>k)&255)*(256-n)+((b>>k)&255)*n)>>8)<<k;
    return c;
}
#include "setup_art.h"
void composeArt(){
    static Page title,ship;
    hasArt=installed && title.read(1200,12)&&ship.read(224,34);
    U seed=1988;
    for(int y=0;y<artH;y++)for(int x=0;x<width;x++){
        auto &c=art[y][x];
        seed=seed*1664525u+1013904223u;
        int light=std::max(0,200-std::abs(y-194)-std::abs(x-600)/6);
        c=mix(0x02040e,0x0c244e,light);
        if((seed>>23)==0)c=(seed&1)?0x6996d3:0x42618d;
        if(hasArt){
            int u=(x-128)*4/7+39,v=(y-26)*4/7+44;
            if(x>=128 && y>=26 && u<=219 && v<=230 && title.data[v][u])c=title.data[v][u];
            if(x>=548 && x<928 && y<380){
                U pixel=ship.data[y*256/380][(x-548)*256/380];
                if(pixel!=0x040404)c=pixel; // palette entry 32 is the starfield's black
            }
        }
        c=mix(c,0x0b0e15,std::clamp(hasArt?(y-362)*256/17:(y-350)*256/59,0,256));
    }
    if(!hasArt)setupArt::empty();
}
constexpr const wchar_t *diskNames[]={
    L"Thunder Force II (1988)(Technosoft)(Disk 1 of 2).dim",
    L"Thunder Force II (1988)(Technosoft)(Disk 2 of 2).dim"
};
void scene(HDC dc) {
    RECT area; GetClientRect(window,&area);
    fill(dc,area,ink);
    BITMAPINFO info{};
    auto &b=info.bmiHeader;
    b.biSize=sizeof b;b.biWidth=width;b.biHeight=-artH;b.biPlanes=1;b.biBitCount=32;
    StretchDIBits(dc,ox,oy,px(width),px(artH),0,0,width,artH,art,&info,DIB_RGB_COLORS,SRCCOPY);
    if(!installed){
        auto prompt=media.complete()?"Both disks verified. Ready to install.":
                    !media.images[0].empty()?"Choose or drop disk 2 (.dim)":
                    !media.images[1].empty()?"Choose or drop disk 1 (.dim)":
                    "Choose or drop both original X68000 disks (.dim)";
        label(dc,box(30,108,964,46),t(prompt),26,media.complete()?ready:paper,600,DT_CENTER);
    }
    for(int i:{0,1}){
        int center=276+472*i;
        if(!installed)
            label(dc,box(center-234,480,468,26),diskNames[i],17,muted,500,DT_CENTER);
        bool verified=!media.images[i].empty();
        if(!hasArt)setupArt::decals(dc,center,i);
        auto state=installed?"Installed":verified?"Verified":"Required";
        auto caption=t(i?"Disk 2":"Disk 1")+L"   ·   "+t(state);
        label(dc,box(center-213,installed?425:396,426,37),caption,22,installed||verified?ready:i?RGB(255,154,134):blue,600,DT_CENTER);
    }
    if(offline::child)
        label(dc,box(35,464,954,32),t("Please wait. First setup runs offline and can take a few minutes."),19,blue,500,DT_CENTER);
    fill(dc,box(44,508,936,2),RGB(60,74,95));
    bool loaded=cart.region;
    // The cartridge is optional. Only the game has a soundtrack selector.
    label(dc,box(44,519,434,43),t("Mega Drive soundtrack"),23,paper,700);
    label(dc,box(469,523,218,36),t(loaded?"Unlocked":"Optional"),20,loaded?ready:blue,600,DT_RIGHT);
    if(loaded) {
        label(dc,box(45,560,646,30),t("Select it in the game under Pause → Audio → Soundtrack."),20,muted);
        label(dc,box(45,590,646,27),cart.source.filename().wstring(),17,steel);
    } else {
        label(dc,box(45,565,646,37),t(missing?"Saved ROM not found. Select it again to unlock the soundtrack.":
              "Add your Thunder Force II ROM to unlock this soundtrack in the game."),20,missing?RGB(255,171,153):muted);
    }
    fill(dc,box(44,624,936,2),RGB(60,74,95));
    fill(dc,box(44,688,936,2),RGB(60,74,95));
    label(dc,box(44,779,936,28),L"ORNcult   ·   yeiben99",18,blue,600,DT_CENTER);
}
void face(HDC dc,Button &key,RECT r,UINT state) {
    wchar_t text[512]{};
    GetWindowTextW(key.handle,text,std::size(text));
    bool down=state&ODS_SELECTED, hot=key.hover || (state&ODS_FOCUS && !(state&ODS_NOFOCUSRECT));
    bool main=key.id==Start, disabled=!IsWindowEnabled(key.handle);
    bool disk=key.id==Disk1 || key.id==Disk2;
    if(disabled)hot=down=false;
    fill(dc,r,ink);
    auto color=disabled?RGB(141,157,179):hot?RGB(255,255,255):paper;
    if(key.id==Intro){
        int l=r.left+px(10), y=(r.top+r.bottom)/2;
        int a=px(12);
        fill(dc,{l,y-a,l+2*a,y+a},hot?paper:steel);
        fill(dc,{l+2,y-a+2,l+2*a-2,y+a-2},intro?RGB(36,85,155):ink);
        if(intro){
            auto pen=CreatePen(PS_SOLID,std::max(2,px(3)),paper);
            auto old=SelectObject(dc,pen);
            MoveToEx(dc,l+px(5),y,nullptr);LineTo(dc,l+px(10),y+px(5));LineTo(dc,l+px(19),y-px(6));
            SelectObject(dc,old);DeleteObject(pen);
        }
        label(dc,{l+px(39),r.top,r.right-px(205),r.bottom},text,21,color,500);
        label(dc,{r.right-px(202),r.top,r.right-px(9),r.bottom},t("16 seconds"),19,muted,400,DT_RIGHT);
    } else {
        {
            int w=r.right-r.left,h=r.bottom-r.top,corner=std::max(4,px(8));
            for(int i=0;i<h;i++){
                int edge=std::min(i,h-i-1);
                int trim=std::max(0,corner-edge);
                int border=std::max(1,px(2));
                RECT row{r.left+trim,r.top+i,r.left+w-trim,r.top+i+1};
                auto rim=disk?(key.id==Disk1?blue:RGB(255,154,134)):main?RGB(107,174,248):steel;
                fill(dc,row,disabled?RGB(53,68,88):hot?paper:rim);
                if(edge<border) continue;
                row.left+=border; row.right-=border;
                U top=main?RGB(51,112,191):RGB(45,61,83), bottom=main?RGB(23,57,120):RGB(17,24,38);
                U tint=down?RGB(23,44,77):mix(top,bottom,256*i/h);
                fill(dc,row,disabled?RGB(24,33,48):hot?mix(tint,RGB(110,157,221),38):tint);
            }
        }
        if(down)OffsetRect(&r,0,1);
        label(dc,r,text,main?27:key.id==Forget?16:21,key.id==Forget&&!hot?muted:color,
              main||disk?700:400,DT_CENTER);
    }
    if(state&ODS_FOCUS && !(state&ODS_NOFOCUSRECT)){
        InflateRect(&r,-px(6),-px(5)); DrawFocusRect(dc,&r);
    }
}
void layout() {
    RECT r;GetClientRect(window,&r);
    scale=std::min(double(r.right)/width,double(r.bottom)/height);
    ox=(r.right-px(width))/2;oy=(r.bottom-px(height))/2;
    for(auto &key:buttons){
        RECT q=box(key.x,key.y,key.w,key.h);
        MoveWindow(key.handle,q.left,q.top,q.right-q.left,q.bottom-q.top,TRUE);
    }
    InvalidateRect(window,nullptr,FALSE);
}
void refresh(){
    auto name=[](Id id,Str s){SetWindowTextW(item(id).handle,s.c_str());};
    name(Start,t(installed && offline::ready()?"Play":"Install and play"));
    EnableWindow(item(Start).handle,installed || media.complete());
    for(auto id:{Disk1,Disk2}){
        bool selected=!media.images[id-Disk1].empty();
        name(id,t(selected?"Change disk…":id==Disk1?"Choose disk 1…":"Choose disk 2…"));
        ShowWindow(item(id).handle,installed?SW_HIDE:SW_SHOWNOACTIVATE);
    }
    name(Browse,t(cart.region?"Change ROM…":"Add ROM…"));
    name(Forget,t("Unlink ROM"));
    name(Intro,t("Original X68000 disk intro"));
    name(Folder,t("Open folder"));
    name(Language,wide(lang::catalogs[lang::index].title)+L"   ▾");
    ShowWindow(item(Forget).handle,cart.region||missing?SW_SHOWNOACTIVATE:SW_HIDE);
    RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void focusNext(){
    SetFocus(item(installed||media.complete()?Start:media.images[0].empty()?Disk1:Disk2).handle);
}
bool saveLanguage(int choice){
    std::ifstream in("settings.ini");
    if(!in && GetFileAttributesW(L"settings.ini")!=INVALID_FILE_ATTRIBUTES)return false;
    std::vector<std::string> lines;
    for(std::string s;std::getline(in,s);)
        if(!s.starts_with("language="))lines.push_back(s);
    if(in.bad())return false;
    in.close();
    std::ofstream out("launcher-settings.tmp");
    out<<"language="<<lang::catalogs[choice].code<<'\n';
    for(auto &s:lines)out<<s<<'\n';
    out.close();
    return out && MoveFileExW(L"launcher-settings.tmp",L"settings.ini",MOVEFILE_REPLACE_EXISTING);
}
void languages(){
    HMENU menu=CreatePopupMenu();
    for(int i=0;i<lang::count;i++)
        AppendMenuW(menu,MF_STRING|(i==lang::index?MF_CHECKED:0),i+1,wide(lang::catalogs[i].title).c_str());
    RECT r;GetWindowRect(item(Language).handle,&r);
    int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTALIGN|TPM_BOTTOMALIGN,
                              r.right,r.top,0,window,nullptr)-1;
    DestroyMenu(menu);
    if(choice<0 || choice==lang::index)return;
    if(!saveLanguage(choice))return error(saveError);
    lang::index=choice;
    refresh();
}
void linkRom(const std::filesystem::path &path) {
    md::Cartridge next;
    if(!path.empty() && !next.load(path))return error(invalidRom);
    // Linking a ROM grants access. A first import leaves the Sharp score active.
    next.enabled=next.region && cart.region && cart.enabled;
    if(!next.remember())return error(saveError);
    cart=std::move(next);
    missing=false;
    refresh();
    focusNext();
}
void choose() {
    wchar_t file[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof dialog;
    dialog.hwndOwner=window;
    dialog.lpstrTitle=L"Thunder Force II  ·  Mega Drive / Genesis";
    dialog.lpstrFilter=L"Mega Drive / Genesis ROM (*.md, *.bin, *.gen, *.smd)\0*.md;*.bin;*.gen;*.smd\0*.*\0*.*\0";
    dialog.lpstrFile=file;
    dialog.nMaxFile=std::size(file);
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_EXPLORER;
    if(GetOpenFileNameW(&dialog))linkRom(file);
}
constexpr auto invalidDisks="Select the original Thunder Force II X68000 disk images in DIM format.";
void diskError(){
    auto message=t(invalidDisks)+L"\n\n"+diskNames[0]+L"\n"+diskNames[1];
    MessageBoxW(window,message.c_str(),L"Thunder Force II",MB_ICONWARNING | MB_OK);
}
void importDisks(const std::vector<originals::Path> &paths){
    if(installed){
        MessageBoxW(window,t("Both disks are installed. You can play now.").c_str(),L"Thunder Force II",MB_ICONINFORMATION);
        return;
    }
    auto result=media.add(paths);
    if(result==originals::Selection::Invalid)return diskError();
    if(result==originals::Selection::Duplicate)return error("That disk is already selected. Add the other disk.");
    refresh();
    focusNext();
}
void chooseDisks(){
    wchar_t files[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof dialog;
    dialog.hwndOwner=window;
    dialog.lpstrTitle=L"Thunder Force II  ·  X68000";
    dialog.lpstrFilter=L"X68000 (*.dim)\0*.dim\0";
    dialog.lpstrFile=files;
    dialog.nMaxFile=std::size(files);
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_ALLOWMULTISELECT;
    if(!GetOpenFileNameW(&dialog))return;
    auto p=files+wcslen(files)+1;
    if(!*p)return importDisks({files});
    std::vector<originals::Path> paths;
    for(;*p;p+=wcslen(p)+1)paths.emplace_back(originals::Path(files)/p);
    importDisks(paths);
}
bool installDisks(){
    if(installed)return true;
    if(!media.complete())return false;
    if(!originals::installed() && !media.install()){
        error("Could not install the disks. Check folder permissions and free space.");
        return false;
    }
    installed=true;
    composeArt();
    refresh();
    return true;
}
void playGame() {
    STARTUPINFOW startup{sizeof startup};
    PROCESS_INFORMATION process{};
    auto exe=std::filesystem::absolute(L"ThunderForceII.exe");
    wchar_t fast[]=L"ThunderForceII.exe --fast-boot";
    if(!hasArt || !CreateProcessW(exe.c_str(),intro?nullptr:fast,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process))
        return error(gameError);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    DestroyWindow(window);
}
void launch(){
    if(offline::child || !installDisks())return;
    if(offline::ready())return playGame();
    if(!offline::start()){
        offline::cleanup();
        return error(setupError);
    }
    DragAcceptFiles(window,FALSE);
    for(auto &b:buttons)EnableWindow(b.handle,FALSE);
    SetWindowTextW(item(Start).handle,t("Building game…").c_str());
    InvalidateRect(window,nullptr,FALSE);
    SetTimer(window,1,200,nullptr);
}
WNDPROC normalButton;
LRESULT CALLBACK mouse(HWND h,UINT msg,WPARAM w,LPARAM l) {
    if(msg==WM_MOUSEMOVE || msg==WM_MOUSELEAVE){
        auto &key=item(Id(GetDlgCtrlID(h)));
        if(key.hover!=(msg==WM_MOUSEMOVE)){
            key.hover=msg==WM_MOUSEMOVE;
            if(key.hover){
                TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,h,0};
                TrackMouseEvent(&track);
            }
            InvalidateRect(h,nullptr,FALSE);
        }
    }
    if(msg==WM_SETCURSOR) {SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
    return CallWindowProcW(normalButton,h,msg,w,l);
}
void create(){
    lang::select("en");
    std::ifstream prefs("settings.ini");
    for(std::string s;std::getline(prefs,s);)
        if(s.starts_with("language="))lang::select(s.substr(9));
    if(!cart.configured()){
        std::ifstream file("megadrive.ini");
        std::string source;
        missing=std::getline(file,source) && !source.empty();
    }
    installed=originals::installed();
    composeArt();
    for(auto id:{Disk1,Disk2,Browse,Forget,Intro,Folder,Start,Language}) {
        auto &key=item(id);
        key.handle=CreateWindowExW(0,L"BUTTON",L"",WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
                                   0,0,0,0,window,(HMENU)(INT_PTR)key.id,nullptr,nullptr);
        normalButton=(WNDPROC)SetWindowLongPtrW(key.handle,GWLP_WNDPROC,(LONG_PTR)mouse);
    }
    DragAcceptFiles(window,TRUE);
    layout();
    refresh();
    focusNext();
}
bool overDisk(){
    if(installed)return false;
    POINT p;
    if(!GetCursorPos(&p) || !ScreenToClient(window,&p))return false;
    for(int x:{167,639}){
        auto r=box(x,170,218,218);
        if(PtInRect(&r,p))return true;
    }
    return false;
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    switch(msg) {
    case WM_CLOSE:
        if(offline::child)return 0;
        break;
    case WM_TIMER:
        if(offline::child && WaitForSingleObject(offline::child,0)==WAIT_OBJECT_0){
            KillTimer(h,1);
            bool success=offline::finish();
            DragAcceptFiles(h,TRUE);
            for(auto &b:buttons)EnableWindow(b.handle,TRUE);
            refresh();
            if(success)playGame(); else error(setupError);
        }
        return 0;
    case WM_SETCURSOR:
        if(LOWORD(l)==HTCLIENT && overDisk()){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
        break;
    case WM_LBUTTONUP:
        if(overDisk())chooseDisks();
        return 0;
    case WM_ERASEBKGND:return TRUE;
    case WM_PAINT:{
        PAINTSTRUCT ps;
        auto dc=BeginPaint(h,&ps);
        RECT r;GetClientRect(h,&r);
        auto buffer=CreateCompatibleDC(dc);
        auto bitmap=CreateCompatibleBitmap(dc,r.right,r.bottom);
        auto old=SelectObject(buffer,bitmap);
        scene(buffer);
        BitBlt(dc,0,0,r.right,r.bottom,buffer,0,0,SRCCOPY);
        SelectObject(buffer,old);DeleteObject(bitmap);DeleteDC(buffer);
        EndPaint(h,&ps);
        return 0;
    }
    case WM_GETMINMAXINFO:{
        auto limits=(MINMAXINFO*)l;
        limits->ptMinTrackSize={std::min(730,GetSystemMetrics(SM_CXSCREEN)),std::min(523,GetSystemMetrics(SM_CYSCREEN))};
        return 0;
    }
    case WM_DPICHANGED:{
        auto r=(RECT*)l;
        SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    case WM_SIZE:if(item(Start).handle && w!=SIZE_MINIMIZED)layout();return 0;
    case WM_DRAWITEM:{
        auto &d=*(DRAWITEMSTRUCT*)l;
        if(d.CtlType!=ODT_BUTTON || d.CtlID<Start || d.CtlID>Disk2)break;
        face(d.hDC,item(Id(d.CtlID)),d.rcItem,d.itemState);
        return TRUE;
    }
    case WM_DROPFILES:{
        auto drop=(HDROP)w;
        wchar_t file[32768]{};
        auto count=DragQueryFileW(drop,0xffffffff,nullptr,0);
        std::vector<originals::Path> files;
        if(count<=2)for(UINT i=0;i<count;++i)
            if(DragQueryFileW(drop,i,file,std::size(file)))files.emplace_back(file);
        DragFinish(drop);
        if(files.empty() || files.size()!=count)diskError();
        else if(count==2 || !_wcsicmp(files[0].extension().c_str(),L".dim"))importDisks(files);
        else linkRom(files[0]);
        return 0;
    }
    case WM_COMMAND:
        if(offline::child)return 0;
        if(HIWORD(w)!=BN_CLICKED)break;
        switch(LOWORD(w)){
        case Disk1:case Disk2:chooseDisks();break;
        case Browse:choose();break;
        case Forget:linkRom({});break;
        case Start:launch();break;
        case Language:languages();break;
        case Intro:intro=!intro;InvalidateRect(item(Intro).handle,nullptr,FALSE);break;
        case Folder:ShellExecuteW(h,L"open",std::filesystem::current_path().c_str(),nullptr,nullptr,SW_SHOW);break;
        case IDCANCEL:DestroyWindow(h);break;
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
bool setup(HINSTANCE instance) {
    wchar_t module[32768];
    GetModuleFileNameW(nullptr,module,std::size(module));
    std::filesystem::current_path(std::filesystem::path(module).parent_path());
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof wc;
    wc.lpszClassName=L"TF2Launcher";
    wc.lpfnWndProc=proc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    auto icon=[&](int w,int h){
        return (HICON)LoadImageW(instance,MAKEINTRESOURCEW(101),IMAGE_ICON,
                                 GetSystemMetrics(w),GetSystemMetrics(h),LR_SHARED);
    };
    wc.hIcon=icon(SM_CXICON,SM_CYICON);
    wc.hIconSm=icon(SM_CXSMICON,SM_CYSMICON);
    RegisterClassExW(&wc);
    POINT cursor{};GetCursorPos(&cursor);
    MONITORINFO m{sizeof m};
    GetMonitorInfoW(MonitorFromPoint(cursor,MONITOR_DEFAULTTONEAREST),&m);
    int sw=m.rcWork.right-m.rcWork.left, sh=m.rcWork.bottom-m.rcWork.top;
    double fit=std::min({(sw-32.)/width,(sh-72.)/height,std::max(GetDpiForSystem()/96.,sh*.77/height)});
    RECT r{0,0,int(width*fit),int(height*fit)};
    DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
    AdjustWindowRect(&r,style,FALSE);
    int w=r.right-r.left,h=r.bottom-r.top;
    window=CreateWindowW(wc.lpszClassName,L"ORNcult  ·  Thunder Force II  ·  X68000",style,
                         m.rcWork.left+(sw-w)/2,m.rcWork.top+(sh-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if(!window)return false;
    create();
    return true;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(!setup(instance))return 1;
    ShowWindow(window,show);
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN){
            SendMessageW(msg.hwnd==window?item(Start).handle:msg.hwnd,BM_CLICK,0,0);
            continue;
        }
        if(!IsDialogMessageW(window,&msg)){
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}
