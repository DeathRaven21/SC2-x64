#include "mauiedit_native.h"
#include "mauieditlua_fixture.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/MauiEditLua.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    MauiControlLua owner{vm.Get()};
    CMauiControl* root=nullptr;
    Native() { MAUI_RegisterEditMethods(vm.Get()); }
    void Build() {
        root=&owner.Create<CMauiControl>(Global("root"));
        root->mRootFrame=root;
        Run("assert(not pcall(moho.edit_methods.GetText,{}))");
        Run("assert(not pcall(moho.edit_methods.GetText,root))");
    }
    void Trace() {
        Check(root->mChildren.size()==1);
        auto& e=dynamic_cast<CMauiEdit&>(*root->mChildren.front());
        Check(e.mWindows==owner.WindowServices());
        Style(e.mMinAlpha,e.mMaxAlpha,Bits(e.mCycleSeconds),e.mDropShadow);
    }
    void End() {
        root->Destroy();
        owner.Collect();
        Run("assert(not pcall(moho.edit_methods.GetText,view))");
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::LuaEditCases<mauitest::Native>(argc,argv); }
