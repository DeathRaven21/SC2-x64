#include "ai_brain_lua.h"
#include "platoonlife_fixture.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"

namespace platoonlife {
using namespace aibrain64;
struct Native : Host {
    EntityDB db;
    CTaskStage stage;
    RUnitBlueprint bp[3]{{ids[0],&rules},{ids[1],&rules},{ids[2],&rules}};
    Unit units[count];
    Vm game{*this};
    CPlatoon *pool=nullptr,*object=nullptr;
    Native() {
        game.Describe("GetPlatoonUniquelyNamed","GetNumPlatoonsWithAI",true);
        game.Initialize(init);
        game.self.mTaskStages[5]=&stage;
        sim.mEntities=&db;
        sim.mLua=game.L;
        pool=game.army.MakePlatoon("Base","Disabled");
        Check(pool && pool->mController && game.army.mPlatoons.front()==pool);
        pool->mUniqueName="ArmyPool";
        pool->AddSquad(SQUADCLASS_Unassigned,"None");
        Check(pool->Table().Push());
        lua_setglobal(game.L,"pool");
        aibrain64::Run(game.vm,"invalid()");
        for (U j=0;j<count;++j) {
            units[j].mConstant.mEntity.value=Id(j);
            units[j].mConstant.mBlueprint=bp+Kind(j);
            pool->Assign(units[j],SQUADCLASS_Unassigned);
        }
        stage.Tick();
    }
    U LinkCount() {
        auto* head=&db.mEntitySets;
        U n=0;
        for (auto* link=head->mNext;link!=head;link=link->mNext) ++n;
        return n;
    }
    void Create(U i) {
        for (U j=0;j<count;++j) {
            auto& unit=units[j];
            auto state=State(j,i);
            unit.mVariable.mUnknown114=state==1;
            unit.mVariable.mUnknown115=state==2;
            unit.mUnknown1A1=state==3;
        }
        aibrain64::Run(game.vm,"create("+std::to_string(i)+")");
        std::printf("%s ",Result(game.vm).c_str());
        Check(game.army.mPlatoons.size()==2);
        object=game.army.mPlatoons.back();
        Check(object && object->mSim==&sim && object->mArmy==&game.army);
        Check(object->mTemplateName==patterns[i%4]);
        object->mUniqueName="Test Group";
        stage.Tick();
    }
    void Change(const char* name) { object->SetAI(name); }
    void Examine() {
        std::printf("%s/%s ",object->mTemplateName.c_str(),object->mAI.c_str());
        for (auto* squad:object->mSquads) {
            std::printf("%u.%s.",U(squad->Class()),squad->mFormationName.c_str());
            for (auto* e:squad->mMembers) std::printf("%x,",static_cast<Unit*>(e)->GetId().value);
        }
        std::printf(" %u %d %d ",LinkCount(),CPlatoon::InstanceCount(),PlatoonTask::InstanceCount());
    }
    void Finish(U i) {
        aibrain64::Run(game.vm,"finish("+std::to_string(i)+")");
        std::printf("%s ",Result(game.vm).c_str());
        stage.Tick();
        Check(game.army.mPlatoons.size()==1 && game.army.mPlatoons.front()==pool);
        Check(LinkCount()==1 && CPlatoon::InstanceCount()==1 && PlatoonTask::InstanceCount()==1);
        for (auto& u:units) Check(u.mPlatoon==pool);
    }
    void DestroyPool() {
        for (auto& u:units) game.army.RemoveFromPlatoon(u);
        game.army.Disband("ArmYPool");
        stage.Tick();
        Check(game.army.mPlatoons.empty());
        Check(!LinkCount() && !CPlatoon::InstanceCount() && !PlatoonTask::InstanceCount());
        aibrain64::Run(game.vm,"assert(not brain:PlatoonExists(pool)); assert(not brain:MakePlatoon({'a','b'}))");
        // On x86 a mutable table.insert can delete a later entry in the
        // snapshot. Live weak references make this callback safe here.
        auto* first=game.army.MakePlatoon("first","guard");
        first->Assign(units[1],SQUADCLASS_Attack);
        auto* second=game.army.MakePlatoon("second","guard");
        second->mUniqueName="later";
        second->Assign(units[2],SQUADCLASS_Attack);
        aibrain64::Run(game.vm,R"lua(
local old=table.insert
table.insert=function(t,v) brain:DisbandPlatoonUniquelyNamed("later") old(t,v) end
assert(#brain:GetPlatoonsList()==1)
table.insert=old
)lua");
        Check(!units[2].mPlatoon);
        game.army.Disband(*first);
        aibrain64::Run(game.vm,"fallback()");
        stage.Tick();
        Check(game.army.mPlatoons.empty() && !PlatoonTask::InstanceCount());
        // A missing pool leaves no destination for an owned unit. Avoid
        // the stale reference retained by the original in this case.
        auto* last=game.army.MakePlatoon("after pool","none");
        last->Assign(units[0],SQUADCLASS_Attack);
        game.army.Disband(*last);
        stage.Tick();
        Check(!units[0].mPlatoon && game.army.mPlatoons.empty() && !LinkCount());
    }
};
} // namespace platoonlife

int main(int argc,char** argv) {
    return platoonlife::Run<platoonlife::Native>(argc,argv);
}
