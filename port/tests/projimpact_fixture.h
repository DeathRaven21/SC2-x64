#pragma once
#include "float_fixture.h"
#include <string>

namespace projimpact {
using U=std::uint32_t;
using floats::Bits;
inline constexpr char setup[]=R"(
shot={}
a={tag="unit"} b={tag="projectile"} c={tag="prop"} d={tag="other"}
function begin(m)
    result=''
    if m==1 then shot.OnImpact=nil
    elseif m==2 then shot.OnImpact=false
    else shot.OnImpact=function(self,kind,other)
        result=(self==shot and 's ' or '? ')..kind..' '..(other and other.tag or 'nil')
    end end
end
)";
inline void Show(U n) { std::printf(" %08x",n); }
inline constexpr const char* names[]{"shot","a","b","c","d"};
inline constexpr char hitKey[]="RealTimeStats_LongLabelForUnit_Shots_Hit";
inline constexpr char missKey[]="RealTimeStats_LongLabelForUnit_Shots_Missed";
struct Sample {
    U which,flags,layer,target,kind,relation;
    float y;
    std::string script;
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver game;
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0x78cc90};
    for (U i=0;i<count;++i) {
        U flags=rng.Next();
        const float levels[]{-10001,-10000,-2,2.5f,3,3.00001f};
        Sample s{i%5,flags,1u<<(rng.Next()%6),rng.Next()%4,(i/5)%15,rng.Next()%4,
                 levels[rng.Next()%6],"begin("+std::to_string(rng.Next()%6)+")"};
        std::printf("%u",i);
        game.Step(s);
        std::puts("");
    }
    return 0;
}
} // namespace projimpact
