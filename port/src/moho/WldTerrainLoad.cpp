#include "WldTerrainRes.h"
#include "BackgroundTask.h"
#include "HeightMap.h"
#include "MapCollision.h"
#include "SkyDome.h"
#include <limits>

namespace Moho {
namespace {
bool Open(gpg::Bdf& file,const std::string& path) {
    std::int64_t ticks=0;
    unsigned bytes=0;
    return file.Load(path.c_str(),ticks,bytes)==gpg::Bdf::Ok;
}
} // namespace

bool CWldTerrainRes::LoadTerrain(gpg::BdfIO& io,const gpg::Bdf& info,lua_State* script,
                                  CBackgroundTaskControl& task,const std::string& heightPath,
                                  const std::string& collisionPath) {
    task.Checkpoint();
    if (!heightPath.empty()) {
        gpg::Bdf file(io);
        if (!Open(file,heightPath)) return false;
        auto map=STIMap::ReadHeightField(file);
        if (!map) return false;
        SetMap(std::move(map));
    }
    if (!HasMap()) return false;
    auto& map=Map();
    if (!collisionPath.empty()) {
        map.mGeometry.reset();
        gpg::Bdf file(io);
        if (!Open(file,collisionPath) || !mapgeometry::ReadCollision(file,map.mGeometry)) return false;
    }
    if (!script) return false;
    map.LoadTerrainTypes(script);
    task.Checkpoint();
    auto& heights=map.MutableHeights();
    constexpr auto end=std::numeric_limits<int>::max();
    heights.UpdateRanges({0,0,end,end});
    task.Checkpoint();
    heights.UpdateErrors(task,{0,0,end,end});
    task.Checkpoint();
    if (!ReadInfo(info)) return false;

    UpdateSkyBounds();
    MapSection section{info,info.Data(0),info.Size(0)};
    const auto* slot=section.base+0xf4;
    if (section.Read(slot)!=~0u) {
        auto* texture=section.String(slot);
        if (!texture) return false;
        if (*texture) Sky().SetTexture(texture);
    }
    return true;
}

void CWldTerrainRes::UpdateSkyBounds() {
    auto bounds=Bounds();
    Sky().SetBounds(bounds,Map().HasWater()?Map().WaterElevation():bounds.low.y);
}

bool CWldTerrainRes::CreateTerrain(int width,int height,lua_State* script,
                                    ID3DDeviceResources& resources) {
    if (!script || width<1 || height<1) return false;
    SetMap(std::make_unique<STIMap>(width,height));
    Map().LoadTerrainTypes(script);
    auto& heights=Map().MutableHeights();
    constexpr auto end=std::numeric_limits<int>::max();
    heights.UpdateRanges({0,0,end,end});
    heights.UpdateErrors({0,0,end,end});

    ClearEnvironments();
    SetEnvironment(resources,"<default>","/textures/environment/defaultenvcube.dds");
    mSunDirection={.707f,.707f,0};
    mSunColor={1,1,1,1};
    mShadowColor={.7f,.7f,.75f,1};
    mA={1,1,1,1,0,0,0,0,0};
    mB=mA;
    UpdateSkyBounds();
    return true;
}
} // namespace Moho
