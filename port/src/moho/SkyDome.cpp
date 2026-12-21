#include "SkyDome.h"
#include "MapSection.h"
#include "STIMap.h"
#include "gpg/GraphicsBuffer.h"
#include <cstring>

namespace Moho::draw {
namespace gal=gpg::gal;

bool SkyDome::ReadInfo(const gpg::Bdf& file) {
    if (!file.Count() || file.Size(0)<0x1fc) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    if (section.Read(section.base)!=17) return false;
    auto* slot=section.base+0xf4;
    auto* name=section.Read(slot)==~0u?"":section.String(slot);
    if (!name) return false;
    SetTexture(*name?name:"/textures/environment/DefaultEnvCube.dds");         // 0xa95dd4
    return true;
}

void SkyDome::SetTexture(const std::string& texture) {
    sky.reset();
    path=texture;
}

void SkyDome::SetBounds(const STIMap& map) {
    auto box=map.Bounds();
    SetBounds(box,map.HasWater()?map.WaterElevation():box.low.y);
}

void SkyDome::SetBounds(const gpg::AxisAlignedBox& box,float height) {
    vertices.reset();
    bounds=box;
    elevation=height;
}

void SkyDome::Release() {
    format.reset();
    vertices.reset();
    indices.reset();
    sky.reset();
}

bool SkyDome::Prepare(gal::Device& device,ShaderBindings& library,ID3DDeviceResources& resources) {
    if (!sky) {                                                               // 0xa12630
        Reset();
        if (auto sheet=resources.LoadTexture(path.c_str(),this,true)) sky=sheet->GetTexture();
    }
    if (!format) format=device.GetVertexFormat(0);                             // 0xa12790
    if (!format || (!vertices && !CreateVertices(device)) ||
        (!indices && !CreateIndices(device))) return false;
    if (program==-1) {
        program=library.GetProgram("/effects/sky.hlsl","Sky",{},"SkyState",0,true,true);
        if (program==-1) return false;
        binding=library.GetBinding(program,"SkyMap","DefaultSampler");
    }
    return true;
}

bool SkyDome::CreateVertices(gal::Device& device) {
    auto extent=bounds.high-bounds.low;
    float r=float(2*Sqrt(extent.x*extent.x+extent.y*extent.y+extent.z*extent.z));
    float low=-r+elevation,high=r+elevation;
    gpg::Vector3 corners[]={{-r,low,-r},{r,low,-r},{r,low,r},{-r,low,r},
                            {-r,high,-r},{r,high,-r},{r,high,r},{-r,high,r}};
    auto vb=device.CreateVertexBuffer(gal::VertexBufferContext(1,8,12,1));
    if (!vb) return false;
    auto* data=vb->Lock(0,0,0);
    if (!data) return false;
    std::memcpy(data,corners,sizeof corners);
    vb->Unlock();
    vertices=std::move(vb);
    return true;
}

bool SkyDome::CreateIndices(gal::Device& device) {
    static constexpr std::uint16_t faces[]={
        0,1,4, 5,4,1, 1,2,5, 6,5,2, 2,3,6, 7,6,3,
        7,3,0, 0,4,7, 4,5,7, 5,6,7, 3,2,0, 2,1,0
    };
    auto ib=device.CreateIndexBuffer(gal::IndexBufferContext(36));
    if (!ib) return false;
    auto* data=ib->Lock(0,0,0);
    if (!data) return false;
    std::memcpy(data,faces,sizeof faces);
    ib->Unlock();
    indices=std::move(ib);
    return true;
}
} // namespace Moho::draw
