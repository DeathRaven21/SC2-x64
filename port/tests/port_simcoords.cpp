#include "../src/moho/SimulationCoords.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "simcoords_fixture.h"
#include <algorithm>

namespace simcoords {
using namespace Moho;

void Test(const Input& s) {
    HeightMap h(s.w-1,s.h-1);
    std::copy(s.heights.begin(),s.heights.end(),h.Data());
    STIMap map(h);
    map.SetWater(s.wet,s.water);
    SFootprint fp{s.width,s.height,s.caps,s.flags,0,0,0};
    auto other=fp;
    if (s.change<16) reinterpret_cast<unsigned char*>(&other)[s.change]^=0x80;
    Print(U(fp.SameBytes(other)));
    auto& invalid=SOCellPos::Invalid();
    Check(&invalid==&SOCellPos::Invalid() && invalid.X()==INT16_MIN && invalid.Z()==INT16_MIN);
    SOCellPos cell{};
    cell.Clear();
    Print(cell);
    cell.Set(s.cx,s.cz);
    Check(cell.X()==s.cx && cell.Z()==s.cz);
    Print(cell);
    SOCellPos opposite{std::int16_t(~s.cx),std::int16_t(~s.cz)},high{INT16_MAX,INT16_MAX};
    for (auto dest:{cell,opposite,invalid,high}) Print(U(cell.ManhattanDistance(dest)));
    Check(invalid.ManhattanDistance(high)==131070);
    SCoordsVec2 p{s.x,s.z};
    Check(Bits(p.X())==Bits(s.x) && Bits(p.Z())==Bits(s.z));
    Print(fp.Bounds(cell));
    Print(SOCellPos::Bounds(p,s.sx,s.sz));
    Print(fp.Bounds(p));
    Print(map.TerrainHeight(s.x,s.z));
    Print(map.SurfaceHeight(s.x,s.z));
    Print(map.LayerHeight(s.x,s.z,s.layers));
    Print(cell.Center(map,s.layers,s.sx,s.sz));
    Print(fp.Center(map,cell));
    Print(fp.Position(map,p));
    Print(fp.Snap(map,p,s.layers));
    Print(SOCellPos::FromCenter(p,s.sx,s.sz));
}
} // namespace simcoords

int main(int argc,char** argv) {
    return simcoords::Run(argc,argv,simcoords::Test);
}
