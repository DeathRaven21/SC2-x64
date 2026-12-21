#include "SimulationMap.h"
#include "BuildOccupancy.h"
#include "Disk.h"
#include "DiskBdf.h"
#include "MapSection.h"
#include "NavigationManager.h"
#include "Path.h"
#include "PathObstacles.h"
#include "RaisedPlatformIndex.h"
#include "STIMap.h"
#include "Sim.h"
#include "UnitContacts.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
struct SimulationMap::State {
    Sim& sim;
    SpatialDB spatial;
    RaisedPlatformIndex platforms;
    UnitContactIndex contacts;
    gpg::BitArray2D ground,water,reserved;
    BuildOccupancy occupancy;
    NavigationManager navigation;
    std::unique_ptr<PathObstacles> obstacles;

    State(Sim& s,int w,int h)
        : sim(s),spatial(w,h),ground(w,h),water(w,h),reserved(w,h),
          occupancy{*s.mMap,ground,water,&spatial,&reserved,true,&contacts,&platforms} {
        sim.mOccupancy=&occupancy;
        sim.mPathGrids=&navigation.Paths().Grids();
        sim.mGroupPlanner=&navigation;
    }
    ~State() {
        if (sim.mGroupPlanner==&navigation) sim.mGroupPlanner=nullptr;
        if (sim.mPathGrids==&navigation.Paths().Grids()) sim.mPathGrids=nullptr;
        if (sim.mOccupancy==&occupancy) sim.mOccupancy=nullptr;
    }
};

SimulationMap::SimulationMap(Sim& sim) {                                      // 0x83c030
    if (!sim.mMap || sim.mOccupancy || sim.mPathGrids || sim.mGroupPlanner)
        throw std::logic_error("simulation map requires unbound terrain");
    int w=sim.mMap->Width(),h=sim.mMap->Height();
    if (w<1 || h<1 || w>65535 || h>65535)
        throw std::length_error("simulation map dimensions");
    mState=std::make_unique<State>(sim,w,h);
}
SimulationMap::~SimulationMap()=default;                                        // 0x83c1b0
NavigationManager& SimulationMap::Navigation() { return mState->navigation; }

namespace {
bool HasSubmergedSample(const STIMap& map) {
    auto level=map.WaterElevation();
    for (int z=1;z<map.Height()-1;++z)
        for (int x=1;x<map.Width()-1;++x)
            if (level>=map.TerrainSample(x,z)) return true;
    return false;
}

void BlockBorder(PathObstacles::Layer layer) {                                // 0xb54e90
    unsigned w=layer.width,h=layer.height;
    std::memset(layer.bytes,0xff,w);
    std::memset(layer.bytes+(h-1)*w,0xff,w);
    for (unsigned z=1;z<h-1;++z)
        layer.bytes[z*w]=layer.bytes[z*w+w-1]=0xff;
}
} // namespace

bool SimulationMap::LoadCosts(const char* mapName,gpg::BdfIO* io) {            // 0x83b9c0
    auto& sim=mState->sim;
    const auto& map=mState->occupancy.map;
    if (mState->obstacles) throw std::logic_error("cost grids already loaded");
    sim.mWaterChecks=HasSubmergedSample(map);
    auto* fs=DISK_GetFileSystem();
    if (!fs || !mapName) return false;
    auto path=fs->Resolve((PATH_ChangeExtension(mapName,"costs")+".bdf").c_str());
    if (path.empty()) return false;
    BasicBDFLoadInterface disk;
    gpg::Bdf file(io ? *io:disk);
    if (DISK_LoadBdf(file,path.c_str())!=gpg::Bdf::Ok || !file.Count()) return false;
    MapSection data{file,file.Data(0),file.Size(0)};
    if (data.size<12 || data.Read(data.base)!=2) return false;
    auto count=data.Read(data.base+4);
    if (!count || count>256) return false;
    auto* records=data.Array(data.base+8,count,28);
    if (!records) return false;
    unsigned w=map.Width(),h=map.Height(),cells=w*h;
    struct Source { const std::uint8_t* cost;const std::uint8_t* region; };
    std::vector<Source> inputs;
    // Check both relocated arrays on every layer before changing the grids.
    for (unsigned i=0;i<count;++i) {
        auto* record=records+28*i;
        auto* cost=data.Array(record+8,cells,1);
        auto* region=data.Array(record+16,cells,1);
        if (!cost || !region || data.Read(record+4)!=cells || data.Read(record+12)!=cells)
            return false;
        inputs.push_back({cost,region});
    }
    if (count==3) sim.mWaterChecks=false;
    auto& paths=Navigation().Paths();
    std::vector<PathObstacles::Layer> layers;
    for (unsigned i=0;i<count;++i) {
        auto type=static_cast<EPathMoveType>(i);
        auto* bytes=paths.CreateCosts(type,w,h);
        std::memcpy(bytes,inputs[i].cost,cells);
        std::memcpy(paths.CreateRegions(type,w,h),inputs[i].region,cells);
        layers.push_back({std::uint16_t(w),std::uint16_t(h),bytes});
    }
    for (auto layer:layers) BlockBorder(layer);
    mState->obstacles=std::make_unique<PathObstacles>(std::move(layers));
    paths.SetObstacles(mState->obstacles.get());
    return true;
}
} // namespace Moho
