#include "gpg/Bdf.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "mapdata_fixture.h"

namespace mapdata {
using namespace Moho;
struct Map {
    std::unique_ptr<STIMap> map;
    Map(File& file,File& info) : map(STIMap::FromHeightField(file)) {
        Check(map && map->ReadWater(info));
    }
    Map(const Map& src) : map(std::make_unique<STIMap>(*src.map)) {
        Check(&map->Heights()!=&src.map->Heights());
        Check(map->Cells().data()!=src.map->Cells().data());
    }
    int Width() const { return map->Width(); }
    int Height() const { return map->Height(); }
    void Digests() const {
        Print(Digest(map->Heights().Data(),std::size_t(Width()+1)*(Height()+1)*2));
        Print(Digest(map->Cells().data(),map->Cells().size()));
    }
    void Describe() const {
        Print(Area());
        Print(U(map->HasWater()));
        Print(map->WaterElevation());
        Print(map->WaterRatio());
        for (auto f:map->WaterParameters()) Print(f);
        Print(U(map->TypeCount()));
        Print(Digest(map->BlockingTable().data(),256));
    }
    bool Area(Rect2i area) { return map->SetPlayableArea(area); }
    Rect2i Area() const { return map->PlayableArea(); }
    U Get(int x,int z) const { return map->TerrainType(x,z); }
    U Blocked(int x,int z) const { return map->IsBlocking(x,z); }
    void Set(int x,int z,U kind) { map->SetTerrainType(x,z,std::uint8_t(kind)); }
    void Probe(Vector3 p,float offset) const {
        Print(map->TraceSurfaceAt(p));
        for (int layer:{1,4,8,16}) Print(map->UnitHeight(layer,p,offset));
    }
};
} // namespace mapdata

namespace mapdata {
static void CheckInvalid() {
    STIMap blank(4,2);
    Check(!blank.HasWater() && blank.WaterParameters()==std::array<float,4>{-1,0,0,0});
    Check(blank.TerrainType(0,0)==1 && blank.TerrainType(3,1)==1);
    Reader input;
    File file(input);
    Check(!STIMap::FromHeightField(file) && !blank.ReadWater(file));
    for (int i=0;i<9;++i) {
        Bytes data(i==0 ? 12 : 128);
        if (i) {
            Put(data,0,i==1 ? 3 : 2);
            Put(data,4,i==2 ? 0xffffffffu : 5);
            Put(data,8,3);
            Put(data,12,i==3 ? 16 : 15);
            Put(data,16,i==4 ? 115 : 28);
            Put(data,20,i==5 ? 9 : 8);
            Put(data,24,i==6 ? 127 : 58);
        }
        if (i==0 || i==7) input.Pack(data,{});
        else if (i==8) input.Pack(data,{16});
        else input.Pack(data,{16,24});
        std::int64_t ticks=0;
        unsigned bytes=0;
        Check(!file.Load("invalid",ticks,bytes));
        Check(!STIMap::FromHeightField(file) && !blank.ReadWater(file));
    }
}
} // namespace mapdata

int main(int argc,char** argv) {
    mapdata::CheckInvalid();
    return mapdata::Run<mapdata::Map>(argc,argv);
}
