#pragma once
#include "float_fixture.h"

namespace recon {
using U=std::uint32_t;
using floats::Bits;
struct Point {float x,y,z;};
struct Rect {int x0,z0,x1,z1;};
inline void Show(U v) { std::printf(" %x",v); }
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"reconvisibility line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)
inline constexpr int width=28,height=20;
inline constexpr const char* categories[]{"NOTVISIBLETORECON","CANNOTBECLOAKED","CANNOTBESTEALTHED"};
inline constexpr U exclusions[]{0xaa,0x5a,0x3c};
struct Input {
    Point point,object;
    Rect box;
    U layers,army,mask,ordinal,intel,index;
    bool water,full;
    explicit Input(U n) : index(n) {
        floats::Random rand{0x67e7a0u+n};
        auto coord=[&](int m) { return .25f*float(int(rand.Next()%(4*m+32))-16); };
        point={coord(width),coord(6),coord(height)};
        object={coord(width),coord(3),coord(height)};
        if (n%11==0) point.y=2.5f;
        box={int(point.x),int(point.z),int(point.x)+int(rand.Next()%14)-1,int(point.z)+int(rand.Next()%9)-1};
        layers=1u<<(rand.Next()%5);
        army=rand.Next()%4;
        mask=n%7 ? rand.Next()%32:15;
        ordinal=rand.Next()%8;intel=rand.Next();
        water=bool(rand.Next()&1);full=bool(rand.Next()&1);
    }
    bool Allied(U from,U to) const { return (intel>>(12+3*from+to))&1; }
    bool Sensor(U i) const { return intel&(1u<<i); }
    signed char Value(U db,U j,U cell) const {
        U n=(intel+index*607u+db*27+j*11+cell*139);
        n^=n>>16;n*=0x45d9f3bu;n^=n>>15;
        return n%7==0?-1:n%4==0?1:0;
    }
};
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):8192;
    for (U mode=0;mode<8;++mode) {
        T world(mode);
        for (U i=mode;i<count;i+=8) {
            std::printf("%u",i);
            world.Step(Input(i));
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace recon