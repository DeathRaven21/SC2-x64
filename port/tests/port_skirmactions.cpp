#include "ai_brain_lua.h"
#include "skirmactions_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandList.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmactions {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    EntityCategory factories;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"EXPERIMENTALFACTORY"));
        return factories;
    }
};
struct Native {
    struct WakeCounter : IAiCommandILDispatch {
        U wakes=0;
        void Wake() override { ++wakes; }
        void DetachAll() override { std::abort(); }
    } counter;
    Trial trial;
    ScriptState vm;
    Data data;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishResourceManager local{sim};
    AiSkirmishBase initial;
    RAiSkirmishResponseBlueprint response{"response",&data};
    AiSkirmishResponse action;
    std::vector<std::unique_ptr<RAbilityBlueprint>> abilities;
    std::vector<std::unique_ptr<RUnitBlueprint>> blueprints;
    Unit actors[count];
    CUnitCommandIL queues[count];
    CCommandDB db{&sim};
    explicit Native(Trial t) : trial(t) {
        CScriptObject::Register(vm.Get());
        sim.mTick=8;
        sim.mLua=vm.Get();
        sim.mRules=&data;
        sim.mCommandManager=&db;
        Run(vm,init);
        Run(vm,"setup("+std::to_string(t.i)+")");
        Check(brain.Attach(Global(vm.Get(),"brain")));
        // The first script object attachment can leave the registry miss.
        Check(lua_gettop(vm.Get())<=1);
        lua_settop(vm.Get(),0);
        brain.mCommandSpending=&strategy;
        action.mBrain=&brain;
        action.mBlueprint=&response;
        strategy.mBases["INITIAL"]=&initial;
        initial.mResources=&local;
        for (auto* res:{strategy.mResources.get(),&local}) for (auto kind:{ECON_ENERGY,ECON_MASS})
            for (auto key:{ESKIRMISHRES_Defense,ESKIRMISHRES_LandUnits}) res->AddType(key,kind,0,19);
        data.factories.mHelper.mRules=&data;
        data.factories.mSet.Add(37);
        for (U j=0;j<count;++j) {
            auto& actor=actors[j];
            queues[j].mUnit=&actor;
            actor.mSim=&sim;
            actor.mDispatchIL=&counter;
            actor.mCommandIL=t.Queue(j) ? queues+j:nullptr;
            actor.mConstant.mEntity.value=500+j;
            actor.mVariable.mUnknown115=t.Dead(j);
            auto& bp=blueprints.emplace_back(std::make_unique<RUnitBlueprint>("factory",&data));
            actor.mConstant.mBlueprint=bp.get();
            bp->mBlueprintOrdinal=t.Ordinal(j);
            auto& ability=abilities.emplace_back(std::make_unique<RAbilityBlueprint>("test",&data));
            ability->mResourceId.mName=t.Ability(j);
            ability->mCooldown=1;
            actor.mUnitVariable.mAbilities.resize(1);
            auto& info=actor.mUnitVariable.mAbilities[0];
            info.mBlueprint=ability.get();
            info.mEnabled=t.Enabled(j);
            info.mState=EAbilityStateType(t.State(j));
            info.mCooldownTick=t.Cooldown(j)?0:-1;
            initial.mState->mFactories->mUnits.Insert(&actor);
        }
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    void Apply(U kind,const char* key) {
        response.mResponseType=ESkirmishResponseType(kind);
        response.mAnnounceResponse=trial.i%23==11;
        if (key) *response.mResponseData=Global(vm.Get(),key);
        action.Apply();
        Check(lua_gettop(vm.Get())==0);
    }
    void Dump() {
        std::printf("%s ",Result(vm).c_str());
        Value(strategy.mFlags.size()); Value(strategy.TestFlag(trial.Flag()));
        for (auto* res:{strategy.mResources.get(),&local}) for (auto r:{ECON_ENERGY,ECON_MASS})
            for (auto key:{ESKIRMISHRES_Defense,ESKIRMISHRES_LandUnits}) {
                auto& budget=*res->mBudgets.at(r);
                Value(Bits(budget.mPercent.at(key))); Value(Bits(budget.mCaps.at(key)));
            }
        Value(counter.wakes); Value(sim.mCommandSequence); Value(db.mCommands.size());
        for (auto& q:queues) {
            Value(q.mCommands.size());
            if (q.mCommands.empty()) continue;
            auto* c=q.mCommands[0].Get();
            Value(c->mConstant.mId); Value(c->mVariable.mType);
            Check(c->mData.Push());
            lua_setglobal(vm.Get(),"issued");
            Run(vm,"assert(issued.AbilityId=='halfbake')");
            delete c;
        }
        Check(db.mCommands.empty());
    }
};
} // namespace skirmactions

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    gpg::SER_RunHelpers();
    skirmactions::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return skirmactions::Cases<skirmactions::Native>(argc,argv);
}
