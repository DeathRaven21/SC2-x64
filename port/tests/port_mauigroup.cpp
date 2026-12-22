#include "mauiframe_native.h"
#include "mauigroup_fixture.h"
#include "../src/moho/MauiGroup.h"

namespace mauitest {
struct Native : FrameRoot {
    Native() { MAUI_RegisterGroupMethods(vm.Get()); }
    void Direct() {
        CMauiGroup manual(Global("manual"));
        Check(!manual.mParent);
        Run("assert(moho.control_methods.GetName(manual)=='group')");
        Run("assert(not pcall(InternalCreateGroup,{},false))");
    }
    void Verify() {
        auto* group=dynamic_cast<CMauiGroup*>(frame->Next(frame.get()));
        Check(group);
        auto ref=group->GetDerivedObjectRef();
        Check(ref.mType==group->GetClass() && ref.mObj==group);
        Check(std::strcmp(ref.mType->GetName(),"CMauiGroup")==0);
        Target target;
        geometry={};
        group->Draw(target,0);
        Check(!geometry.count);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::GroupCases<mauitest::Native>(argc,argv); }
