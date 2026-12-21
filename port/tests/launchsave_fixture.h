#pragma once
#include "savefile_fixture.h"
#include <process.h>

namespace launchsave {
using namespace savefile;
inline int Focus(U i) { return i%9==0 ? -2:int(saveheader::Focus(i)); }
inline std::string Player(U i) {
    return std::string(saveheader::Name(i,Focus(i)<0 ? 0:U(Focus(i))).c_str());
}
inline std::string Mods(U i) {
    if (!saveheader::HasOriginal(i)) return {};
    switch (i%4) {
    case 0: return {};
    case 1: return "\2";                          // serialized nil
    case 2: return std::string("\4\1enabled\0\3\1\5",13);
    default: return std::string("\1sample\0",8);
    }
}
inline const char* VerifyMods(U i) {
    if (Mods(i).empty()) return "assert(__active_mods=='old')";
    if (i%4==1) return "assert(__active_mods==nil)";
    if (i%4==2) return "assert(__active_mods.enabled==true)";
    return "assert(__active_mods=='sample')";
}
inline void Output(U i,const std::string& session,const std::string& client,
                   const std::string& scenario,const std::string& tail) {
    Check(session==saveheader::Name(i,21) && client==Player(i) &&
          scenario==saveheader::Name(i,22) && tail==saveheader::Name(i,35));
    std::printf("%u %u %d ",i,saveheader::Count(i),Focus(i));
    for (auto* s:{&session,&client,&scenario,&tail}) {
        for (unsigned char c:*s) std::printf("%02x",c);
        std::printf(".");
    }
    std::puts("");
}
template<class Driver> int Run(U n,const char* stem) {
    Driver driver;
    auto path=stem+std::to_string(_getpid())+".tmp";
    for (U i=0,step=0;step<n;++i) {
        if (!saveheader::Count(i)) continue; // x86 assumes a valid focus
        anires::sequence=i;
        driver.Write(path,i);
        driver.Load(path,i);
        Check(!std::remove(path.c_str()));
        ++step;
    }
    return 0;
}
} // namespace launchsave
