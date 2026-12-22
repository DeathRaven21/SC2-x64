#pragma once
#include "D3DResources.h"
#include "MauiControl.h"

namespace Moho {
class CUIMapPreview final : public CMauiControl {
public:
    CUIMapPreview(const LuaObject&,CMauiControl*);                              // 0xa506d0
    ~CUIMapPreview() override;                                                // 0xa50750
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                    // 0xa50550
    gpg::RRef GetDerivedObjectRef() override;                                 // 0xa50570
    bool SetTexture(const char*,ID3DDeviceResources* resources=nullptr);       // 0xa507d0
    bool SetTextureFromMap(const char*);                                      // 0xa508b0
    void ClearTexture() { mSheet.reset(); }                                   // 0xa508d0
    void Draw(PrimitiveBatch&,unsigned) override;                             // 0xa508e0

    std::shared_ptr<ID3DTextureSheet> mSheet;                                 // +0x130
};
void MAUI_RegisterMapPreviewMethods(lua_State*,ID3DDeviceResources* resources=nullptr);
} // namespace Moho