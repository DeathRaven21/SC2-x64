#pragma once
#include "MauiControl.h"
#include "MauiDragger.h"
#include "D3DFont.h"

namespace Moho {
class AppWindowServices;
class CMauiEdit final : public CMauiControl, public IMauiDragger {
public:
    CMauiEdit(const LuaObject& table,CMauiControl* parent);                    // 0x98ebc0
    ~CMauiEdit() override;
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    bool HandleEvent(const MauiEvent&) override;                               // 0x990110
    void OnMove(const MauiEvent&) override;                                    // 0x991020
    void OnRelease(const MauiEvent&) override;                                 // 0x991130
    void OnCancel() override {}                                                // 0x991200
    using IMauiDragger::OnMove;
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x98f4d0
    void Dump() override;                                                       // 0x98ee50
    void AcquireFocus();                                                       // 0x98eee0
    void AbandonKeyboardFocus() override;                                      // 0x98ef00
    void AcquireJoystickFocus() override;                                      // 0x98ef30
    void AbandonJoystickFocus() override;                                      // 0x98ef50
    void OnLoseJoystickFocus() override;                                       // 0x98efb0
    void OnLoseKeyboardFocus() override;                                       // 0x991210
    void EnableInput(bool);                                                    // 0x98efc0
    void OnFrame(float seconds) override;                                     // 0x98f3d0
    void SetFont(CD3DFont::Ptr);                                               // 0x98f2d0
    float GetStringAdvance(const char* text) const;
    float GetFontHeight() const;
    void SetBackgroundColor(std::uint32_t color) { mShowBackground=true;mBackground=color; }
    void SetCaretColor(std::uint32_t color) { mCaretColor=color&0xffffff; }
    void SetCaretCycle(float seconds,std::uint8_t minimum,std::uint8_t maximum);
    void SetMaxChars(int maximum);                                             // 0x98f200
    void SetText(const std::string&);                                          // 0x98efe0
    std::string GetText() const { return mText; }
    int Length() const;
    void ClearText();                                                          // 0x98f150
    void SetCaretPosition(int);                                                // 0x990e30
    void MoveLeft(int n);
    void MoveRight(int n);
    void SelectLeft(int n);
    void SelectRight(int n);
    void ClearSelection() { mSelectionStart=mSelectionEnd=0; }
    bool HasSelection() const { return mSelectionStart!=mSelectionEnd; }
    std::string GetSelectedText() const;                                       // 0x9903d0
    void DeleteSelection(bool silent);                                         // 0x990280
    void Insert(wchar_t);                                                      // 0x990490
    void Insert(const std::string&);                                           // 0x990510
    void DeleteChar(bool forward);                                             // 0x990830
    void ShowEnding(int tail);                                                 // 0x990a00
    void ShowStarting(int first);                                              // 0x990c40

    CD3DFont::Ptr mFont;                                                       // +0x138
    std::uint32_t mForeground=0xffffffffu;                                     // +0x13c
    bool mShowBackground=true;                                                 // +0x140
    std::uint32_t mBackground=0xff000000u,mHighlightForeground=0xff000000u;
    std::uint32_t mHighlightBackground=0xffffffffu;
    bool mDropShadow=false,mEnabled=true;                                      // +0x150
    std::string mText;                                                         // +0x154
    int mCaret=0;                                                              // +0x170
    bool mShowCaret=false;                                                     // +0x174
    std::uint32_t mCaretColor=0xfefefe,mCaretAlpha=255;
    float mCycleSeconds=1.5f;
    std::uint32_t mMaxAlpha=255,mMinAlpha=62;
    float mElapsed=0;                                                          // +0x18c
    int mFirst=0,mVisible=0,mSelectionStart=0,mSelectionEnd=0,mAnchor=0;
    bool mChanging=false;                                                      // +0x1a4
    int mMaxChars=1024;
    AppWindowServices* mWindows=nullptr;                                       // borrowed from UI host
private:
    int HitCharacter(const MauiEvent&) const;
    void Button(const MauiEvent&);
    void Character(const MauiEvent&);
    bool Intercept(const char* method,const LuaObject&);
    void CopySelection();
    void TextChanged(const std::string& previous);
};
} // namespace Moho
