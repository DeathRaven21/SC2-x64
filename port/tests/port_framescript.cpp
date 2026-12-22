#include "ai_brain_lua.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimDriverInput.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/DebugDraw.h"
#include "framescript_fixture.h"

namespace framescript {
using namespace Moho;
struct Side final : SimArmy {
    Sim* sim=nullptr;
    CEconomy economy;
    CArmyStats stats;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    CArmyStats* GetStats() override { return &stats; }
};
struct Native {
    ScriptState vm;
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher publisher{sim};
    STIMap map{16,16};
    std::shared_ptr<const HeightMap> heights=map.SharedHeights();
    std::shared_ptr<ISimResources> resources=std::make_shared<CSimResources>(),retained=resources;
    std::shared_ptr<draw::DebugDraw> current=std::make_shared<draw::DebugDraw>();
    std::shared_ptr<draw::DebugDraw> pending=std::make_shared<draw::DebugDraw>();
    SimControlState& state=SIM_Control(sim);
    Side side;
    explicit Native(bool withArmy) {
        side.sim=&sim;
        if (withArmy) sim.mArmies.push_back(&side);
        aibrain64::Run(vm,init);
        sim.mLua=vm.Get();
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mMap=&map;
        sim.mResources=resources.get();
        state.mFrameResources=resources;
        sim.mCurrentRequest=current;
        state.players.resize(3);
    }
    void Trial(Sample q) {
        aibrain64::Run(vm,q.Script());
        sim.mTick=int(q.Tick());
        state.mStatsArmy=int(q.i%3)-1;
        side.stats.Set("Unit_Kills",int(q.Number(6)));
        sim.mPausedBy=q.Paused();
        sim.mConsole.mCheatsEnabled=q.i&1;
        sim.mTickComplete=q.i%2;
        sim.mOthersEjected=q.i%3==0;
        state.mEliminatedStats=q.i%5==0;
        state.mVictoryStats=q.i%7==0;
        for (U j=0;j<3;++j) state.players[j]={9+j,q.Pauses(j)};
        for (U j=0;j<q.Requests();++j) sim.mConsole.mRequesters.push_back(q.Number(j));
        if (q.i&2) sim.mPendingRequest=pending;
        for (U j=0;j<q.Discrepancies();++j) {
            auto& d=state.discrepancies.emplace_back();
            for (U k=0;k<4;++k) {
                d.local[k]=q.Number(j*10+k);
                d.remote[k]=q.Number(j*10+k+4);
            }
            d.beat=q.Number(j*10+8);d.sender=q.Number(j*10+9);
        }
        for (U j=0;j<q.Count();++j) {
            U word=q.Number(j);
            std::memcpy(&state.mCameraShakes.emplace_back().mRadius,&word,4);
            sim.mProjectileCameras.emplace_back().launcher={q.Number(j+1)};
            sim.mNewLights.emplace_back().id=q.Number(j+2);
            sim.mRemovedLights.push_back(q.Number(j+3));
            sim.mConsole.mMessages.push_back(q.Message(j));
        }
        {
            auto frame=publisher.Publish(InputSnapshot{});
            Check(lua_gettop(vm.Get())==int(q.FailReset()));
            Show(U(lua_gettop(vm.Get())));
            if (q.FailReset()) lua_pop(vm.Get(),1);
            Wire(frame.mSync);
            std::printf("%s ",aibrain64::Result(vm).c_str());
            Show(U(frame.mNewArmies.size()));
            Show(U(frame.mUpdates.mArmies.size()));
            Show(frame.mBeat);Show(U(frame.mTick));Show(frame.mTickComplete);Show(U(frame.mPausedBy));
            Show(frame.mEliminatedStats);Show(frame.mVictoryStats);Show(frame.mStopped);
            Show(sim.mBeat);Show(sim.mTickComplete);Show(sim.mStopped);Show(U(sim.mConsole.mRequesters.size()));
            Check(!sim.mPendingRequest);
            Show(frame.mHeights==heights);Show(U(heights.use_count()));
            Show(frame.mResources==resources);Show(U(resources.use_count()));
            Show(frame.mCurrentRequest==current);Show(U(current.use_count()));
            Show(frame.mPendingRequest==pending);Show(U(pending.use_count()));
            Check(state.discrepancies.empty() && state.mCameraShakes.empty() && sim.mProjectileCameras.empty());
            Check(sim.mNewLights.empty() && sim.mRemovedLights.empty() && sim.mConsole.mMessages.empty());
            Show(U(frame.mDiscrepancies.size()));
            for (auto& d:frame.mDiscrepancies) {
                for (U x:d.local) Show(x);
                for (U x:d.remote) Show(x);
                Show(d.beat);Show(d.sender);
            }
            for (U j=0;j<q.Count();++j) {
                U word;
                std::memcpy(&word,&frame.mCameraShakes.at(j).mRadius,4);
                Show(word);
                Show(frame.mProjectileCameras.at(j).launcher.value);
                Show(frame.mNewLights.at(j).id);
                Show(frame.mRemovedLights.at(j));
                std::printf("%s ",frame.mMessages.at(j).c_str());
            }
        }
        Show(U(heights.use_count()));Show(U(resources.use_count()));
        Show(U(current.use_count()));Show(U(pending.use_count()));
    }
};
} // namespace framescript
int main(int argc,char** argv) {
    return framescript::Cases<framescript::Native>(argc,argv);
}
