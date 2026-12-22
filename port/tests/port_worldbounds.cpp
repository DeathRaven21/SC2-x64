#include "WldTerrainRes.h"
#include "HeightMap.h"
#include "worldbounds_fixture.h"

namespace worldbounds {
struct Native {
    Moho::HeightMap grid;
    Moho::STIMap map{grid};
    Moho::CWldTerrainRes world{map};
    Native(int w,int h) : grid(w,h) {
        map.SetWater(true,800);
        Check(&world.Heights()==&grid);
    }
    void Bounds() { floats::Print(world.Bounds()); }
    void Tile(int x,int z,int lod) {
        floats::Print(world.HeightLimits(x,z,lod));
        floats::Print(world.TileBounds(x,z,lod));
    }
};
} // namespace worldbounds
int main(int argc,char** argv) { return worldbounds::Run<worldbounds::Native>(argc,argv); }
