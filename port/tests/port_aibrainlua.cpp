#include "ai_brain_lua.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ScriptEvent.h"
#include "aibrainlua_fixture.h"

namespace aibrainlua {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    RUnitBlueprint bp[4]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules}};
    Native() {
        game.Describe("GetCurrentUnits","IsOpponentAIRunning",true);
        game.Initialize(init);
        Sim isolated;
        Check(SIM_RunOpponentAI(sim));
        SIM_RunOpponentAI(sim)=false;
        Check(SIM_RunOpponentAI(isolated) && !SIM_RunOpponentAI(sim));
        auto* item=game.army.stats.GetItem("Units_Active");
        for (unsigned i=0;i<4;++i) {
            bp[i].mBlueprintOrdinal=int(34+i);
            item->mByBlueprint.emplace(bp+i,float(i+1)*.75f);
        }
        PutCategory(game.L,rules,"even",{34,36});
        PutCategory(game.L,rules,"odd",{35,37});
        auto ref=game.self.GetDerivedObjectRef();
        Check(CAiBrain::FromRef(ref)==&game.self);
        Check(ref.mType==game.self.GetClass() && ref.mType->mSize==sizeof(CAiBrain));
        Check(ref.mType->mVersion==2 && ref.mType->mBases.size()==1 && ref.mType->mFields.empty());
        Check(!std::strcmp(ref.mType->GetName(),"CAiBrain"));
        lua_register(game.L,"requireBrain",[](lua_State* L){ CAiBrain::Require(L,1); return 0; });
        aibrain64::Run(game.vm,"wrong={} num=1.25");
        CScriptEvent::RegisterReflection();
        {
            CScriptEvent wrong;
            Check(wrong.Attach(Global(game.L,"wrong")));
            aibrain64::Run(game.vm,failures[0]);
            aibrain64::Run(game.vm,failures[1]);
        }
        aibrain64::Run(game.vm,failures[2]);
        for (const char* name:{"num","brain","wrong","missing"}) {
            lua_getglobal(game.L,name);
            Check(LuaArgument(game.L,1).IsNumber()==(!std::strcmp(name,"num")));
            Check(!LuaArgument(game.L,2).IsNumber());
            lua_pop(game.L,1);
        }
    }
    void Step(unsigned i) {
        const char* argv[]{"fixture","/NoAI"};
        args=CommandLine(1+(i%4==0),argv);
        game.army.mConstant.mIndex=i%17-1;
        game.army.mVariable.mFaction=i%5;
        SIM_RunOpponentAI(sim)=i%3!=1;
        game.self.mPersonality=i%3 ? &game.other : nullptr;
        game.enemy.brain=i%4 ? &game.other : nullptr;
        rules.reply=i%5 ? bp : nullptr;
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s [%s] [%s] [%s] %d %d\n",i,Result(game.vm).c_str(),
                    game.self.mCurrentPlan.c_str(),game.self.mVictoryCondition.c_str(),
                    rules.lookup.c_str(),rules.calls,rules.finds);
    }
};
} // namespace aibrainlua
int main(int argc,char** argv) {
    return aibrainlua::Run<aibrainlua::Native>(argc,argv);
}
