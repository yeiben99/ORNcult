#pragma once
#include <bcrypt.h>
#include <array>
namespace originals {
using Bytes = std::vector<uint8_t>;
using Path = std::filesystem::path;
constexpr int size=77*16*1024, fontSize=0x38000;
constexpr const char *dimHash[]={
    "4987bcfd96a5c2dfe44b877cef7383cd66ce78da8349d64bc45e39ddb769cba7",
    "24eb5ea065862c23dde3a0a0f89709e34c19b5508c92661728f069bc8c699d8b"};
constexpr const char *rawHash[]={
    "a5f7a494a7ae6eab1aa133187b07e926932e0fd16fc63557319a11559acd60b3",
    "e3ff5c08b4a193ac4d80cda5ea6fdb57f76384427de16c1bf92fa8cf3c06e822"};
constexpr auto cgHash="548a62fb10e0fdf14f251e87a91435ee33c121e6b57cacc99771e5d932abf070";
constexpr uint8_t fallback[]={
#embed "../i18n/jis.bin"
};
static_assert(sizeof fallback==fontSize);
inline std::string digest(Bytes &bytes) {
    BCRYPT_ALG_HANDLE alg=nullptr;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0))return {};
    uint8_t sum[32];
    auto status=BCryptHash(alg,nullptr,0,bytes.data(),ULONG(bytes.size()),sum,sizeof sum);
    BCryptCloseAlgorithmProvider(alg,0);
    if(status)return {};
    constexpr char hex[]="0123456789abcdef";
    std::string result;
    for(auto byte:sum){result+=hex[byte>>4];result+=hex[byte&15];}
    return result;
}
inline bool installed(const Path &path="disks.bin"){
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()!=size*2+fontSize)return false;
    in.seekg(0);
    Bytes bytes(size);
    for(auto hash:rawHash)
        if(!in.read((char*)bytes.data(),size) || digest(bytes)!=hash)return false;
    bytes.resize(fontSize);
    if(!in.read((char*)bytes.data(),fontSize))return false;
    return digest(bytes)==cgHash || !memcmp(bytes.data(),fallback,fontSize);
}
struct Selection {
    std::array<Bytes,2> images;
    Path source[2];
    bool complete()const{return !images[0].empty() && !images[1].empty();}
    enum Result { Accepted, Duplicate, Invalid };
    Result add(const std::vector<Path> &paths){
        if(paths.empty() || paths.size()>2)return Invalid;
        Selection batch;
        for(auto &path:paths){
            std::ifstream file(path,std::ios::binary|std::ios::ate);
            if(!file || file.tellg()!=size+256)return Invalid;
            Bytes bytes(size+256);
            if(!file.seekg(0) || !file.read((char*)bytes.data(),bytes.size()))return Invalid;
            auto hash=digest(bytes);
            int i=hash==dimHash[0]?0:hash==dimHash[1]?1:-1;
            if(i<0)return Invalid;
            if(!batch.images[i].empty() || (paths.size()==1 && source[i]==path))return Duplicate;
            batch.source[i]=path;
            batch.images[i].assign(bytes.begin()+256,bytes.end());
        }
        for(int i:{0,1})if(!batch.images[i].empty()){
            source[i]=batch.source[i];
            images[i].swap(batch.images[i]);
        }
        return Accepted;
    }
    bool install()const{
        if(!complete())return false;
        Bytes font(fontSize);
        for(const auto &dir:{source[0].parent_path(),source[1].parent_path(),Path(".")}){
            std::ifstream in(dir/"CGROM.DAT",std::ios::binary);
            if(in.read((char*)font.data(),fontSize) && digest(font)==cgHash)break;
            std::copy_n(fallback,fontSize,font.begin());
        }
        wchar_t temp[MAX_PATH]{};
        if(!GetTempFileNameW(L".",L"tf2",0,temp))return false;
        std::ofstream out(Path(temp),std::ios::binary);
        for(auto &image:images)out.write((const char*)image.data(),image.size());
        out.write((const char*)font.data(),fontSize);
        out.close();
        if(out && installed(temp) &&
           MoveFileExW(temp,L"disks.bin",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(temp);
        return false;
    }
};
} // namespace originals
