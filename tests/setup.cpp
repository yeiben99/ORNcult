// Run from the isolated runner only. Render the same owner-drawn controls as the launcher.
#include "../src/launcher.cpp"
#include <cassert>
void capture(const std::string &name,int w) {
    int h=w*height/width;
    RECT bounds{0,0,w,h};
    AdjustWindowRect(&bounds,GetWindowLongW(window,GWL_STYLE),FALSE);
    SetWindowPos(window,nullptr,0,0,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOACTIVATE|SWP_NOZORDER);
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    auto &b=info.bmiHeader;
    b.biSize=sizeof b;b.biWidth=w;b.biHeight=-h;b.biPlanes=1;b.biBitCount=32;
    void *pixels=nullptr;
    auto image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    assert(image && pixels);
    auto old=SelectObject(dc,image);
    scene(dc);
    for(auto &key:buttons) {
        if(!(GetWindowLong(key.handle,GWL_STYLE)&WS_VISIBLE))continue;
        face(dc,key,box(key.x,key.y,key.w,key.h),0);
    }
    GdiFlush();
    BITMAPFILEHEADER f{};
    f.bfType=0x4d42;
    f.bfOffBits=sizeof f+sizeof b;
    f.bfSize=f.bfOffBits+w*h*4;
    std::ofstream out(name+".bmp",std::ios::binary);
    out.write((char*)&f,sizeof f);out.write((char*)&b,sizeof b);out.write((char*)pixels,w*h*4);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);
}
int wmain(int argc,wchar_t **argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    assert(setup(GetModuleHandle(nullptr)));
    assert(std::filesystem::exists("launcher-test-only"));
    assert(argc==3 && !installed && !offline::ready() && !cart.region);
    assert(!IsWindowEnabled(item(Start).handle));
    capture("first-run",1024);
    using S=originals::Selection;
    assert(media.add({argv[1],L"launcher-test-only"})==S::Invalid);
    assert(media.add({argv[1],argv[1]})==S::Duplicate);
    assert(!media.complete() && !installDisks());
    importDisks({argv[1],argv[2]});
    assert(media.complete() && IsWindowEnabled(item(Start).handle));
    capture("verified",1024);
    assert(installDisks() && originals::installed() && hasArt);
    assert(saveLanguage(2));
    std::ofstream("rankings.txt")<<"100 PILOT";
    assert(offline::start());
    assert(WaitForSingleObject(offline::child,600000)==WAIT_OBJECT_0);
    assert(offline::finish() && offline::ready());
    assert(offline::work.empty());
    assert(!std::filesystem::exists("megadrive.ini"));
    std::string first;
    assert(std::getline(std::ifstream("rankings.txt"),first) && first=="100 PILOT");
    assert(std::getline(std::ifstream("settings.ini"),first) && first=="language=es");
    refresh();
    capture("installed",1024);
    DestroyWindow(window);
    puts("Offline installation completed");
    return 0;
}
