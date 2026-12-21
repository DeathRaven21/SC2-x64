#include "armyorders_fixture.h"
#include "ability_runtime.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace armyorders {
using namespace Moho;
struct Rules : RRuleGameRules {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ordinal++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RAbilityBlueprint bp[3]{{"alpha",this},{"beta/path",this},{"empty",this}};
    RAbilityBlueprint* FindAbility(const RResId& id) override {
        U k=Lookup(id.mName);
        return k<3?&bp[k]:nullptr;
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    modifiers::Army army;
    Sim& sim=army.sim;
    Unit units[7];
    SimulationCommandSink sink{sim};
    explicit Native(const Sample& d) {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@armyorders"));
        sim.mRules=&rules;sim.mLua=L;sim.mTick=d.tick;
        for (U i=0;i<3;++i) {
            rules.bp[i].mScriptModule=paths[i];
            rules.bp[i].mInitiallyEnabled=(d.enabled>>i)&1;
        }
        for (U i=0;i<7;++i) {
            units[i].mSim=&sim;units[i].mConstant.mEntity.value=d.id[i];
            Check(units[i].CScriptObject::Attach(Global(actors[i])));
        }
        lua_settop(L,0); // First LuaRefMetatable miss, as in scripttask32::Attach.
        army.mUnitSets.resize(d.sets);
        for (U i=0;i<d.sets;++i) {
            auto& members=army.mUnitSets[i].mMembers;
            members.resize(d.size[i],nullptr);
            for (U j=0;j<d.size[i];++j) members[j]=&units[d.member[i][j]];
        }
    }
    LuaObject Global(const char* name) {
        lua_getglobal(L,name);
        LuaObject value(L,-1);
        lua_pop(L,1);return value;
    }
    void Add(U slot,U id) { army.AddAbility(slots[slot],Global(settings[id])); }
    void Find(U slot) {
        auto* item=army.FindAbilitySlot(slots[slot]);
        Show(item?U(item-army.mVariable.mAbilities.data()):~0u);
    }
    void ShowSlots() {
        auto& items=army.mVariable.mAbilities;
        Show(U(items.size()));
        for (auto& item:items) {
            Show(item.mBlueprint->mBlueprintOrdinal);Show(item.mActivationTick);Show(item.mCooldownTick);
            Show(item.mState);Show(item.mEnabled);Show(item.mActivated);
            Show(item.mRemainingUses);Show(item.mMaxUses);
        }
    }
    void Issue(U type,U sender,U who,U target,U id) {
        sim.mConsole.mSender=sender;
        sink.IssueArmyCommand({EArmyCommandType(type),who,target,Global(calls[id])});
        Check(!lua_gettop(L));
        for (auto& unit:units) Check(!unit.IUnit::mWeakHead);
    }
    void Finish() {
        lua_getglobal(L,"result");std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace armyorders

int main(int argc,char** argv) {
    return armyorders::Cases<armyorders::Native>(argc,argv);
}
