#include "../src/moho/CommandEdits.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "recheckbuild_fixture.h"

namespace recheck {
using namespace Moho;
struct Native {
    struct Rules : RRuleGameRules {
        std::unique_ptr<RUnitBlueprint> blue[nblue];
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
        RBlueprint* AtOrdinal(int index) const override {
            Check(unsigned(index)<nblue);
            Number(index);
            return blue[index].get();
        }
    } rules;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    Sim sim;
    Unit actor{&sim};
    CUnitCommand commands[count];
    CUnitCommandQueue queue{&actor};
    static void Init() {}
    void InitCategory(EntityCategory& category,U mask) {
        category.mHelper.mRules=&rules;
        for (U i=0;i<nblue;++i) if (mask&(1u<<i)) category.mSet.Add(i);
    }
    Native(const Trial& t) {
        for (U i=0;i<nblue;++i) {
            auto& b=rules.blue[i];
            b=std::make_unique<RUnitBlueprint>(Name(i),&rules);
            b->mBlueprintOrdinal=int(i);
            if (t.seed[i]) b->mGeneral.mSeedUnit.mName=Name(t.seed[i],true);
            if (t.next[i]) b->mGeneral.mUpgradesTo.mName=Name(t.next[i],true);
            InitCategory(b->mEconomy.mBuildable,t.masks[i]);
        }
        actor.mArmy=&army;actor.mCommandQueue=&queue;
        actor.mConstant.mEntity={1};
        actor.mConstant.mBlueprint=rules.blue[0].get();
        InitCategory(army.mVariable.mCategories[0],t.allowed);
        InitCategory(actor.GetAttributes().mCategory,t.blocked);
        for (U i=0;i<count;++i) {
            auto& c=commands[i];
            c.mConstant.mId=int(i+100);
            c.mConstant.mBlueprint=rules.blue[t.bp[i]].get();
            c.mVariable.mType=EUnitCommandType(t.types[i]);
            c.mVariable.mUnknown64=1;
            AttachCommand(c,&actor,queue.mCommands);
            c.mDirty=false;
        }
        queue.ResetDirty();
    }
    void Run(const Trial& t) {
        if (t.cancel) DecreaseCommandCount(commands,1);
        else RecheckBuildQueue(queue);
        Number(queue.Dirty());Number(actor.mVariable.mUnknown116);
        for (auto& c:commands) {
            Number(c.mDirty);Number(U(c.mUnits.mMembers.size()));
        }
        for (auto& c:queue.mCommands) Number(c.Get()->mConstant.mId);
    }
};
} // namespace recheck
int main(int argc,char** argv) {
    return recheck::Cases<recheck::Native>(argc>1?std::atoi(argv[1]):1024);
}
