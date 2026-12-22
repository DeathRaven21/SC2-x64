#pragma once
#include "customaiload_fixture.h"
namespace customaiplayer {
using namespace customaiowners;
inline constexpr char setup[]=R"lua(
function configure(i)
    local factions={{},{},{}}
    for k=1,3 do
        for n=1,(i+k)%7 do factions[k][n*2]=n end
        if i%3==0 then factions[k].extra=false end
    end
    palette={GameColors={FactionColors=factions}}
end
)lua";
struct Case {
    U i;
    U Count() const { return i%17; }
    U Id(U n) const { return 100+((i%4)?n:(n*7)%9)+(i%11==4?1:0); }
    U Color(U n) const { return (i%5)?n:(i+n)%11; }
    bool Skip(U n) const { return i%3==1 && !(n%4); }
    int Faction() const { return int((i/17)%5); }
    bool Available() const { return i%13!=7; }
    std::string Init() const { return "configure("+std::to_string(i)+")"; }
};
inline void Result(U i,U id,U count,U color,U reads) {
    std::printf("%u %u %u %u %u\n",i,id,count,color,reads);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) p.Test(Case{i});
    return 0;
}
} // namespace customaiplayer