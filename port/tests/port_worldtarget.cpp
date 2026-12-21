#include "worldview_native.h"
#include "worldtarget_fixture.h"

namespace worldselect {
struct TargetQuery : Native {
    using Native::Native;
    void Query(const TargetPlan& p) {
        for (U i=0;i<3;++i) {
            auto& u=units[i];
            auto* bp=u.mBlueprint->AsUnit();
            bp->mAir.mCanFly=p.fly[i];
            bp->mTransport.mStorageSize=4;bp->mTransport.mStorageSlots=p.slots;
            u.mLayer=ELayer(p.layers[i]);u.mFlags=p.flags[i];
            u.mBeingBuilt=p.building[i];
            u.mUnitVariable.mFlags68[1]=p.force[i];
        }
        auto* t=p.target<3?units+p.target:nullptr;
        Show(world.HasAttacker(t));
        Show(world.CanBoard(t));
        Show(world.CanPickUp(t));
        Show(world.AllFactories());
        Show(world.OnlyTarget(t));
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::targetRecords);
    catalog.Publish();
    worldselect::Targets<worldselect::TargetQuery>(catalog.rules.get(),argc>1?std::atoi(argv[1]):4096);
}
