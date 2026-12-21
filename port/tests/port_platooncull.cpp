#include "ai_brain_lua.h"
#include "platoon_cull_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/Unit.h"

namespace platooncull {
using namespace aibrain64;
struct Native : Host {
    EntityDB db;
    CTaskStage stage;
    CUnitCommand command;
    CUnitCommandQueue queues[units];
    Unit actors[units];
    Vm game{*this};
    Army& army=game.army;
    CPlatoon* pool;
    CPlatoon* Make(const char* name) {
        auto* p=army.MakePlatoon("Base",name);
        Check(p!=nullptr);
        p->mFlag12D=false;
        return p;
    }
    Native() {
        game.Initialize(setup);
        game.self.mTaskStages[5]=&stage;
        sim.mEntities=&db;sim.mLua=game.L;
        pool=Make("pool");pool->mUniqueName="ArmyPool";
        pool->AddSquad(SQUADCLASS_Unassigned,"None");
        stage.Tick();
    }
    ~Native() {
        army.Disband("ArmyPool");
        stage.Tick();
        Check(!LinkCount() && !CPlatoon::InstanceCount());
        game.self.mTaskStages[5]=nullptr;
    }
    U LinkCount() {
        U n=0;
        for (auto* p=db.mEntitySets.mNext;p!=&db.mEntitySets;p=p->mNext) ++n;
        return n;
    }
    void Case(U n) {
        aibrain64::Run(game.vm,"result=''");
        auto* group=Make("group");
        if (Named(n)) group->mUniqueName="Test Group";
        group->mFlag12D=Automatic(n);
        for (U i=0;i<Count(n);++i) Make(std::to_string(i).c_str());
        if (!Empty(n)) for (U i=0;i<units;++i) {
            auto& unit=actors[i];
            auto state=State(n,i);
            unit.mConstant.mEntity.value=42+i;unit.mVariable.mUnknown115=state==1;
            unit.mCommandQueue=state==2 ? nullptr : &queues[i];
            queues[i].mCommands.clear();
            if (state!=3) queues[i].mCommands.emplace_back(state==4 ? nullptr : &command);
            group->Assign(unit,ESquadClass(Kind(n,i)));
        }
        stage.Tick();
        std::printf("%u ",U(group->Idle()));
        for (auto* squad:group->mSquads) std::printf("%u",U(squad->Idle()));
        army.CullPlatoons();
        stage.Tick();
        U count=army.mPlatoons.size();
        Check(count==1 || (count==2 && army.mPlatoons[1]==group));
        std::printf(" %u %u %s ",count,LinkCount(),Result(game.vm).c_str());
        for (auto& unit:actors) {
            auto p=unit.mPlatoon;
            std::printf("%u",p==nullptr?0:p==pool?1:p==group?2:3);
        }
        if (count==2) army.Disband(*group);
        for (auto& unit:actors) army.RemoveFromPlatoon(unit);
        for (auto& queue:queues) queue.mCommands.clear();
        stage.Tick();
        Check(LinkCount()==1 && CPlatoon::InstanceCount()==1);
    }
};
} // namespace platooncull
int main(int argc,char** argv) { return platooncull::Run<platooncull::Native>(argc,argv); }
