#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace saveloadfiles {
using U=std::uint32_t;
using Stamp=std::uint64_t;
using Index=std::map<std::string,std::vector<std::string>>;
inline U i;
inline Index rows;
inline constexpr const char* root="savegames\\";
inline void Check(bool pass,int line=__builtin_LINE()) {
    if (!pass) { std::fprintf(stderr,"save files %u:%d\n",i,line);std::abort(); }
}
inline const char* Account() { return "12345678901234567"; }
inline const char* Profile() { return i%19==3?Account():i%11?"Guest":"guest"; }
inline bool SignedIn() { return i%5>1; }
inline bool Campaign() { return i&1; }
inline bool DLC() { return i&2; }
inline const char* Suffix() {
    return Campaign()?"SC2SaveGame":DLC()?"SC2SkirmishSaveGameDLC":"SC2SkirmishSaveGame";
}
inline const char* Name() { return i%3?"An older campaign checkpoint":"Slot"; }
inline void Generate() {
    rows.clear();
    const char* owners[]{"Guest","Other",Account(),"GUEST"};
    const char* stems[]{"alpha","ALPHA","Beta","a.b.c","original save name","new save","A-2","x","f"};
    U seed=i*1234567891u;
    for (U k=0;k<i%30;++k) {
        seed=seed*1664525u+1013904223u;
        std::string ext=Suffix();
        switch ((seed>>16)%8) {
        case 0: ext="other";break;
        case 1: for (char& c:ext) if (c>='A' && c<='Z') c+=32;break;
        case 2: ext="";break;
        }
        std::string file=stems[(seed>>8)%9];
        if (!ext.empty()) file+="."+ext;
        rows[owners[(seed>>14)%4]].push_back(file);
    }
}
inline std::int64_t Now() { return 946800000+std::int64_t(i%10000)*325723; }
inline void Sample(Stamp& s,U& ms) { s=Stamp(Now())+1;ms=53; }
inline std::array<U,7> Local(Stamp) { return {1999+i%25,1+i%12,1+i%28,i%7,i%24,(i+1)%60,(i+5)%60}; }
inline bool Attributes(const std::string& path,Stamp& value) {
    std::printf(" stat[%s]",path.c_str());
    if (path=="date" && i%3==0) return false;
    U key=i*573u;
    for (unsigned char c:path) key=key*31u+c;
    value=i%7==0?21:i%13==0?0:(Stamp(key%5)<<32)|(key*0x39e172d1u);
    return true;
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Probe probe;
    for (i=0;i<n;++i) {
        Generate();
        probe.Begin();
        std::printf("%u",i);
        auto name=probe.Latest();
        auto primary=probe.Path(false);
        auto alternate=probe.Path(true);
        auto date=probe.Date();
        std::printf(" [%s][%s][%s][%s]\n",name.c_str(),primary.c_str(),alternate.c_str(),date.c_str());
    }
    return 0;
}
} // namespace saveloadfiles
