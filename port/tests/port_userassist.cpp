#include "userlist_native.h"
#include "userassist_fixture.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"

namespace userlist {
struct Assistance : Native {
    struct Rules final : RRuleGameRules {
        EntityCategory stages,pods;
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        const EntityCategory& LookupCategory(const char* name) const override {
            if (!std::strcmp(name,"PODSTAGINGPLATFORM")) return stages;
            if (!std::strcmp(name,"POD")) return pods;
            return RRuleGameRules::LookupCategory(name);
        }
    } rules;
    std::unique_ptr<RUnitBlueprint> bp[3];
    UserArmy sides[2];
    std::unique_ptr<UserFrameReceiver> frame;
    Assistance() {
        orders.entities.clear();
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,128,128);
        frame->Player().armies={sides,sides+1};
        for (U j=0;j<3;++j) {
            bp[j]=std::make_unique<RUnitBlueprint>("pod"+std::to_string(j),&rules);
            units[j].mBlueprint=bp[j].get();
        }
    }
    void Test(U i) {
        Pods f{i};
        SpatialTreeEntry entry[3];
        rules.stages=rules.pods=EntityCategory{};
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mId={12+j+(f.Owner(j)<<20)};
            unit.mBeingBuilt=f.Building(j);
            unit.mDead=f.Dead(j);
            unit.mBuilder.Set(f.Builder(j)<3?units+f.Builder(j):nullptr);
            if (f.Stage()&(1u<<j)) rules.stages.Add(*bp[j]);
            if (f.Drones()&(1u<<j)) rules.pods.Add(*bp[j]);
            gpg::Vector3 point{f.Location(j),2,32};
            entry[j].Attach(frame->Scene(),&unit,0x100|f.Owner(j),{point,point});
        }
        view.army=f.Focus();
        view.frames=f.Active()?frame.get():nullptr;
        Submit(assistScript);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Assistance>(argc,argv); }
