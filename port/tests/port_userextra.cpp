#include "userlist_native.h"
#include "userextra_fixture.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrderLua.h"
#include "ConstructionCargo.h"
#include "UserWorldInput.h"

namespace userlist {
struct Extra : Native {
    struct Rules final : RRuleGameRules {
        EntityCategory allowed;
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        const EntityCategory& LookupCategory(const char* name) const override {
            if (!std::strcmp(name,"SELECTABLE")) return allowed;
            return RRuleGameRules::LookupCategory(name);
        }
    } rules;
    std::unique_ptr<RUnitBlueprint> bp[3];
    LuaInitGroups orderGroups;
    UserOrderLuaBindings orderBindings{orderGroups,orders};
    WorldOrderServices services;
    UserWorldView world{orders};
    UserWorldInput input{world,services,units[0]};
    Extra() {
        orders.rules=&rules;
        for (U j=0;j<3;++j) {
            bp[j]=std::make_unique<RUnitBlueprint>("test"+std::to_string(j),&rules);
            units[j].mBlueprint=bp[j].get();
        }
        orderGroups.user.Apply(ui.Get());
        Check(!ui.Run(extraInit,"@mode"));
    }
    void Summary() {
        U mask=0;
        for (U j=0;j<3;++j) if (services.cargo.count(units+j)) mask|=1u<<j;
        std::printf("%u/%u ",mask,orders.selectionCount);
    }
    void Test(U i) {
        Choice f{i};
        rules.allowed=EntityCategory{};
        for (U j=0;j<3;++j) {
            if (f.Allowed()&(1u<<j)) rules.allowed.Add(*bp[j]);
            units[j].mDead=f.Dead(j);
            units[j].mUnitVariable.mUnknown20=std::uint64_t(f.Disabled(j))<<34;
        }
        Session(f.Active());
        if (!f.Active()) {
            Submit(passengerAbsent);
            Summary();
            return;
        }
        Submit(normalSelect);
        Submit(passengerSelect);
        Summary();
        Submit(passengerClear);
        Summary();
        Moho::ui::construction::RemovePassenger(ui.Get(),services,units+1);
        Submit("count(AddToSessionExtraSelectList(c))");
        Moho::ui::construction::ClearPassengers(ui.Get(),services);
        Submit("count(ClearSessionExtraSelectList())");
        {
            UserUnit expired;
            Moho::ui::construction::SelectPassenger(ui.Get(),services,&expired);
        }
        Submit(i&1 ? "count(ClearSessionExtraSelectList())" :
                     "count(RemoveFromSessionExtraSelectList(c))");
        Summary();
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Extra>(argc,argv); }
