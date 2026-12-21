#include "gpg/Bdf.h"
#include "../src/moho/WldTerrainRes.h"
#include "../src/moho/HeightMap.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "worldinfo_fixture.h"

namespace worldinfo {
using namespace Moho;
struct World {
    HeightMap grid{64,64};
    STIMap map{grid};
    CWldTerrainRes env{map};
    explicit World(File& file) { Check(env.ReadInfo(file)); }
    void PrintState() {
        Print(env.SunDirection());Print(env.SunColor());Print(env.ShadowColor());Print(env.ParameterC4());
        Print(env.ParametersA());Print(env.ParametersB());
        Print(U(map.HasWater()));Print(map.WaterElevation());
        for (float v:map.WaterParameters()) Print(v);
        for (unsigned k=0;k<6;++k) Print(env.WaterMovement(k));
        Print(env.WaterColor());Print(env.WaterScales());Print(env.WaterLighting());
        Print(env.WaterDepth());Print(env.WaterWhiteCap());Print(env.WaterWaves());
        for (unsigned k=0;k<3;++k) Print(U(env.Flag(k)));
        Print(env.PointCloudPos());Print(env.PointCloudScale());Print(env.Parameter1D0());
        Print(env.WindDirection());
    }
    void Set(const Block& a,const Block& b,Vector4 sun,Vector4 shadow,Vector3 dir,bool enable) {
        env.SetSunDirection(dir);
        env.SetParametersA(a);
        env.SetParametersB(b);
        env.SetSunColor(sun);
        env.SetShadowColor(shadow);
        env.SetWaterEnabled(enable);
        env.SetWaterElevation(b[6]);
        for (U i=0;i<3;++i) env.SetWaterLevel(i,b[4+i]);
    }
    void Playable(Rect2i r) { env.SetPlayableArea(r);Print(env.PlayableArea()); }
    void Test(Vector3 p) { Print(U(env.InPlayableArea(p))); }
};
void RejectIncomplete() {
    Reader input;
    HeightMap grid(8,8);
    STIMap map(grid);
    CWldTerrainRes env(map);
    File file(input);
    Check(!env.ReadInfo(file));
    std::int64_t ticks=0;
    U bytes=0;
    for (auto size:{504u,512u}) {
        Bytes raw(size);
        Put(raw,0,size==504?17:18);
        input.Pack(raw,{});
        Check(!file.Load("info",ticks,bytes) && !env.ReadInfo(file));
        file.Unload();
    }
}
} // namespace worldinfo
int main(int argc,char** argv) {
    worldinfo::RejectIncomplete();
    return worldinfo::Run<worldinfo::World>(argc,argv);
}
