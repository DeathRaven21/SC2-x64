#include "mauicontrol_native.h"
#include "mauicapture_fixture.h"
#include "../src/moho/MauiInputCapture.h"
#include <memory>

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    MauiCaptureStack& stack=MAUI_InputCaptures();
    std::unique_ptr<CMauiControl> controls[3];
    Native() {
        for (auto& c:controls) {
            Run("item={}");
            c=std::make_unique<CMauiControl>(Global("item"));
        }
    }
    CMauiControl* Control(U id) { return id?controls[id-1].get():nullptr; }
    U Id(CScriptObject* c) {
        for (U id=0;id<=3;++id) if (c==Control(id)) return id;
        std::abort();
    }
    void Weak() {
        using Link=MauiCaptureStack::Link;
        auto* one=Control(1);
        Link a(one);
        auto b=std::make_unique<Link>(a);
        {
            Link c(a);
            Check(one->mWeakHead==&c && c.mNext==b.get() && b->mNext==&a);
            b.reset();
            Check(c.mNext==&a);
        }
        Check(one->mWeakHead==&a);
        Link c(Control(2));
        a=c;
        Check(!one->mWeakHead && Control(2)->mWeakHead==&a);
    }
    U Size() { return U(stack.Entries().size()); }
    U Capacity() { return U(stack.Entries().capacity()); }
    bool Any() { return stack.Any(); }
    void Add(U id) { stack.Add(Control(id)); }
    void Insert(U i,U id) { stack.Insert(i,Control(id)); }
    void Erase(U i,U count) { stack.Erase(i,count); }
    void Remove(U id) { stack.Remove(Control(id)); }
    U Current() { return Id(stack.Current()); }
    void Clear() { stack.Clear(); }
    U Owner(U i) { return Id(stack.Entries()[i].Get()); }
    void Chain(U id) {
        U n=0;
        auto* c=Control(id);
        for (auto* link=c->mWeakHead;link;link=link->mNext) {
            U i=0;
            while (i<Size() && &stack.Entries()[i]!=link) ++i;
            Check(i<Size() && link->mOwner==&c->mWeakHead && ++n<=Size());
            std::printf("%u,",i);
        }
    }
    ~Native() {
        // A second expired index past the shortened range would cause the
        // original copy loop to walk past its allocation. Exercise it here.
        Add(1);Add(0);Add(0);
        Check(Current()==1 && Size()==1);
        Clear();
        Add(0);Add(0);Add(0);
        Check(!Current() && !Any());
        Add(1);Add(3);
        controls[2].reset();
        Check(Current()==1);
        Clear();
        Check(!Control(1)->mWeakHead);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::CaptureCases<mauitest::Native>(argc,argv); }
