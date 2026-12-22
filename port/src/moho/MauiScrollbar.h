#pragma once
#include "MauiControl.h"
#include "MauiDragger.h"
#include "BatchTexture.h"

namespace Moho {
class BatchTextureCache;
class CMauiScrollbar final : public CMauiControl,public IMauiDragger {
public:
    using Textures=std::array<std::shared_ptr<CD3DBatchTexture>,4>;
    CMauiScrollbar(const LuaObject&,CMauiControl*,EMauiScrollAxis);            // 0x9aaef0
    ~CMauiScrollbar() override;                                               // 0x9aafd0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                    // 0x9aad60
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x9aad80
    void SetScrollable(CMauiControl* c) { mScrollable.Set(c); }                // 0x9ab160
    CMauiControl* Scrollable() const {                                        // 0x9ab170
        return static_cast<CMauiControl*>(mScrollable.Get());
    }
    void SetTextures(const Textures&);                                        // 0x9ab190
    void Draw(PrimitiveBatch&,unsigned) override;                             // 0x9ab2a0
    bool HandleEvent(const MauiEvent&) override;                              // 0x9abcb0
    using IMauiDragger::OnMove;
    void OnMove(const MauiEvent&) override;                                   // 0x9abf00
    void OnRelease(const MauiEvent&) override {}                              // 0x9abff0
    void OnCancel() override {}                                               // 0x9ac000
    static std::array<float,2> Project(float first,float last,const MauiScrollValues&); // 0x9ac010

    ScopedWeakPtr<CScriptObject> mScrollable;                                 // +0x138
    // Script argument order is background, middle, top and bottom.
    Textures mTextures;                                                       // +0x158,+0x150,+0x140,+0x148
    float mDragStart=0,mDragTop=0;                                            // +0x160,+0x164
    EMauiScrollAxis mAxis;                                                    // +0x168
};

void MAUI_RegisterScrollbarMethods(lua_State*,BatchTextureCache* cache=nullptr);
} // namespace Moho
