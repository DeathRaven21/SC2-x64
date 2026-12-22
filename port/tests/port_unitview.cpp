#include "userlist_native.h"
#include "unitview_fixture.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "UserFrame.h"

namespace userlist {
struct UnitView : Native {
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    std::unique_ptr<UserFrameReceiver> frame;
    UnitView() {
        orders.entities.clear();
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,128,128);
        SimFrame initial;
        for (U id:{12,13}) initial.mNewUnits.emplace_back().mEntity.mEntity={id};
        initial.mNewEntities.emplace_back().mEntity={20};
        frame->Apply(initial);
        Check(!frame->GetTransform(units[0]));
    }
    void Test(U i) {
        Preview f{i};
        SimFrame change;
        auto& patch=change.mUpdates.mEntities.emplace_back();
        patch.mId={12};
        patch.mData.mUnknown114=f.Building();
        static_assert(sizeof(VTransform)==7*sizeof(float));
        f.Pose(&patch.mData.mTransform28);
        frame->Apply(change);
        auto& unit=*frame->FindUnit({12});
        unit.mIdleFactoryType=f.Factory();
        unit.mUnitVariable.mUnknown78[1]=f.Text();
        unit.mUnitVariable.mUnknownD4[1]={f.Guard()};
        auto* pose=frame->GetTransform(unit);
        Check(pose==&frame->Entries().at(12).data.mTransform28);
        auto* entity=unit.GuardTarget(orders.entities);
        f.Report(pose,entity?entity->mId.value:~0u,unit.TransportLoad(),unit.IsIdleFactoryType(),
                 unit.IsBeingBuilt(),unit.GetDevText().c_str());
        // RegisterReflection owns the static instance. This independent
        // descriptor exercises destruction of the two optional arrays.
        BlueprintType<UserUnit> type("UserUnit",".?AVUserUnit@Moho@@",nullptr);
        if (i&1) type.mBases.resize(2);
        if (i&2) type.mFields.resize(1);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    Moho::UserUnit::RegisterReflection();
    return userlist::Run<userlist::UnitView>(argc,argv);
}
