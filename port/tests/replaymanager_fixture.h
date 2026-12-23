#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>

namespace replaymanager {
using U=std::uint32_t;
inline U i,calls;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"replay manager %u:%d\n",i,line);std::abort(); }
}
inline const char* Account() { return "12345678901234567"; }
inline const char* Profile() { return i%7?"Guest":"Case insensitive profile"; }
inline bool SignedIn() { return i%5>1; }
inline const char* Name() {
    const char* names[]{"Example","An earlier match that ran late","A.B","slot_2","Two Words","s"};
    return names[(i/5)%6];
}
inline const char* Extension() { return i%3?"SC2Replay":"SC2ReplayDLC"; }
inline constexpr const char* root="Synthetic\\replays\\";
inline constexpr const char* error="test copy failure";
inline std::string Local(const char* group,const char* key) {
    return std::string(group)+"/"+key;
}
inline bool Stat(const char* path) {
    std::printf(" stat[%s]",path);
    return (i>>(calls++%3))&1;
}
inline int Remove(U op,const wchar_t* path,U flags) {
    Check(op==3 && flags==0x454 && !path[std::wcslen(path)+1]);
    std::printf(" remove[%ls]",path);
    return i%3;
}
inline bool Duplicate(const wchar_t* from,const wchar_t* to,bool fail) {
    Check(!fail);
    std::printf(" copy[%ls][%ls]",from,to);
    return i%4!=1;
}
inline bool Read(const char* path) {
    std::printf(" read[%s]",path);
    return i%7>1;
}
inline void Dialog(const char* text,const char* a,const char* b,bool first,bool second) {
    std::printf(" dialog[%s][%s][%s]%d%d",text,a?a:"-",b?b:"-",first,second);
}
inline void Hidden() { std::printf(" hide"); }
inline void Closed() { std::printf(" close"); }
inline void Refresh() { std::printf(" refresh"); }
inline void Launch() { std::printf(" launch"); }
inline void Warning(const char* text) { std::printf(" log[%s]",text); }
inline constexpr auto script=R"(
result=''
function LOC(t)
    if t=='<LOC Engine0031>Local' then return 'observer' end
    result=result..'<'..t..'>'
    if t=='<LOC Engine0030>LastGame' then return 'Last Game' end
    return 'L('..t..')'
end
function import(path)
    assert(path=='/lua/ui/file_validation.lua')
    return {GetFilenameValidationMessage=function(s)
        result=result..'?'..s
        return s=='invalid' and 'filename disallowed' or ''
    end}
end
)";
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    Probe test;
    for (i=0;i<trials;++i) {
        calls=0;
        std::printf("%u",i);
        test.Begin();
        test.Delete(Name());
        test.Reply(i%4==0?0:1);
        test.Save("invalid");
        test.Save(Name());
        test.Reply((i>>3)&1);
        test.Load(Name());
        test.Delete(Name());
        test.Reply((i>>4)&1);
        test.Finished(i%3!=0);
        test.Reply(0);
        test.Dump();
    }
    return 0;
}
} // namespace replaymanager
