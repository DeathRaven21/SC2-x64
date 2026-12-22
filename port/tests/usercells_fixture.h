#pragma once
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <cstdlib>

namespace usercells {
using U=std::uint32_t;
constexpr int width=128,height=96;
struct Site {
    U i;
    U Count() const { return i%7==0 ? 113 : i%11; }
    U SizeX() const { return (i/3)%8; }
    U SizeZ() const { return (i/7)%7; }
    U ObstacleX() const { return 1+i%6; }
    U ObstacleZ() const { return 1+i%4; }
    int X() const { return i%31==23 ? -1 : i%31==25 ? 127 : i%31==29 ? 0 : 49; }
    int Z() const { return i%43==13 ? -3 : i%43==9 ? 90 : 51; }
    float PosX(U j) const { return 48.5f+float(int((j*23+i)%31)-15)*.5f; }
    float PosZ(U j) const { return 50.25f+float(int((j*19+i)%17)-8)*.5f; }
    bool Mobile(U j) const { return ((i+j)%5)==3; }
    bool Built(U j) const { return ((i+j)%4)==2; }
    U Flags(U j) const { return ((i+j)%3) ? 8u : 16u; }
    U Mask(U j) const { return i%7 && (i+j)%6==4 ? 0x200 : 0x100; }
    bool Pending(U j) const { return (i+j)%9==1; }
};
template<class World> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    World world;
    for (U i=0;i<count;++i) {
        Site s{i};
        for (U j=0;j<s.Count();++j) world.Add(s,j);
        for (int dx:{0,-3,2,width-int(s.SizeX())-s.X(),width-1-int(s.SizeX())-s.X(),32760,-32760})
            std::putchar(world.Clear(s,s.X()+dx,s.Z())?'1':'0');
        std::putchar('\n');
        for (U j=0;j<s.Count();++j) world.Remove(j);
    }
    return 0;
}
} // namespace usercells
