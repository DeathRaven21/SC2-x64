#include "mauicontrol_native.h"
#include "../src/moho/MauiKeyCode.h"
#include "gpg/RType.h"
#include "mauikey_fixture.h"

namespace mauikey {
using namespace Moho;
struct Native : maui64::State {
    Trace trace;
    MauiKeyInput host;
    CMauiControl control;
    LuaObject Empty() {
        Run("keyControl={}");
        return Global("keyControl");
    }
    Native():control(Empty()) {
        host.keyState=[this](int key){return trace.Read(key);};
        host.Bind(vm.Get());
    }
    ~Native() { MAUI_SetKeyboardFocus(nullptr,true); }
    void Describe(std::vector<std::string>& names) {
        auto* t=static_cast<gpg::REnumType*>(gpg::RTYPE_Of<EMauiKeyCode>());
        Check(t && t->IsEnumType()==t && t->mSize==4);
        std::printf("%s %s",t->GetName(),t->mPrefix);
        for (auto& pair:t->mEnums) {
            names.emplace_back(pair.mName);
            std::printf(" %d=%s",pair.mValue,pair.mName);
        }
        std::puts("");
        EMauiKeyCode code=MKEY_SHIFT;
        for (auto* p:{&code,static_cast<EMauiKeyCode*>(nullptr)}) {
            auto ref=gpg::REF_Make(p);
            Check(ref.mType==t && ref.mObj==p);
        }
    }
    void Configure(const Sample& t) {
        host.foreground=t.foreground;
        host.windows.clear();
        for (U i=0;i<t.count;++i) host.windows.push_back({2*i+1,2*i+2});
        MAUI_SetKeyboardFocus(t.keyboard?&control:nullptr,t.blocking);
        host.textEntry=t.text;
    }
    void Direct(int k) {
        bool translated;
        int vk=KeycodeMauiToMSW(k,translated);
        std::printf("%d %d %d %d %d %d",k,vk,translated,KeycodeMSWToMaui(k),
                    host.IsForeground(),host.IsKeyDown(k));
    }
};
} // namespace mauikey
int main(int argc,char** argv) { return mauikey::Run<mauikey::Native>(argc,argv); }
