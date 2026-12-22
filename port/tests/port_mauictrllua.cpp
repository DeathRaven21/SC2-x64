#include "mauicontrol_native.h"
#include "mauictrllua_fixture.h"
#include "../src/moho/MauiControlLua.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    MauiControlLua owner{vm.Get()};
    CMauiControl* items[4]{};
    void Build() {
        for (U i=0;i<4;++i) {
            char key[]{char('a'+i),0};
            auto& c=MauiControlLua::Get(vm.Get()).Create<CMauiControl>(
                Global(key),i?items[i==3?1:0]:nullptr,key);
            if (!i) c.mRootFrame=&c;
            items[i]=&c;
        }
    }
    void Trace() {
        auto& c=*items[1];
        std::printf(" %08x/%08x/%08x",Bits(c.mRotation),Bits(c.mRotationX),Bits(c.mRotationY));
        for (auto* p:items)
            std::printf(" %08x/%08x/%08x",Bits(p->mAlpha),Bits(p->mFadeAlpha),p->mColor);
    }
    void Collect() { owner.Collect(); }
};
} // namespace mauitest

int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
