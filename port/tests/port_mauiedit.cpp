#include "mauiedit_native.h"
#include "mauiedit_fixture.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Sink : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        if (dump) std::puts(s.c_str());
    }
};
struct Native : maui64::Edit {
    void Style(U i) {
        auto& e=*edit;
        Check(e.mNeedsFrameUpdate && e.mForeground==~0u && e.mBackground==0xff000000u);
        e.mDropShadow=i&1;
        e.mForeground=i+1;
        e.mShowBackground=false;
        e.SetBackgroundColor(i+2);
        e.mHighlightForeground=i+3;
        e.mHighlightBackground=i+4;
        e.mShowCaret=i&1;
        e.SetCaretColor(0xf0112233);
        Check(e.mShowBackground && e.mCaretColor==0x112233);
        e.SetCaretCycle((i%13)*.125f,i*13,i*37);
        for (U j=0;j<5;++j) {
            e.OnFrame(.125f+j*.035f);
            std::printf("alpha %x\n",e.mCaretAlpha);
        }
        dump=true;
        e.Dump();
        dump=false;
    }
    void Focus(U i) {
        auto& e=*edit;
        e.EnableInput(i&1);
        e.AcquireFocus();
        e.AcquireJoystickFocus();
        Trace();
        e.OnLoseKeyboardFocus();
        e.OnLoseJoystickFocus();
        e.EnableInput(true);
        e.AcquireFocus();
        e.AcquireFocus();
        e.AbandonKeyboardFocus();
        e.AcquireJoystickFocus();
        e.AbandonJoystickFocus();
    }
    void Move(U i) {
        edit->MoveLeft(i%5);
        edit->MoveRight(i%3);
        edit->SelectLeft(i%7);
        edit->SelectRight(i%6);
    }
    void Char(U c) { edit->Insert(wchar_t(c)); }
    void Back(U i) {
        edit->SelectLeft(i%4);
        if (i%3==0) edit->DeleteSelection(i&1);
        if (i%5==0) edit->ClearSelection();
        edit->DeleteChar(i&1);
    }
    void End() {
        // The original's 0x990daf can read outside the string when the
        // first character is near the end. Check our bounded suffix.
        edit->SetFont({});
        edit->SetText("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        Check(edit->mFirst==23 && edit->mVisible==3);
        edit->SetFont({});
        Check(edit->mFirst==23 && edit->mVisible==3);
        edit->ShowStarting(25);
        Check(edit->mVisible==1);
        edit->ShowStarting(26);
        Check(!edit->mVisible);
        edit->ShowStarting(0);
        edit->SetText(u8"0123456789éüä");
        edit->ShowStarting(11);
        Check(edit->mVisible==2);
        Edit::End();
    }
    void Font(U i) { edit->SetFont(i%2 ? CD3DFont::Get(16,"Arial"):CD3DFont::Ptr{}); }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::EditCases<mauitest::Native>(argc,argv);
}
