#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "simconsole_fixture.h"
#include <stdexcept>

namespace simcon {
using namespace Moho;
static const char* names[count]={
    "AI_RunOpponentAI",
    "AI_DebugArmyIndex",
    "AI_RenderDebugAttackVectors",
    "AI_RenderDebugPlayableRect",
    "AI_DebugPathGraphs",
    "AI_DebugPathGraphs_Type",
    "AI_DebugCollision",
    "AI_DebugPlatoons",
    "AI_DebugIgnorePlayableRect",
    "gpnav_DebugPaths",
    "gpnav_FailDumps",
    "ai_InstaBuild",
    "ai_FreeBuild",
    "NeedRefuelThresholdRatio",
    "NeedRepairThresholdRatio",
    "gpnav_ShowCostField",
    "gpnav_ShowFlowField",
    "gpnav_ShowAgentIds",
    "gpnav_ShowHGrid",
    "gpnav_ShowPathWork",
    "gpnav_ShowGroups",
    "NoDamage",
    "tree_AccelFactor",
    "tree_SpringFactor",
    "tree_DampFactor",
    "tree_UprootFactor",
    "ShowRaisedPlatforms",
    "ShowUnitSnapToGround",
    "ren_ShowAnimTreeState",
    "RandomElevationOffset",
    "AirLookAheadMult",
    "ShowAirHeight",
    "dbg_BombDropZone",
    "path_ArmyBudget",
    "imap_debug",
    "imap_debug_grid",
    "imap_debug_grid_type",
    "imap_debug_grid_army",
    "gpnav_Stats",
    "sim_TestVarBool",
    "sim_TestVar",
    "sim_TestVarUByte",
    "sim_TestVarFloat",
    "sim_TestVarStr",
    "path_BackgroundUpdate",
    "path_BackgroundBudget",
    "sim_ChecksumPeriod",
    "sim_SyncLogCount",
    "EnableQuickResearch",
    "AI_NeuralCutoffAir",
    "AI_NeuralRethinkTimeAir",
    "AI_AnnounceNeuralAirWeights",
    "AI_NeuralFriendMultAir",
    "AI_NeuralCutoff",
    "AI_AnnounceNeuralWeights",
    "AI_NeuralRethinkTime",
    "AI_NeuralUseRandom",
    "AI_NeuralFriendMult",
    "AI_NeuralCutoffNaval",
    "AI_NeuralRethinkTimeNaval",
    "AI_AnnounceNeuralNavalWeights",
    "AI_NeuralFriendMultNaval",
    "ai_debug_expansion",
    "ai_debug_attackpaths",
    "AI_NeuralNetDebug",
    "ai_debug_econ",
    "ai_debug_recon",
    "ai_debug_enemypicker",
    "ai_debug_distress",
};
static std::unique_ptr<CSimConCommand> extra[4];
struct Native {
    Sim sim;
    SimConsoleState& state=sim.mConsole;
    Native() { state.mNames={"alpha","a player with a long name"}; }
    static void Init() {
        Check(!CSimConCommand::Find("missing"));
        SIM_RegisterVariables();
        SIM_RegisterVariables();
    }
    static void AddExtra() {
        extra[0]=std::make_unique<TSimConVar<bool>>("LocalBool",true,true);
        extra[1]=std::make_unique<TSimConVar<int>>("LocalInt",true,-5);
        extra[2]=std::make_unique<TSimConVar<float>>("LocalFloat",false,1.75f);
        extra[3]=std::make_unique<CSimConFunc>("SimCall",true,
            [](Sim&,const ConsoleArgs& args,SimCommandArgs ctx) {
                Callback(U(std::uintptr_t(ctx.position)),U(std::uintptr_t(ctx.army)),
                         U(std::uintptr_t(ctx.units)),args);
            });
        Check(!extra[3]->AsVariable() && CSimConCommand::Find("sIMCaLL")==extra[3].get());
    }
    static void RemoveExtra() {
        for (auto& item:extra) item.reset();
        Check(!CSimConCommand::Find("SimCall"));
    }
    static void Finish() {
        // An exception from a callback must leave the parser able to run
        // the following command. This is native-only exception coverage.
        Sim s;
        s.mConsole.mCheatsEnabled=true;
        CSimConFunc fail("fail",false,[](Sim&,const ConsoleArgs&,SimCommandArgs) {
            throw std::runtime_error("command callback");
        });
        SIM_ExecuteCommand(s,"fail; AI_RunOpponentAI off");
        Check(!SIM_RunOpponentAI(s) && s.mConsole.mMessages.size()==2);
        Check(s.mConsole.mMessages[1]=="error running sim console command fail; AI_RunOpponentAI off: command callback");
        TSimConVar<int> x("dupe",true,1);
        {
            TSimConVar<int> y("Dupe",true,2);
            Check(CSimConCommand::Find("dupe")==&y);
        }
        Check(!CSimConCommand::Find("dupe"));
        TSimConVarInstance<bool> b("flag",true);
        TSimConVarInstance<int> i("word",-740);
        Dump(b);Dump(i);
    }
    static void Dump(CSimConVarInstanceBase& v) {
        auto ref=v.Ref();
        Check(ref.mObj==v.Value() && ref.mType);
        Output(ref.mType->GetName());
        if (ref.mType==gpg::RTYPE_Of<std::string>()) Output(static_cast<std::string*>(ref.mObj)->c_str());
        else {
            U word=0;
            Check(ref.mType->mSize<=4);
            std::memcpy(&word,ref.mObj,ref.mType->mSize);
            Number(word);
        }
    }
    void Catalog() {
        for (U i=0;i<count;++i) {
            auto* c=CSimConCommand::Find(names[i]);
            Check(c && c->AsVariable() && c->AsVariable()->mIndex==i);
            Output(c->mName.c_str());
            Number(c->mUnrestricted);
            auto& value=c->AsVariable()->Instance(sim);
            Check(&value==&c->AsVariable()->Instance(sim));
            if (!i) Check(&SIM_RunOpponentAI(sim)==value.Value());
            Dump(value);
        }
        std::puts("");
    }
    void Run(const char* text,U i) {
        state.mSender=i%4<2?i%2:0xff;
        state.mCheatsEnabled=(i/5)%2;
        // Opaque identities for this forwarding-only callback. The simcommand
        // test supplies actual position, army and unit set objects.
        SIM_ExecuteCommand(sim,text,{reinterpret_cast<const gpg::Vector3*>(std::uintptr_t(i)),
                                     reinterpret_cast<SimArmy*>(std::uintptr_t(~i)),
                                     reinterpret_cast<CommandUnits*>(std::uintptr_t(i*7))});
    }
    void Trace() {
        Number(unsigned(state.mValues.size()));
        for (U i:{0u,1u,4u,39u,40u,41u,42u,43u,count,count+1,count+2}) {
            auto* obj=i<state.mValues.size()?state.mValues[i].get():nullptr;
            if (obj) Dump(*obj);else std::putchar('.');
        }
        for (auto p:state.mRequesters) Number(p);
        for (auto& v:state.mMessages) Output(v.c_str());
        state.mMessages.clear();
        U digest[4];sim.mSync.Final(digest);
        for (auto x:digest) Number(x);
    }
};
struct Handler final : IConOutputHandler {
    void Output(const char* s) override { simcon::Output(s); }
};
} // namespace simcon

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    simcon::Handler output;
    Moho::AddConsoleOutputHandler(output);
    return simcon::Cases<simcon::Native>(argc>1?std::atoi(argv[1]):512);
}
