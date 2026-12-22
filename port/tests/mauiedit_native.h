#pragma once
#include "mauicontrol_native.h"
#include "../src/moho/MauiEdit.h"
#include <memory>

namespace maui64 {
using mauitest::U;
using mauitest::Check;
struct Edit : State {
    std::unique_ptr<Moho::CMauiControl> root;
    std::unique_ptr<Moho::CMauiEdit> edit;
    void Build() {
        Run("root={} edit={}");
        root=std::make_unique<Moho::CMauiControl>(Global("root"),nullptr,"root");
        root->mRootFrame=root.get();
        edit=std::make_unique<Moho::CMauiEdit>(Global("edit"),root.get());
        auto ref=edit->GetDerivedObjectRef();
        Check(ref.mObj==edit.get() && ref.mType==edit->GetClass() && edit->mFont);
        Check(ref.mType->mSize==sizeof(*edit) && !std::strcmp(ref.mType->GetName(),"CMauiEdit"));
        Check(edit->GetName()=="edit");
    }
    void End() {
        root->Destroy();
        edit.reset();
        root.reset();
    }
    void Set(const std::string& s) { edit->SetText(s); }
    void Insert(const std::string& s) { edit->Insert(s); }
    void Clear() { edit->ClearText(); }
    void Maximum(U n) { edit->SetMaxChars(int(n)); }
    void Caret(U n) { edit->SetCaretPosition(int(n)); }
    void Trace() {
        using namespace Moho;
        using mauitest::Bits;
        auto& e=*edit;
        auto text=e.GetText();
        std::printf("%x %x %x %x %x %x %x %x %x %x %x %x ",
            e.mCaret,e.mFirst,e.mVisible,e.mSelectionStart,e.mSelectionEnd,e.mAnchor,
            e.mCaretAlpha,Bits(e.mElapsed),e.mMaxChars,e.mShowCaret,e.mEnabled,e.mChanging);
        std::printf("%x %x %x %x ",MAUI_KeyboardFocus()==&e,MAUI_JoystickFocus()==&e,
            Bits(e.GetFontHeight()),Bits(e.GetStringAdvance(text.c_str())));
        Check(e.HasSelection()==(e.mSelectionStart!=e.mSelectionEnd));
        std::printf("[%s|%s]\n",text.c_str(),e.GetSelectedText().c_str());
    }
};
} // namespace maui64
