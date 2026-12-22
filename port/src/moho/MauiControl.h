#pragma once
#include "MauiEvent.h"
#include "MauiLazyVar.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {
class PrimitiveBatch;
class MauiControlLua;
class CMauiControl;
struct MauiSceneTarget;

enum EMauiScrollAxis : int { MSA_Vert=0, MSA_Horz=1 };
using MauiScrollValues=std::array<float,4>;

void MAUI_SetKeyboardFocus(CMauiControl*,bool blocksKeyDown);                   // 0x9a58d0
void MAUI_SetJoystickFocus(CMauiControl*);                                    // 0x9a4d80
CMauiControl* MAUI_KeyboardFocus();                                           // 0x9a5980
// The scene host clears its borrowed focus before releasing the target.
void MAUI_SetSceneKeyboardFocus(MauiSceneTarget*,bool blocksKeyDown);          // 0x9a5990
MauiSceneTarget* MAUI_SceneKeyboardFocus();                                   // 0x9a59b0
CMauiControl* MAUI_JoystickFocus();
bool MAUI_BlocksKeyDown();

class CMauiControl : public CScriptObject {
public:
    CMauiControl(const LuaObject& table,CMauiControl* parent=nullptr,std::string name={}); // 0x983490
    ~CMauiControl() override;                                                  // 0x983a10
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    virtual void OnInit();                                                     // 0x983d60
    virtual void Destroy();                                                    // 0x983dc0
    virtual void Draw(PrimitiveBatch&,unsigned) {}                              // 0x984050
    virtual void SetHidden(bool);                                              // 0x984060
    virtual bool IsHidden() const { return mHidden; }                           // 0x9840c0
    virtual bool HitTest(float x,float y);                                     // 0x984170
    virtual void SetHitTestDisabled(bool disabled,bool recursive);              // 0x984110
    virtual bool IsHitTestDisabled() const { return mHitTestDisabled; }         // 0x984160
    virtual bool HandleEvent(const MauiEvent&);                                // 0x9842e0
    virtual void OnFrame(float);                                               // 0x984410
    virtual void AcquireKeyboardFocus(bool blocksKeyDown=true);               // 0x984650
    virtual void AbandonKeyboardFocus();                                      // 0x984670
    virtual void OnLoseKeyboardFocus();                                        // 0x984630
    virtual void OnKeyboardFocusChange();                                      // 0x984640
    virtual void AcquireJoystickFocus();                                      // 0x9844d0
    virtual void AbandonJoystickFocus();                                      // 0x984550
    virtual void OnLoseJoystickFocus();                                        // 0x984430
    virtual bool IsScrollable(EMauiScrollAxis);                               // 0x984920
    virtual MauiScrollValues GetScrollValues(EMauiScrollAxis);                // 0x9846a0
    virtual void ScrollLines(EMauiScrollAxis,float);                           // 0x9849d0
    virtual void ScrollPages(EMauiScrollAxis,float);                           // 0x984a80
    virtual void ScrollSetTop(EMauiScrollAxis,float);                          // 0x984b30
    virtual void Dump();                                                      // 0x983840
    virtual void CapturePointer(bool) {}
    virtual void Pause(bool);                                                 // 0x9840d0

    void RebuildDrawOrder();                                                  // 0x983e70
    void DrawControls(PrimitiveBatch&,unsigned);                              // 0x983fc0

    std::string GetName() const { return mName; }                              // 0x97b620
    void SetName(std::string name) { mName=std::move(name); }                  // 0x97b650
    std::uint32_t TextColor(std::uint32_t rgb) const;                          // 0x98e810
    void SetAlpha(float);                                                      // 0x982f60
    void SetFadeAlpha(float);                                                  // 0x982fc0
    void Invalidate();                                                         // 0x9837a0
    void SetParent(CMauiControl*);                                              // 0x9837d0
    CMauiControl* Next(const CMauiControl* root) const;                        // 0x983d70
    void ClearChildren();                                                      // 0x983e30
    CMauiControl* Pick(float x,float y);                                       // 0x9841e0
    void Dispatch(const MauiEvent&);                                           // 0x984270
    void MigrateRepeater(CMauiControl&);                                       // 0x9842a0

    CMauiControl* mParent=nullptr;                                             // +0x3c
    std::vector<CMauiControl*> mChildren;                                      // +0x40, oldest first
    MauiLazyVar mLeft,mRight,mTop,mBottom,mWidth,mHeight,mDepth;                // +0x48..0xc0
    float mCachedDepth=0;                                                      // +0xd4
    std::vector<CMauiControl*> mDrawOrder;                                     // +0xd8
    bool mDirty=true,mHitTestDisabled=false,mHidden=false;                      // +0xe8..ea
    bool mNeedsFrameUpdate=false,mDestroyed=false;                              // +0xeb..ec
    float mAlpha=1,mFadeAlpha=1;                                               // +0xf0,+0xf4
    std::uint32_t mColor=0xffffffffu;                                          // +0xf8
    unsigned mRenderPass=0;                                                    // +0xfc
    CMauiControl* mRootFrame=nullptr;                                          // +0x100
    float mRotation=0,mRotationX=0,mRotationY=0;                               // +0x104..10c
    bool mUsingRepeater=false;                                                 // +0x110
    std::string mName;                                                        // +0x114
};
} // namespace Moho
