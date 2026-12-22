#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace framescript {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"framescript line %d\n",line); std::abort(); }
}
inline void Show(U n) { std::printf("%x ",n); }
inline void Wire(const std::string& bytes) {
    Show(U(bytes.size()));
    for (unsigned char c:bytes) std::printf("%02x",c);
    std::putchar(' ');
}
inline const char* init=R"(
resets=0
function ResetSyncTable()
    resets=resets+1
    local c=Sync.Cheaters or {}
    local s=Sync.__ArmyStats or {}
    result=table.concat({resets,Sync.Serial,tostring(Sync.PausedBy),tostring(Sync.TimeoutsRemaining),
       tostring(c.CheatsEnabled),tostring(c[1]),tostring(c[2]),tostring(c[3]),tostring(s.Tick)},'/')
    if failReset then error("frame reset") end
    Sync.Serial=-1
    Sync={}
end
)";
struct Sample {
    U i;
    int Paused() const { return int(i%4)-1; }
    U Tick() const { return i*19+5; }
    U Requests() const { return (i/3)%4; }
    U Discrepancies() const { return (i/5)%4; }
    U Count() const { return (i*7)%5; }
    U Number(U j) const { return i*31+j*3; }
    int Pauses(U j) const { return int((i*11+j)%7)-1; }
    std::string Message(U j) const { return std::string(Number(j)%43,char('a'+j)); }
    bool FailReset() const { return i%29==0; }
    std::string Script() const {
        return std::string(FailReset() ? "failReset=true " : "failReset=false ")+"result='unset' Sync={PausedBy=99,TimeoutsRemaining=88,Serial="+
            std::to_string(i)+",Nested={true,42,'sample'}}";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U mode=0;mode<2;++mode) {
        Driver d(mode!=0);
        for (U i=0;i<count;++i) {
            d.Trial(Sample{i});
            std::puts("");
        }
    }
    return 0;
}
} // namespace framescript
