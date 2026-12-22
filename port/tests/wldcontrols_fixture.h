#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace wldcontrols {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* names[]={"WLD_IncreaseSimRate","WLD_ResetSimRate","WLD_DecreaseSimRate",
                                "WLD_SingleStep","WLD_RequestPause","WLD_GameSpeed",
                                "SkipUIChecks","WLD_RestartBeat","WLD_AdvanceBeat"};
constexpr const char* translate="LOC=function(x) return 'ui '..x end";
struct Case {
    U i;
    U Index() const { return (i/3)%9; }
    int Speed() const { return int((i*7)%25)-12; }
    bool Driver() const { return i%11!=1; }
    bool World() const { return i%13!=5; }
    bool Replay() const { return i&2; }
    bool Restricted() const { return i&4; }
    int Focus() const { return i%7==0?-1:int(i&1); }
    bool Active() const { return Focus()>=0 && i%9!=3; }
    std::string Command() const {
        const char* options[]={""," 1 2"," 5"," -27.5"," 9.95"," -9.99"," 4e1"," hello"," 10",
                               " 11"," 0"," -10"," -20"," 3e-2"," 1.23e-1"," +3"," 2147483648"," 00043"};
        return std::string(names[Index()])+(Index()==5 ? options[(i/27)%18] : i%3==0?" arg":"");
    }
};
inline void View(float value,bool enabled) { std::printf("B%g/%u ",value,unsigned(enabled)); }
inline void Rate(int n) { std::printf("S%d ",n); }
inline void Packet(const char* data,U n) {
    std::putchar('P');
    for (U i=0;i<n;++i) std::printf("%02x",static_cast<unsigned char>(data[i]));
    std::putchar(' ');
}
inline void Text(const char* s) { std::printf("[%s]",s); }
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Host host;
    for (auto* name:names) host.Describe(name);
    std::putchar('\n');
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        host.Test(Case{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace wldcontrols
