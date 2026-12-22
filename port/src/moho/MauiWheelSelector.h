#pragma once
#include "MauiBitmap.h"
#include "DrawMath.h"

namespace Moho {
class CMauiWheelSelector : public CMauiBitmap {
public:
    CMauiWheelSelector(const LuaObject&,CMauiControl*);                        // 0x9b4620
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9b4480
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9b44a0
    void Dump() override;                                                     // 0x9b4790
    bool HandleEvent(const MauiEvent&) override;                               // 0x9b4810
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9b4c70
    void OnFrame(float) override;                                              // 0x9b5140
    void SetHidden(bool) override;                                             // 0x9b52b0
    void RethinkSelection();                                                  // 0x9b4910
    draw::Point2 IconPosition(unsigned index,unsigned total) const;            // 0x9b4fe0
    void SetUnderlayTexture(std::shared_ptr<CD3DBatchTexture>);                // 0x9b52f0

    draw::Rotation mOrientation;                                               // +0x1c0
    unsigned mAnalogControl=EMJA_LeftThumbstick;                               // +0x1d0
    bool mActive=false;                                                       // +0x1dc
    float mOffset=1.5707963705062866f;                                         // +0x1e0
    float mAngle=0,mDisplayAngle=0,mInputAngle=0;                              // +0x1e4..+0x1ec
    unsigned mSelections=16;                                                  // +0x1f0
    bool mSelected=false;                                                     // +0x1f4
    unsigned mSelection=0;                                                     // +0x1f8
    float mRadius=0;                                                          // +0x1fc
    MauiTexture mUnderlay;                                                     // +0x200
private:
    bool Query(const char*,const LuaObject& arg={});
    bool Selectable(unsigned);
    unsigned Search(unsigned index,bool forward);                              // 0x9b4ad0
    void ClearSelection();                                                    // 0x9b4bb0
    void Select(unsigned);                                                     // 0x9b4bd0
    gpg::Vector3 Center() const;                                              // 0x9b4f70
    void AdvanceAngle();                                                      // 0x9b51a0
};
} // namespace Moho
