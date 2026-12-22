#pragma once
#include "MauiControl.h"
#include "BatchTexture.h"

namespace Moho {
class CMauiBorder : public CMauiControl {
public:
    using Textures=std::array<std::shared_ptr<CD3DBatchTexture>,6>;
    CMauiBorder(const LuaObject&,CMauiControl* parent=nullptr);                // 0x9813f0
    ~CMauiBorder() override;                                                  // 0x981520
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x981250
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x981270
    void Dump() override;                                                     // 0x981760
    void SetTextures(const Textures&);                                         // 0x9817c0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9819b0

    // Vertical and horizontal edges, then corners in row-major order.
    Textures mTextures;                                                       // +0x130
    MauiLazyVar mBorderWidth,mBorderHeight;                                    // +0x160,+0x174
};
} // namespace Moho
