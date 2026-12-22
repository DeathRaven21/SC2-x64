#pragma once
#include "savefile_fixture.h"
#include <process.h>

namespace savewrite {
using namespace savefile;
inline std::string destination,preview;
enum class Mode { Direct, Lua, FrontEnd };
inline Mode mode;
inline U calls,folders;
inline unsigned DirectoryResult(U i,U index) {
    if ((index==0 && i%17==2) || (index==1 && i%17==4)) return 5;
    return (i+index)%2 ? 183:0;
}
inline unsigned Directory(const std::wstring& path) {
    Check(folders<2);
    if (!folders) Check(path==L"savegames\\");
    else Check(!path.empty() && path.find(L"savegames")==std::wstring::npos);
    return DirectoryResult(anires::sequence,folders++);
}
inline bool Opens(U i) {
    if (mode!=Mode::Direct && (DirectoryResult(i,0)==5 || DirectoryResult(i,1)==5))
        return false;
    return i%23!=9;
}
inline bool Success(U i) { return i%8!=5; }
inline bool Locked(U i) { return i%8==6; }
inline bool Image(U i) { return i%4!=1; }
inline bool Callback(U i) { return mode==Mode::Direct ? i%3!=2 : mode==Mode::FrontEnd; }
inline std::string Error(U i) { return Success(i) ? "":"simulation save unsuccessful"; }
inline std::string Caption(U i) {
    switch (i%11) {
    case 0: return "test \xc3\xa9";
    case 1: return std::string(2100,'a');
    case 2: return std::string(2047,'z');
    case 3: return "";
    default: return std::string(saveheader::Name(i,3).c_str());
    }
}
inline std::string Script(U i) {
    const char* values[]{"nil","false","19","'replay'","{test=2}","{1,'red',false,{3,4}}"};
    return std::string("scenario=")+values[i%6]+
           " hits=0 done=function(ok,text) hits=hits+1 success=ok message=text end";
}
inline std::string LuaSave(U i) {
    return "local r=InternalSaveGame([["+destination+"]],[["+Caption(i)+"]],done) assert(r==nil)";
}
inline std::string VerifyScript(U i) {
    if (!Opens(i) || Callback(i)) return "assert(hits==0)";
    return std::string("assert(hits==1 and success==")+
           (Success(i) && !Locked(i) ? "true":"false")+" and message=='"+Error(i)+"')";
}
inline void Done(bool success,const std::string& message) {
    U i=anires::sequence;
    Check(Callback(i) && success==(Success(i) && !Locked(i)) && message==Error(i));
    ++calls;
}

inline void Write(const std::string& path,const char* value,std::size_t size) {
    auto* f=std::fopen(path.c_str(),"wb");
    Check(f && std::fwrite(value,1,size,f)==size && !std::fclose(f));
}
inline void Verify(U i,const std::string& previous) {
    Check(calls==unsigned(Callback(i) && Opens(i)));
    auto* f=std::fopen(previous.c_str(),"rb");
    Check(f);
    Check(folders==(mode==Mode::Direct ? 0u:DirectoryResult(i,0)==5 ? 1u:2u));
    std::printf("%u %u %u %u ",unsigned(mode),i,calls,folders);
    if (Opens(i) && Success(i) && !Locked(i)) {
        std::array<unsigned char,0x2028> prefix{};
        Check(std::fread(prefix.data(),1,prefix.size(),f)==prefix.size());
        if (mode==Mode::FrontEnd) {
            // The front-end uses the exact path as its caption. Verify and
            // remove its process-specific text before comparing raw bytes.
            std::wstring label(destination.begin(),destination.end());
            Check(!std::memcmp(prefix.data()+0x828,label.c_str(),(label.size()+1)*sizeof(wchar_t)));
            std::memset(prefix.data()+0x828,0,label.size()*sizeof(wchar_t));
        }
        // Sparse output still compares every byte of the padded preamble.
        for (U j=0;j<prefix.size();++j) if (prefix[j]) std::printf("%x=%02x ",j,prefix[j]);
        std::printf(":");
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    } else Check(std::fgetc(f)=='!' && std::fgetc(f)==EOF);
    std::puts("");
    Check(!std::fclose(f));
    Check(!std::fopen((destination+".NEW").c_str(),"rb"));
}
template<class Driver> int Run(U n,const char* stem) {
    Driver driver;
    auto path=stem+std::to_string(_getpid())+".tmp";
    auto bytes=path+".png";
    Write(bytes,"png\xff\0!",6);
    for (auto variant:{Mode::Direct,Mode::Lua,Mode::FrontEnd}) for (U i=0;i<n;++i) {
        mode=variant;
        folders=0;
        anires::sequence=i;
        calls=0;
        destination=Opens(i) ? path:path+"\\fail";
        preview=Image(i) ? bytes:bytes+".missing";
        Write(path,"!",1);
        auto* lock=Locked(i) ? std::fopen(path.c_str(),"rb"):nullptr;
        driver.Save(i);
        if (Locked(i)) Check(lock && !std::fclose(lock));
        Verify(i,path);
        Check(!std::remove(path.c_str()));
    }
    Check(!std::remove(bytes.c_str()));
    return 0;
}
} // namespace savewrite
