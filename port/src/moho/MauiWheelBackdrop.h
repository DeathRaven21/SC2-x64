#pragma once
#include "MauiBitmap.h"
#include "gpg/Geometry.h"

namespace Moho {
class CMauiWheelBackdrop : public CMauiBitmap {
public:
    CMauiWheelBackdrop(const LuaObject&,CMauiControl*);                        // 0x9b03e0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9b0260
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9b0280
    void Dump() override;                                                     // 0x9b04c0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9b0540

    float mInnerThickness=1,mOuterThickness=0;                                // +0x1c0,+0x1c4
    unsigned mSegments=1;                                                     // +0x1c8
    float mCreated,mHoldTimeout=0;                                            // +0x1cc,+0x1d0
private:
    gpg::Vector3 HalfSize() const;                                            // 0x9b0830
    gpg::Vector3 Center() const;                                              // 0x9b0870
};
} // namespace Moho
