#include "ai_brain_lua.h"
#include "aidebugcmd_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/ArmyDebugCommands.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"

namespace aidebugcmd {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Rules : Catalog {
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return empty;
    }
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(key,"STRUCTURE -FACTORY"));
        return empty;
    }
};
struct Native : Host {
    Sample sample;
    Rules data;
    EntityDB db;
    CSimResources deposits;
    AiMarkerUtility markers{&sim};
    CTaskStage stage,tasks;
    Vm game{*this};
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    RUnitBlueprint bp[3]{{"test",&data},{"ucl0002",&data},{"test",&data}};
    Unit units[3];
    CommandUnits selection;
    explicit Native(Sample s) : sample(s) {
        game.Initialize(init);
        sim.mLua=game.L;
        sim.mEntities=&db;
        sim.mRules=&data;
        sim.mGraphs=&markers;
        sim.mResources=&deposits;
        sim.mConsole.mCheatsEnabled=s.i%6!=0;
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        game.self.mTaskStages[5]=&tasks;
        data.empty.mHelper.mRules=&data;
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            Check(u.CScriptObject::Attach(Global(game.L,("u"+std::to_string(j)).c_str())));
            bp[j].mBlueprintOrdinal=j+1;
            u.mConstant.mEntity.value=10+j;
            u.mConstant.mBlueprint=bp+j;
            u.mSim=&sim;u.mArmy=&game.army;
            u.mVariable.mUnknown115=j==2 && s.i%3==0;
            if (j<s.i%4) {
                Entity* e=units+(j+s.i)%3;
                auto& members=selection.mMembers;
                members.InsertRange(members.end(),&e,&e+1);
            }
        }
    }
    ~Native() {
        auto& army=game.army;
        for (auto& u:units) army.RemoveFromPlatoon(u);
        while (!army.mPlatoons.empty()) army.Disband(*army.mPlatoons.front());
        strategy.mBases.clear();strategy.mOwnedBases.clear();
        stage.DestroyThreads();tasks.DestroyThreads();
        game.self.mCommandSpending=nullptr;
        game.self.mTaskStages[4]=game.self.mTaskStages[5]=nullptr;
    }
    void Command(U id,Args args) {
        auto* callback=CSimConCommand::Find(names[id]);
        Check(callback && !callback->mUnrestricted);
        callback->Execute(sim,ConsoleArgs(args.begin(),args.end()),{nullptr,&game.army,&selection});
        for (auto& s:sim.mConsole.mMessages) std::printf("[%s]",s.c_str());
        sim.mConsole.mMessages.clear();
    }
    void Trace() {
        auto* b=strategy.FindBase(sample.BaseName());
        Check(b);
        auto& state=*b->mState;
        Emit(U(state.mUnitCounts.size()));Emit(state.mEngineerCount);
        for (float v:{b->mPosition.x,b->mPosition.y,b->mPosition.z,state.mRadius}) Emit(Bits(v));
        for (auto& u:units) Emit(u.mSkirmishBase==b);
        Emit(U(game.army.mPlatoons.size()));
        for (auto* platoon:game.army.mPlatoons) {
            Emit(platoon->mController->mType);
            for (auto* squad:platoon->mSquads) {
                Emit(squad->Class());
                for (auto* entity:squad->mMembers) Emit(entity->mConstant.mEntity.value);
            }
        }
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        std::printf("[%s]\n",Result(game.vm).c_str());
        Check(!lua_gettop(game.L));
    }
};

// The compact x86 runner cannot unwind C++ exceptions through Lua.
// Exercise the throwing and cleanup paths in the native build.
void ErrorPaths() {
    std::vector<SimArmy*> snapshot;
    try {
        snapshot.reserve(snapshot.max_size()+1);
        Check(false);
    } catch (const std::length_error&) { Check(snapshot.empty()); }
    Native d(Sample{1});
    Run(d.game.vm,"function u1:SetVeterancy() error('veterancy failed') end");
    d.Command(4,{"SetVeterancyLevel","1"});
    Check(!lua_gettop(d.game.L));
    try {
        d.Command(0,{"CreatePlatoon","InvalidTaskForDebugTest"});
        Check(false);
    } catch (const LuaRuntimeError& e) {
        Check(std::strstr(e.what(),"InvalidTaskForDebugTest") && !lua_gettop(d.game.L));
    }
}
} // namespace aidebugcmd

int main(int argc,char** argv) {
    aidebugcmd::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    Moho::SIM_RegisterArmyDebugCommands();
    int result=aidebugcmd::Cases<aidebugcmd::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    aidebugcmd::ErrorPaths();
    return result;
}
