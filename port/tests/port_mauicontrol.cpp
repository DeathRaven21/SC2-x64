#include "mauicontrol_native.h"
#include "mauicontrol_fixture.h"
#include <memory>
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& s,const std::vector<std::string>&,int) override {
        if (category==1) TraceLog(s);
    }
};
struct Native : maui64::State {
    Log log;
    std::unique_ptr<CMauiControl> controls[4];
    CMauiControl& At(U i) { return *controls[i]; }
    U Id(CMauiControl* p) {
        for (U i=0;i<4;++i) if (p==controls[i].get()) return i+1;
        return 0;
    }
    void Build(U n) {
        for (U i=0;i<4;++i) {
            char key[]{char('a'+i),0};
            controls[i]=std::make_unique<CMauiControl>(Global(key),i?&At(i==3?1:0):nullptr,key);
            auto& c=At(i);
            if (!i) {
                c.mRootFrame=&c;
                c.mRenderPass=17;
                c.mHidden=n&1;
            }
            Check(c.mRenderPass==17 && c.mRootFrame==&At(0));
            c.mCachedDepth=float(int((i+n)%3)-1);
            c.mUsingRepeater=n&(1u<<(i+4));
            c.OnInit();
            c.mDirty=false;
        }
    }
    void Focus(U n) {
        auto axis=EMauiScrollAxis(n&1);
        At(0).Dump();
        At(1).Dump();
        std::printf(" %d",At(1).IsScrollable(axis));
        for (auto x:At(1).GetScrollValues(axis)) std::printf(" %08x",Bits(x));
        At(1).ScrollLines(axis,-1.25f);
        At(1).ScrollPages(axis,2.5f);
        At(1).ScrollSetTop(axis,-2.5f);
        At(1).AcquireKeyboardFocus(n&1);
        At(2).AcquireKeyboardFocus(n&2);
        At(1).AbandonKeyboardFocus();
        Check(MAUI_KeyboardFocus()==&At(2) && MAUI_BlocksKeyDown()==bool(n&2));
        At(2).AbandonKeyboardFocus();
        Check(!MAUI_KeyboardFocus() && MAUI_BlocksKeyDown());
        At(3).AcquireJoystickFocus();
        At(3).OnLoseJoystickFocus();
        At(3).AbandonJoystickFocus();
        Check(MAUI_JoystickFocus()==&At(1));
        At(1).AbandonJoystickFocus();
        At(0).AbandonJoystickFocus();
        Check(!MAUI_JoystickFocus());
    }
    void Dump() {
        auto* p=&At(0);
        for (;p;p=p->Next(&At(0))) {
            const U flags=p->IsHidden()|p->IsHitTestDisabled()<<1|p->mDirty<<2|
                p->mDestroyed<<3|Id(p->mParent)<<4;
            Trace(p->GetName().c_str(),flags,p->mColor,p->mCachedDepth);
        }
    }
    void Change(U n,float alpha,float fade) {
        At(0).SetHidden(n&8);
        At(1).SetHitTestDisabled(n&16,n&32);
        At(3).SetParent(&At((n&64)?2:1));
        At(1).SetName("renamed");
        At(2).SetFadeAlpha(fade);
        At(2).SetAlpha(alpha);
        At(3).SetAlpha(alpha);
        At(3).SetFadeAlpha(fade);
        Dump();
        At(1).OnKeyboardFocusChange();
        At(2).OnLoseKeyboardFocus();
        At(0).OnFrame(.125f);
        At(0).MigrateRepeater(At(3));
        At(3).Dispatch(MauiEvent{});
    }
    U Pick(float x,float y) { return Id(At(0).Pick(x,y)); }
    void End(U n) {
        if (n&128) At(1).ClearChildren();
        At(0).Destroy();
        for (auto& p:controls) Check(p->mDestroyed && !p->mParent && p->mChildren.empty());
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    return mauitest::Cases<mauitest::Native>(argc,argv);
}
