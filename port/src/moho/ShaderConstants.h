#pragma once
#include "ShaderParser.h"
#include "gpg/Geometry.h"
#include <array>
#include <map>
#include <memory>
#include <vector>
#include <d3dx9.h>

namespace Moho {

struct ShaderConstant {
    int index=-1;
    D3DXCONSTANT_DESC desc{};
    ID3DXConstantTable* table=nullptr;   // owns one reference
    D3DXHANDLE handle=nullptr;

    ShaderConstant()=default;
    ShaderConstant(const ShaderConstant&)=delete;
    ShaderConstant& operator=(const ShaderConstant&)=delete;
    ~ShaderConstant();
};

struct ShaderIndices {
    int vertex=-1,pixel=-1;                                                   // 0x45f360
};

// In order of their paired indices at 0x1527b28 .. 0x1527c9c.
enum class ShaderSemantic : unsigned {
    Time, ViewDirection, ViewPosition, SunDirection, FogIntel, TransposeViewX, TransposeViewY,
    ViewProj, Shadow, ShadowDepth, OrthoDepth, LightPosDist, MapCenter, ScreenTexOffset,
    TextureScroll, WindDirection, Matrices, ShadowColor, SunColor, GlobalColor, TeamColor1,
    TeamColor2, FogColor, FogAmounts, FogDistances, WaterDiffuse1Movement, WaterDiffuse2Movement,
    WaterNormal1Movement, WaterNormal2Movement, WaterNormal3Movement, WaterNormal4Movement,
    WaterColor, WaterScales, WaterLighting, WaterDepth, WaterWhiteCap, WaterWaves, PointCloudPos,
    PointCloudScale, PointCloudLightAmount, BloomValues, DepthOfFieldValues, SharpenValues,
    FogOfWarHeightValues, IntelHeightValues, GaussianSamples, LightDirRamp, Count
};

struct ShaderConstants {
    using Map=std::map<std::string,ShaderConstant*,ShaderNameLess>;
    Map vertex,pixel;                                                         // +0x58, +0x64
    std::vector<std::unique_ptr<ShaderConstant>> entries;                       // +0x70
    std::array<ShaderIndices,unsigned(ShaderSemantic::Count)> slots{};

    static IDirect3DDevice9* Device();
    void Bind(const char* name);                                              // 0x45e080
    void Bind(ShaderIndices&,const char* name) const;                           // 0x45fbe0
    const ShaderIndices& operator[](ShaderSemantic s) const { return slots[unsigned(s)]; }

    void SetBool(IDirect3DDevice9*,ShaderIndices,bool) const;                 // 0x45f380
    void SetInt(IDirect3DDevice9*,ShaderIndices,int) const;                   // 0x45f420
    void SetTime(IDirect3DDevice9*,float) const;                              // 0x45f4c0
    void SetVector2(IDirect3DDevice9*,ShaderIndices,float x,float y) const;   // 0x45f570
    void SetVector3(IDirect3DDevice9*,ShaderIndices,const gpg::Vector3&) const; // 0x45f660
    void SetVector(IDirect3DDevice9*,ShaderIndices,const gpg::Vector4&) const;  // 0x45f760, 0x45f800
    void SetVectorArray(IDirect3DDevice9*,ShaderIndices,const gpg::Vector4*,unsigned) const;
    void SetMatrices(IDirect3DDevice9*,const float*,unsigned registers) const; // 0x45f950
    void SetMatrix(IDirect3DDevice9*,ShaderIndices,const gpg::Matrix4&) const;  // 0x45fa00
    void SetMatrixArray(IDirect3DDevice9*,ShaderIndices,const gpg::Matrix4*,unsigned) const;
    void SetMatrixTransposeArray(IDirect3DDevice9*,ShaderIndices,const gpg::Matrix4*,unsigned) const;
    void SetViewProjection(IDirect3DDevice9* device,const gpg::Matrix4& value) const {
        SetMatrix(device,(*this)[ShaderSemantic::ViewProj],value);
    }

private:
    const ShaderConstant* Entry(int index) const {
        return unsigned(index)<entries.size() ? entries[index].get() : nullptr;
    }
    template<auto method,class... Args>
    void Set(IDirect3DDevice9*,ShaderIndices,Args...) const;
};

} // namespace Moho
