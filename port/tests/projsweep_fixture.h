#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace projsweep {
using U=std::uint32_t;
using Vec=gpg::Vector3;
using floats::Print;
using floats::Bits;
inline constexpr U n=14;
inline constexpr char script[]=R"(
shot={}
function shot:OnLayerChange(to,old) result=result..to..'/'..old end
function shot:OnEnterWater() result=result..'/'..'enter' end
function shot:OnExitWater() result=result..'/'..'exit' end
function shot:OnImpact(kind,entity) result=result..'/impact/'..kind end
function shot:OnLostTarget() result=result..'/lost' end
)";
template<class Map> void Landscape(Map& map) {
    for (int z=0;z<=32;++z) for (int x=0;x<=32;++x)
        map.Data()[33*z+x]=std::uint16_t(128+(x*47+z*61)%640);
    map.UpdateRanges({0,0,32,32});
}
struct Scene {
    Vec start,end,centers[n],other,prior;
    float radius[n],water,upper,lower;
    U target,flags,launcher;
    bool wet,surface,destroy,entity,projectiles,underwater;
    Scene(U i,floats::Random& rng) {
        auto f=[&] { return float(int(rng.Next()%2049)-1024)/1024; };
        auto pos=[&] { return Vec{16+f()*12,4+f()*9,16+f()*12}; };
        start=pos();end=pos();other=pos();prior=pos();
        water=4+f()*2;
        flags=rng.Next();
        wet=flags&1;surface=flags&2;destroy=flags&4;entity=flags&8;
        projectiles=flags&16;underwater=flags&32;
        upper=flags&64?4+f()*2:0;lower=flags&128?1+f():0;
        target=rng.Next()%(n+2);
        launcher=(flags&256)?0:1;
        switch (i%15) {
        case 0: end=start; break;
        case 1: end=start+Vec{.001f,.001f,-.002f};entity=true;break;
        case 2: end=start+Vec{.1f,0,0}; break;
        case 3: start.y=water+2;end.y=-3;wet=surface=destroy=true;underwater=false;break;
        case 4: start.y=water-2;end.y=8;wet=surface=underwater=true;break;
        case 5: end.y=water;wet=surface=true;break;
        case 6: start.y=end.y=-2;surface=wet=destroy=true;underwater=false;break;
        case 7: start.y=9;end.y=-1;surface=true;entity=destroy=false;break;
        case 8: target=n;other=prior=(start+end)*.5f;entity=true;break;
        case 9: target=n;entity=true;break;
        case 10: start={5,7,16};end={27,7,16};entity=true;break;
        case 11: end=start;target=n;other=prior=start;entity=true;break;
        case 12: end=start+Vec{0,-10,0};surface=true;break;
        default: break;
        }
        for (U j=0;j<n;++j) {
            float t=(j+1.f)/(n+1);
            centers[j]=start+(end-start)*t;
            if (i%15!=10) {
                if (j%3==1) centers[j]=pos();
                else if (j%3==2) centers[j]=centers[j]+Vec{f(),f(),f()};
            }
            radius[j]=i%15==10?.5f:.5f+.25f*f();
        }
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random rng{0x78bf30};
    for (U i=0;i<count;++i) {
        Scene s(i,rng);
        std::printf("%u ",i);
        d.Step(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace projsweep
