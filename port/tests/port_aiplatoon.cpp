#include "ai_brain_lua.h"
#include "aiplatoon_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/Unit.h"

namespace aiplatoon {
using namespace aibrain64;
struct Native : Host {
    EntityDB db;
    Vm game{*this};
    Unit units[size];
    CPlatoon p[count];

    Native() {
        sim.mEntities=&db;
        sim.mLua=game.L;
        game.Describe("GetPlatoonUniquelyNamed","GetNumPlatoonsWithAI",true);
        game.Initialize(init);
        for (U j=0;j<size;++j) {
            Check(units[j].CScriptObject::Attach(Global(game.L,UnitVar(j).c_str())));
            units[j].mConstant.mEntity.value=Id(j);
        }
        for (U j=0;j<count;++j) {
            auto& group=p[j];
            group.mArmy=&game.army;
            group.mSim=&sim;
            group.mUniqueName=Name(j);
            group.mAI=Behavior(j);
            group.mTemplateName=Pattern(j);
            game.army.mPlatoons.push_back(&group);
            Check(group.Attach(Global(game.L,Var(j).c_str())));
            Check(CPlatoon::FromRef(group.GetDerivedObjectRef())==&group);
        }
        p[0].AddSquad(SQUADCLASS_Unassigned,"None");
        for (auto& unit:units) p[0].Assign(unit,SQUADCLASS_Unassigned);
        {
            CPlatoon expired;
            Check(expired.Attach(Global(game.L,"expired")));
        }
        aibrain64::Run(game.vm,R"lua(
local ok,s=pcall(brain.PlatoonExists,brain,{})
assert(not ok and string.find(s,"Expected a game object.",1,true))
ok,s=pcall(brain.PlatoonExists,brain,brain)
assert(not ok and string.find(s,"Incorrect type of game object.",1,true))
ok,s=pcall(brain.AssignUnitsToPlatoon,brain,p0,{},"Guard")
assert(not ok and string.find(s,"expects a formation",1,true))
ok,s=pcall(brain.AssignUnitsToPlatoon,brain,expired,{},"Guard",nil)
assert(not ok and string.find(s,"Game object has been destroyed",1,true))
)lua");
    }
    void Trial(U i) {
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%s ",Result(game.vm).c_str());
        auto* head=&db.mEntitySets;
        U links=0;
        for (auto* link=head->mNext;link!=head;link=link->mNext) ++links;
        Print(links);
        for (auto& unit:units) Print(unit.mPlatoon ? 1+U(unit.mPlatoon-p):0);
        for (auto& group:p)
            for (auto* s:group.mSquads) {
                std::printf("%x:%s.",U(s->mClass),s->mFormationName.c_str());
                for (auto* member:s->mMembers) Print(static_cast<Unit*>(member)->GetId().value);
            }
        std::puts("");
    }
};
} // namespace aiplatoon

int main(int argc,char** argv) {
    return aiplatoon::Run<aiplatoon::Native>(argc,argv);
}
