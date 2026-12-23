#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>
namespace applicationconsole {
using U=std::uint32_t;
inline U trial;
struct Name { const char* name;U setup,release; };
constexpr Name names[]{
    {"FindUnit",0x1094bb0,0x10c0ed0},
    {"timestamp",0x1094be0,0x10c0ee0},
    {"SC_CreateEntityDialog",0x1094c10,0x10c0ef0},
    {"SC_StartMemoryLog",0x1094ca0,0x10c0f20},
    {"SC_StopMemoryLog",0x1094cd0,0x10c0f30},
    {"SC_LuaDebugger",0x1094c40,0x10c0f00}
};
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"app console %u line %d\n",trial,line);std::abort(); }
}
inline bool Session() { return trial%7!=0; }
inline bool Units() { return (trial/7)%5!=0; }
inline U Selection() { return trial%4; }
constexpr const char* ids[]{"A101","SomeVeryLongBlueprintName023","b0002"};
constexpr const char* titles[]{"U.E.F. Flyer","Armored AIR Fighter Mk II","cybran heavy armored bomber"};
constexpr const char* traces[]{"test","isolated test memory"};
inline void Describe(const char* name,const char* help) { std::printf(" %s[%s]",name,help); }
inline void Print(const char* text) { std::printf(" [%s]",text); }
inline void Edit(U index,const char* title) { std::printf(" edit%u=%s",index,title); }
inline bool Open(const char* path,const char* mode) {
    Check(!std::strcmp(mode,"wb"));
    std::printf(" open[%s]",path);
    return trial%11!=0;
}
inline std::int64_t Rate() { return 12345670000ll+trial; }
inline void Write(const void* bytes,std::size_t size) {
    Check(size==8);
    std::int64_t value;
    std::memcpy(&value,bytes,8);
    std::printf(" clock%lld",static_cast<long long>(value));
}
inline bool UserState() { std::printf(" state"); return trial%3!=1; }
inline void ShowWindowEvent() { std::printf(" window"); }
inline void Close() { std::printf(" close"); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    T target;
    for (const auto& c:names) target.DescribeCommand(c.name);
    std::putchar('\n');
    static const std::vector<std::string> terms[]{
        {},{"ArMoReD"},{"a","BOMBER"},{"FlyeR"},{"ARMORED","AIR"},{"u.e.f."},{"I","I"},
        {"99"},{"Mark","description"},{"SomeVeryLongBlueprintName023"},{""},{"armored","heavy","cyb"},
        {"ARMORED AIR FIGHTER"},{"mK","fiGhtER"},{"CYBRAN HEAVY ARMORED BOMBER"}
    };
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        target.Begin();
        target.Dispatch(names[0].name,terms[trial%15]);
        target.Dispatch(names[1].name,{});
        target.Dispatch(names[2].name,{});
        target.Dispatch(names[3].name,{});
        target.Dispatch(names[3].name,{"one","two"});
        target.Dispatch(names[3].name,{traces[trial%2]});
        if (trial%11) target.Dispatch(names[4].name,{});
        target.Dispatch(names[5].name,{});
        if (trial%2) target.Dispatch(names[5].name,{"unused"});
        std::putchar('\n');
    }
    return 0;
}
} // namespace applicationconsole
