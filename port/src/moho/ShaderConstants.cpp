#include "ShaderConstants.h"
#include "gpg/DeviceD3D9.h"
#include <cstring>

namespace Moho {

ShaderConstant::~ShaderConstant() {
    if (table) table->Release();
}

IDirect3DDevice9* ShaderConstants::Device() {
    auto* api=dynamic_cast<gpg::gal::DeviceD3D9*>(gpg::gal::Device::GetInstance());
    return api ? api->Native() : nullptr;
}

void ShaderConstants::Bind(const char* name) {
    // The global names are matched exactly. Searches within either shader
    // stage use the library's case-insensitive ordering instead.
    static constexpr const char* names[]{
        "Time", "ViewDirection", "ViewPosition", "SunDirection", "FogIntel", "TransposeViewX",
        "TransposeViewY", "ViewProj", "Shadow", "ShadowDepth", "OrthoDepth", "LightPosDist",
        "MapCenter", "ScreenTexOffset", "TextureScroll", "WindDirection", "Matrices",
        "ShadowColor", "SunColor", "GlobalColor", "TeamColor1", "TeamColor2", "FogColor",
        "FogAmounts", "FogDistances", "WaterDiffuse1Movement", "WaterDiffuse2Movement",
        "WaterNormal1Movement", "WaterNormal2Movement", "WaterNormal3Movement",
        "WaterNormal4Movement", "WaterColor", "WaterScales", "WaterLighting", "WaterDepth",
        "WaterWhiteCap", "WaterWaves", "PointCloudPos", "PointCloudScale",
        "PointCloudLightAmount", "BloomValues", "DepthOfFieldValues", "SharpenValues",
        "FogOfWarHeightValues", "IntelHeightValues", "GaussianSamples", "LightDirRamp",
    };
    static_assert(std::size(names)==unsigned(ShaderSemantic::Count));
    for (unsigned i=0;i<std::size(names);++i) {
        if (std::strcmp(names[i],name)==0) {
            Bind(slots[i],name);
            return;
        }
    }
}

void ShaderConstants::Bind(ShaderIndices& result,const char* name) const {
    auto lookup=[name](int& index,const Map& names) {
        if (index!=-1) return;
        auto found=names.find(name);
        if (found!=names.end()) index=found->second->index;
    };
    lookup(result.vertex,vertex);
    lookup(result.pixel,pixel);
}

template<auto method,class... Args>
void ShaderConstants::Set(IDirect3DDevice9* device,ShaderIndices indices,Args... args) const {
    if (!device) return;
    for (int index:{indices.vertex,indices.pixel}) {
        auto* entry=Entry(index);
        if (entry && entry->table)
            (entry->table->*method)(device,entry->handle,args...);
    }
}

void ShaderConstants::SetBool(IDirect3DDevice9* d,ShaderIndices indices,bool value) const {
    Set<&ID3DXConstantTable::SetBool>(d,indices,BOOL(value));
}

void ShaderConstants::SetInt(IDirect3DDevice9* d,ShaderIndices indices,int value) const {
    Set<&ID3DXConstantTable::SetInt>(d,indices,value);
}

void ShaderConstants::SetTime(IDirect3DDevice9* d,float time) const {
    // The x86 load and store pass through x87, quieting a signaling NaN.
    std::uint32_t bits;
    std::memcpy(&bits,&time,4);
    if ((bits&0x7fffffffu)>0x7f800000u) bits|=0x00400000u;
    std::memcpy(&time,&bits,4);
    Set<&ID3DXConstantTable::SetFloat>(d,(*this)[ShaderSemantic::Time],time);
}

void ShaderConstants::SetVector2(IDirect3DDevice9* d,ShaderIndices indices,float x,float y) const {
    SetVector(d,indices,{x,y,0.f,0.f});
}

void ShaderConstants::SetVector3(IDirect3DDevice9* d,ShaderIndices indices,const gpg::Vector3& v) const {
    SetVector(d,indices,{v.x,v.y,v.z,0.f});
}

void ShaderConstants::SetVector(IDirect3DDevice9* d,ShaderIndices indices,const gpg::Vector4& v) const {
    static_assert(sizeof(gpg::Vector4)==sizeof(D3DXVECTOR4));
    Set<&ID3DXConstantTable::SetVector>(d,indices,reinterpret_cast<const D3DXVECTOR4*>(&v));
}

// 0x45f8a0
void ShaderConstants::SetVectorArray(IDirect3DDevice9* d,ShaderIndices indices,
                                     const gpg::Vector4* v,unsigned count) const {
    Set<&ID3DXConstantTable::SetVectorArray>(d,indices,reinterpret_cast<const D3DXVECTOR4*>(v),count);
}

void ShaderConstants::SetMatrices(IDirect3DDevice9* d,const float* values,unsigned registers) const {
    if (!d) return;
    auto indices=(*this)[ShaderSemantic::Matrices];
    if (auto* e=Entry(indices.vertex))
        d->SetVertexShaderConstantF(e->desc.RegisterIndex,values,registers);
    if (auto* e=Entry(indices.pixel))
        d->SetPixelShaderConstantF(e->desc.RegisterIndex,values,registers);
}

void ShaderConstants::SetMatrix(IDirect3DDevice9* d,ShaderIndices indices,const gpg::Matrix4& m) const {
    static_assert(sizeof(gpg::Matrix4)==sizeof(D3DXMATRIX));
    Set<&ID3DXConstantTable::SetMatrix>(d,indices,reinterpret_cast<const D3DXMATRIX*>(&m));
}

// 0x45faa0
void ShaderConstants::SetMatrixArray(IDirect3DDevice9* d,ShaderIndices indices,
                                     const gpg::Matrix4* m,unsigned count) const {
    Set<&ID3DXConstantTable::SetMatrixArray>(d,indices,reinterpret_cast<const D3DXMATRIX*>(m),count);
}

// 0x45fb40
void ShaderConstants::SetMatrixTransposeArray(IDirect3DDevice9* d,ShaderIndices indices,
                                              const gpg::Matrix4* m,unsigned count) const {
    Set<&ID3DXConstantTable::SetMatrixTransposeArray>(
        d,indices,reinterpret_cast<const D3DXMATRIX*>(m),count);
}

} // namespace Moho
