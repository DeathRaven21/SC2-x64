#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace simframeinput {
using U=std::uint32_t;
inline void Check(bool condition) { if (!condition) std::abort(); }
constexpr U armies=3;
inline constexpr const char* init=R"lua(
result=""
Sync={}
function ResetSyncTable() Sync={} end
function NoteFocusArmyChanged(current,previous)
    result=result..current.."/"..previous
end
)lua";
struct Sample {
    U i;
    int Old() const { return int((i/4)%4)-1; }
    int Focus() const { return int(i%4)-1; }
    int Viewer() const { return Old()!=-1 ? Old():int((i/16)%4)-1; }
    bool Human(U j) const { return ((i/7+3*j)%5)<2; }
    bool Out(U j) const { return ((i/3+j*7)%11)<3; }
    U Selection() const { return i%5; }
    bool Flag() const { return (i/13)&1; }
};
inline void Report(U changed,U focus,U viewer,U flag,U selected,const std::string& script) {
    std::printf("%u %d %d %u %u [%s]\n",changed,int(focus),int(viewer),flag,selected,script.c_str());
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    const U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Trial(Sample{i});
    return 0;
}
} // namespace simframeinput
