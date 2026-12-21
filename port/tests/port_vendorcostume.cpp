#include "vendorcostume_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandList.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/CostumeBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCostumes.h"
#include "../src/moho/VendorBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace vendorcostume {
using namespace Moho;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    std::unique_ptr<RVendorCostumeItemBlueprint> items[6];
    REntityCostumeSetBlueprint red{"red",this},blue{"blue",this},empty{"empty",this};
    EntityCategory categories[3];
    Rules() {
        for (U j=0;j<6;++j) {
            items[j]=std::make_unique<RVendorCostumeItemBlueprint>("item",this);
            items[j]->mCostumeSet=setNames[j];
        }
        red.mCostumes={{"",{"RED"},{"BLOCK"},{}}};
        blue.mCostumes={{"",{"BLUE"},{},{}},{"",{"BLOCK"},{},{}}};
        for (U j=0;j<limit;++j) {
            if (0x55u>>j&1) categories[0].mSet.Add(32+j);
            if (0x66u>>j&1) categories[1].mSet.Add(32+j);
            if (0x12u>>j&1) categories[2].mSet.Add(32+j);
        }
    }
    RVendorCostumeItemBlueprint* FindVendorCostumeItem(const RResId& id) override {
        auto n=Item(id.mName.c_str());
        return n<0 ? nullptr:items[n].get();
    }
    REntityCostumeSetBlueprint* FindCostumeSet(const RResId& id) override {
        auto n=Set(id.mName.c_str());
        return n<0 ? nullptr:n==0 ? &red:n==1 ? &blue:&empty;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        U bits=BitsFor(name);
        return categories[bits==0x55u ? 0:bits==0x66u ? 1:2];
    }
};
struct Dispatch final : IAiCommandILDispatch {
    U index=0;
    void Wake() override { std::printf("W%u;",index); }
    void DetachAll() override { std::abort(); }
};
struct Native {
    ScriptState vm;
    Rules rules;
    Sim sim;
    CommandTaskActions actions;
    Unit store{&sim};
    std::unique_ptr<RUnitBlueprint> blueprints[limit];
    Unit actors[limit];
    std::unique_ptr<UnitCostumes> managers[limit];
    CUnitCommandIL queues[limit];
    CommandUnits members;
    Dispatch wakes[limit];
    CCommandDB db{&sim};
    Native() {
        CScriptObject::Register(vm.Get());
        sim.mLua=vm.Get();
        sim.mRules=&rules;
        sim.mCommandManager=&db;
    }
    void Play(const Trial& t) {
        for (U j=0;j<t.Count();++j) {
            auto& u=actors[j];
            auto& bp=blueprints[j];
            bp=std::make_unique<RUnitBlueprint>("owner",&rules);
            bp->mBlueprintOrdinal=32+j;
            u.mSim=&sim;
            u.mConstant.mBlueprint=bp.get();
            u.mConstant.mEntity.value=t.Id(j);
            managers[j]=std::make_unique<UnitCostumes>(u);
            queues[j].mUnit=&u;
            if (t.Costumes(j)) u.mCostumes=managers[j].get();
            wakes[j].index=j;u.mDispatchIL=wakes+j;
            if (t.Queue(j)) u.mCommandIL=queues+j;
            members.Insert(&u);
        }
        UnitVendor vendor{&store,nullptr};
        bool used=actions.VendCostumes(vendor,members,t.items);
        std::printf(" %u/%u ",unsigned(used),U(db.mCommands.size()));
        CUnitCommand* c=nullptr;
        for (auto& q:queues) {
            std::printf("%u",U(q.mCommands.size()));
            if (!q.mCommands.empty()) {
                auto* value=q.mCommands.front().Get();
                Check(!c || c==value);c=value;
            }
        }
        if (c) {
            std::printf(" %u ",U(c->mVariable.mType));
            for (auto* entity:c->mUnits.mMembers) std::printf("%u,",entity->mConstant.mEntity.value);
            auto* L=vm.Get();
            lua_settop(L,0);
            Check(c->mData.Push());
            lua_setglobal(L,"issued");
            Check(!vm.Run(summary,"@vendorcostume"));
            lua_getglobal(L,"result");
            std::printf(" %s",lua_tostring(L,-1));
            lua_pop(L,1);
            delete c;
        }
        Check(db.mCommands.empty());
    }
};
} // namespace vendorcostume
int main(int argc,char** argv) { return vendorcostume::Run<vendorcostume::Native>(argc,argv); }
