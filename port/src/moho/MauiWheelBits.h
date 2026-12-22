#pragma once
#include "MauiBitmap.h"
#include "MauiWheelVector.h"

namespace Moho {
struct ID3DDeviceResources;
class CMauiWheelBits : public CMauiBitmap {
public:
    CMauiWheelBits(const LuaObject&,CMauiControl*);                        // 0x9b1830
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9b16b0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9b16d0
    void Dump() override;                                                     // 0x9b1a10
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9b2220

    void AddLayer(int number,float u0,float v0,float u1,float v1,float alpha); // 0x9b1f10
    void AddColorLayer(int number,float u0,float v0,float u1,float v1);        // 0x9b1f90
    void AddGeometry(std::size_t index);                                      // 0x9b1a30
    void SetTextureSheet(ID3DDeviceResources&,const char* path);              // 0x9b2070

    std::vector<wheel::Layer> mLayers;                                        // +0x1c0
    int mColorLayer=-1;                                                       // +0x1d4
    std::uint32_t mLayerColor=0xffffffffu;                                    // +0x1d8
    std::vector<wheel::Vertex> mVertices;                                     // +0x1dc
    std::vector<std::uint16_t> mIndices;                                      // +0x1ec
    std::shared_ptr<ID3DTextureSheet> mTextureSheet;                           // +0x1fc
};
} // namespace Moho
