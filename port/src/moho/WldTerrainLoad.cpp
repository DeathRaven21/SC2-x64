#include "WldTerrainRes.h"
#include "BackgroundTask.h"
#include "HeightMap.h"
#include "MapGeometry.h"
#include "SkyDome.h"
#include <limits>

namespace Moho {
namespace {
struct Collision {
    draw::Geometree tree{0,0,0};
    std::vector<gpg::Vector3> vertices;
    std::vector<std::uint32_t> indices;
};

bool ReadCollision(const gpg::Bdf& file,std::shared_ptr<const draw::Geometree>& output) {
    using namespace mapgeometry;
    if (!file.Count() || file.Size(0)<24) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    const auto* header=section.base;
    if (section.Read(header)!=1) return false;
    if (section.Read(header+20)==~0u) return true;
    auto* record=section.Array(header+20,1,108);
    auto nv=section.Read(header+4),ni=section.Read(header+12);
    auto* vertices=section.Array(header+8,nv,12);
    auto* indices=section.Array(header+16,ni,4);
    if (!record || !vertices || !indices) return false;

    auto data=std::make_shared<Collision>();
    static_assert(sizeof(gpg::Vector3)==12);
    data->vertices.resize(nv);
    data->indices.resize(ni);
    std::memcpy(data->vertices.data(),vertices,std::size_t(nv)*12);
    std::memcpy(data->indices.data(),indices,std::size_t(ni)*4);
    auto& tree=data->tree;
    tree.renderThreshold=section.Read(record);
    tree.collisionThreshold=section.Read(record+4);
    tree.maxDiagonal=LoadValue<float>(record+8);
    auto& mesh=tree.mesh;
    mesh.baseVertex=section.Read(record+12);
    mesh.baseIndex=section.Read(record+16);
    if (mesh.baseVertex>=nv || mesh.baseIndex>=ni) return false;
    for (auto i=mesh.baseIndex;i<ni;++i)
        if (data->indices[i]>=nv-mesh.baseVertex) return false;
    mesh.vertices=data->vertices.data();
    mesh.vertexCount=nv;
    mesh.stride=12;
    mesh.indices=data->indices.data();
    mesh.indexCount=ni;
    tree.centroid=LoadValue<gpg::Vector3>(record+96);
    Nodes nodes{section,{}};
    if (!nodes.Read(record+32,tree.root,mesh)) return false;
    output=std::shared_ptr<const Tree>(data,&tree);
    return true;
}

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
        if (!Open(file,collisionPath) || !ReadCollision(file,map.mGeometry)) return false;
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
