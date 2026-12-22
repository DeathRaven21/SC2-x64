#pragma once
#include "MauiControl.h"
#include "D3DFont.h"

namespace Moho {
class LuaMetatableFactory;
class CMauiText : public CMauiControl {
public:
    CMauiText(const LuaObject& table,CMauiControl* parent=nullptr);             // 0x9ad800
    ~CMauiText() override;                                                    // 0x998250
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    void Dump() override;                                                    // 0x9ad980
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9adb80

    void SetFont(CD3DFont::Ptr);                                              // 0x9ad9e0
    void SetText(const char*);                                                // 0x9adae0
    std::string GetText() const { return mText; }                             // 0x9adb50
    float GetStringAdvance(const char* s) const { return mFont ? mFont->Width(s):0.f; }

    CD3DFont::Ptr mFont;                                                      // +0x130
    std::string mText;                                                         // +0x134
    std::uint32_t mTextColor=0xffffffffu;                                     // +0x150
    bool mDropShadow=false,mClipToWidth=false;                                // +0x154..155
    bool mCenterX=false,mCenterY=false;                                       // +0x156..157
    MauiLazyVar mAdvance,mAscent,mDescent,mExternalLeading;                   // +0x158..194
protected:
    void DrawAt(IGlyphRenderer&,float x,float y,const float* fixedWidth=nullptr);
};

LuaMetatableFactory& MAUI_TextFactory();
void MAUI_RegisterTextMethods(lua_State*);
} // namespace Moho
