#pragma once
#include "float_fixture.h"
namespace spatialhits {
using U=std::uint32_t;
struct Point { float x,y,z; };
struct Box { Point low,high; };
constexpr U count=44;
inline U Layer(U i) { return i<28 ? 0x100u : 0x100u<<((i-28)%4); }

template<class Driver> int Run(int argc,char** argv) {
    Driver game;
    U cases=argc>1 ? U(std::atoi(argv[1])) : 1024;
    floats::Random random{0x83e190};
    for (U i=0;i<cases;++i) {
        auto coord=[&] { return float(4+int(random.Next()%248))*.25f; };
        auto offset=[&] { return float(int(random.Next()%33)-16)*.25f; };
        auto flags=i%4==0 ? 0xf00u : (random.Next()&0xf00u);
        Point center{coord(),random.Value(),coord()},other{coord(),random.Value(),coord()};
        float radius=i%11==0 ? 0 : i%11==1 ? -1 : i%4==0 ? 80 : i%3 ? 3 : 9;
        for (U j=0;j<count;++j) {
            Point point{coord(),random.Value(),coord()};
            if (j<26) point={center.x+offset(),random.Value(),center.z+offset()};
            if (!j) point={center.x+radius,center.y,center.z};
            if (j==1) point={center.x,center.y+1000,center.z};
            float w=.25f+.25f*float(random.Next()%10);
            Box box{{point.x-w,point.y-w,point.z-w},{point.x+w,point.y+w,point.z+w}};
            game.Update(j,point,box);
        }
        std::printf("%u ",i);
        game.Query(center,other,radius,flags);
    }
    game.Insert();
    return 0;
}
} // namespace spatialhits
