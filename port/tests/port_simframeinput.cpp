#include "ai_brain_lua.h"
#include "simframeinput_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimDriverInput.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SimFrame.h"

namespace simframeinput {
using namespace Moho;
struct Side final : SimArmy {
    Sim* sim=nullptr;
    CEconomy economy;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    ScriptState vm;
    Sim sim;
    Side side[armies];
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher frames{sim};
    Entity entity{&sim};
    Native() {
        aibrain64::Run(vm,init);
        sim.mLua=vm.Get();
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mEntities=&entities;
        for (U j=0;j<armies;++j) {
            auto& a=side[j];
            a.sim=&sim;
            a.mConstant.mIndex=j;
            for (U k=0;k<armies;++k) a.mVariable.mSets[ALLIANCE_Ally].Add(k);
            sim.mArmies.push_back(&a);
        }
        entity.mConstant.mEntity={0x400001};
        Check(entities.Index(entity));
        entity.mDirty.Unlink();
    }
    ~Native() {
        struct Errors : LuaCallObserver {
            unsigned seen=0;
            void OnError(const char* method,const char*) noexcept override {
                Check(!std::strcmp(method,"NoteFocusArmyChanged"));++seen;
            }
        } errors;
        aibrain64::Run(vm,"function NoteFocusArmyChanged() error('focus') end");
        sim.mFocusArmy=0;
        InputSnapshot input;
        input.mFocusArmy=1;
        auto frame=frames.Publish(input);
        Check(errors.seen==1 && !lua_gettop(vm.Get()) && frame.mFocusArmy==1);
        entities.Unindex(entity);
    }
    void Trial(Sample s) {
        aibrain64::Run(vm,"result=''");
        for (U j=0;j<armies;++j) {
            side[j].mVariable.mPersonality=s.Human(j)?"hUMAN":"AI";
            side[j].mVariable.mUnknown160=s.Out(j);
        }
        sim.mFocusArmy=U(s.Old());
        sim.mPreviousFocusArmy=U(s.Viewer());
        InputSnapshot input;
        input.mFocusArmy=s.Focus();
        input.mFlag14=s.Flag();
        for (U k=0;k<s.Selection();++k) input.mSelection.Add(7+131*k);
        auto frame=frames.Publish(input);
        auto& state=SIM_Control(sim);
        Check(frame.mFocusArmy==sim.mFocusArmy && !lua_gettop(vm.Get()));
        Report(U(frame.mUpdates.mEntities.size()),frame.mFocusArmy,sim.mPreviousFocusArmy,
               state.mInputFlag,U(state.mSelection.Count()),aibrain64::Result(vm));
    }
};
} // namespace simframeinput
int main(int argc,char** argv) {
    return simframeinput::Cases<simframeinput::Native>(argc,argv);
}
