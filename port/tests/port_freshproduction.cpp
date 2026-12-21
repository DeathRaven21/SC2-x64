#include "freshplay_native.h"

namespace freshproduction {
static CUnitCommandQueue* Submit(CMarshaller& send,Sim&,Unit* builder,RUnitBlueprint*,RUnitBlueprint* product,const Plan& d) {
    BVIntSet selected;
    selected.Add(builder->GetId().value);
    SUnitCommand order(UNITCOMMAND_BuildFactory);
    order.mId=d.order;
    order.mBlueprint=product;
    send.IssueCommand(selected,order,true,false);
    return builder->mCommandQueue;
}
} // namespace freshproduction

int main(int argc,char** argv) {
    using namespace freshproduction;
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    Cases(argc,argv,[](const Plan& d) { Test(d,Submit); });
}
