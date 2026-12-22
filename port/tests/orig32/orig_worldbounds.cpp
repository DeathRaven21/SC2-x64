#include "height_map.h"
#include "../worldbounds_fixture.h"

namespace worldbounds {
struct Original {
    terrain32::Map grid;
    U map[0x1578/4]{P(&grid)},world[2]{0x139e654,P(map)};
    Original(int w,int h) : grid(w,h) {
        Call(0xa94b30,{P(map),1});
        Call(0xa94b40,{P(map),0,0,0,0,0,floats::Bits(800)});
        Check(Call(0xa94bd0,{P(world)})==P(&grid));
    }
    void Bounds() {
        gpg::AxisAlignedBox box;
        Check(Call(0xa96880,{0,P(world)},{P(&box)})==P(&box));
        floats::Print(box);
    }
    void Tile(int x,int z,int lod) {
        float limits[2]{};
        gpg::AxisAlignedBox box;
        Check(Call(0xa94c10,{0,0,P(world),0,P(limits)},{U(lod),U(x),U(z)})==P(limits));
        Check(Call(0xa94c60,{P(world),0,0,0,0,P(&box)},{U(lod),U(x),U(z)})==P(&box));
        floats::Print(limits);
        floats::Print(box);
    }
};
} // namespace worldbounds
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return worldbounds::Run<worldbounds::Original>(argc,argv);
}
