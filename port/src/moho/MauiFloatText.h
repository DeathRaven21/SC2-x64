#pragma once
#include "MauiText.h"
#include "DrawMath.h"

namespace Moho {
class CMauiFloatText final : public CMauiText {
public:
    CMauiFloatText(const LuaObject& table,CMauiControl* parent=nullptr);         // 0x9981d0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    void OnFrame(float) override;                                             // 0x998430, 0x998450
    void UpdateBounds();                                                      // 0x9985a0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x998660

    float mElapsed=0;                                                         // +0x1a8
    gpg::Vector3 mPosition{};                                                 // +0x1ac
    draw::Point2 mVelocity{};                                                 // +0x1b8
    float mScreenLeft=0,mScreenRight=0,mScreenTop=0,mScreenBottom=0;
    float mScreenWidth=0,mScreenHeight=0;                                     // +0x1d0, +0x1d4
    float mDuration=0,mXMin=0,mXMax=0;                                        // +0x1d8..1e0
};
void MAUI_RegisterFloatTextMethods(lua_State*);
} // namespace Moho
