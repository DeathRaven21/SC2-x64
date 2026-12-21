#pragma once
#include "mapplacement_fixture.h"

namespace unitterrain {
using namespace placement;
inline constexpr char init[]=R"(
actor={}
result=''
function actor:OnLayerChange(now,old) result=result..'L'..now..'/'..old..';' end
local seen={}
function actor:OnTerrainTypeChange(now,old)
    assert(self==actor and old~=now)
    assert(not seen[now.TypeCode] or seen[now.TypeCode]==now)
    assert(not seen[old.TypeCode] or seen[old.TypeCode]==old)
    seen[now.TypeCode],seen[old.TypeCode]=now,old
    result=result..'T'..now.TypeCode..'/'..old.TypeCode..';'
end
)";
inline constexpr char script[]="TerrainTypes={{TypeCode=0},{TypeCode=1},{TypeCode=2},{TypeCode=3}}";
inline void Number(U n) { std::printf("%x,",n); }
struct Changes {
    U layer,old,count,mask,terrain;
    bool agent,alt;
    Vector3 from,to;
    explicit Changes(U i) {
        U s=i+0x79c720;
        auto r=[&](){s^=s<<13;s^=s>>17;s^=s<<5;return s;};
        static constexpr U layers[]{0,1,2,4,8,16};
        layer=layers[r()%6];old=i%4 ? layers[r()%6]:layer;
        count=r()%4;mask=r();terrain=r()%4;agent=i%2;alt=r()%2;
        auto f=[&](){ return float(int(r()%80)-8)*.25f; };
        from={f(),f(),f()};to={f(),f(),f()};
    }
};
template<class Engine> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):2048;
    Engine e;
    for (U i=0;i<n;++i) {
        Changes v(i);
        e.Apply(v);
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitterrain
