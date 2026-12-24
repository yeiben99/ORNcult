#pragma once
#include "../build/setup/payload.h"

namespace offline {
namespace fs=std::filesystem;
inline HANDLE child=nullptr;
inline fs::path work;
inline bool ready(){
    std::ifstream in("installed.sha256");
    std::string expected;
    if(!(in>>expected) || expected!=revision) return false;
    for(auto name:{"ThunderForceII.exe","SDL2.dll","press.bgr","how-to-play.webp"}){
        std::ifstream file(name,std::ios::binary|std::ios::ate);
        if(!file || file.tellg()<=0 || file.tellg()>64*1024*1024 || !(in>>expected))return false;
        originals::Bytes data(size_t(file.tellg()));
        file.seekg(0);
        if(!file.read((char*)data.data(),data.size()) || originals::digest(data)!=expected)
            return false;
    }
    return true;
}
inline void cleanup(){
    std::error_code ec;
    if(!work.empty() && work.parent_path()==fs::current_path() &&
       work.filename().wstring().starts_with(L".orn-") && !fs::exists(work/"previous",ec) && !ec){
        fs::remove_all(work,ec);
    }
    work.clear();
}
inline bool start(){
    if(child)return false;
    unsigned long long id;
    if(BCryptGenRandom(nullptr,(PUCHAR)&id,sizeof id,BCRYPT_USE_SYSTEM_PREFERRED_RNG))return false;
    auto directory=fs::current_path()/(L".orn-"+std::to_wstring(id));
    std::error_code ec;
    if(!fs::create_directory(directory,ec))return false;
    work=directory;
    HMODULE self=GetModuleHandleW(nullptr);
    for(size_t i=0;i<std::size(names);++i){
        auto resource=FindResourceW(self,MAKEINTRESOURCEW(200+i),MAKEINTRESOURCEW(10));
        if(!resource)return false;
        auto data=LockResource(LoadResource(self,resource));
        auto size=SizeofResource(self,resource);
        if(!data || !size)return false;
        std::ofstream out(work/names[i],std::ios::binary);
        out.write((const char*)data,size);
        out.close();
        if(!out)return false;
    }
    STARTUPINFOW startup{sizeof startup};
    PROCESS_INFORMATION process{};
    auto exe=work/"python.exe";
    auto args=L"python.exe -I -B -X utf8 install.py "+wide(revision);
    if(!CreateProcessW(exe.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,
                       nullptr,work.c_str(),&startup,&process))return false;
    CloseHandle(process.hThread);
    child=process.hProcess;
    return true;
}
inline bool finish(){
    DWORD code=1;
    GetExitCodeProcess(child,&code);
    CloseHandle(child);
    child=nullptr;
    cleanup();
    return code==0 && ready();
}
} // namespace offline
