#pragma once
#include "float_fixture.h"

namespace worldbounds {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class World> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random random{0xa96880};
    for (U i=0;i<n;++i) {
        int w=1<<(random.Next()%7),h=1<<(random.Next()%7);
        if (w==1 && h==1) h=2;
        World world(w,h);
        auto& grid=world.grid;
        for (int j=0;j<grid.Width()*grid.Height();++j) grid.Data()[j]=std::uint16_t(random.Next());
        grid.UpdateRanges({0,0,w,h});
        world.Bounds();
        for (int lod=0;lod<=grid.LevelCount();++lod) {
            world.Tile(0,0,lod);
            world.Tile(-1,-1,lod);
            world.Tile(int(random.Next()%(w+4))-2,int(random.Next()%(h+4))-2,lod);
            world.Tile(w+3,h+1,lod);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace worldbounds
