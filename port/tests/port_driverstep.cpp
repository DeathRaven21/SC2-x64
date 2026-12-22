#include "driverstep_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimDriverConsole.h"
#include "../src/moho/SimSaveDriver.h"
#include "../src/moho/StatValues.h"
extern "C" {
#include <lua.h>
#include <lstate.h>
#include <lgc.h>
}

namespace driverstep {
using namespace Moho;
struct Native : Script, CClientManagerImpl {
    ScriptState vm;
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher publisher{sim};
    CMarshaller send{*this};
    CSimDriver driver{send,Clock};
    SimSaveDriver queue{driver,sim,Clock};

    Native() : CClientManagerImpl(1,1,false) {}
    static std::int64_t Clock() { return ticks; }
    static bool Limit(U current,U baseline,float factor) {
        return LuaCollectionLimit(current,baseline,factor);
    }
    void Begin() {
        gpg::time::gFrequency=Frequency();
        gpg::time::gSecondsPerTick=TickDuration();
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mEntities=&entities;
        sim.mLua=vm.Get();
        Check(!vm.Run(init,"@init"));
        lua_gc(vm.Get(),LUA_GCCOLLECT,1);
        lua_gc(vm.Get(),LUA_GCSTOP,0);
        Check(LuaAllocatedBytes(vm.Get())==G(vm.Get())->totalbytes);
        SetStatValue(*GetFloatStat(EngineStats::Get(),"Sim_Dispatch"),0.f);
    }
    void DispatchBeat(ClientBeat beat) override {
        Check(queue.NextBeat()==beat+1);
        Script::Dispatch(beat);
        if (Pressure()) {
            const auto before=LuaAllocatedBytes(vm.Get());
            Check(!vm.Run(pressure,"@pressure"));
            Check(LuaAllocatedBytes(vm.Get())>=3*before);
            if (trial%64==0) {
                Check(!vm.Run("pile={} for i=1,4096 do pile[i]={i} end","@partial"));
                lua_gc(vm.Get(),LUA_GCSETSTEPMUL,1);
                lua_gc(vm.Get(),LUA_GCSTEP,0);
                Check(G(vm.Get())->gcstate!=GCSpause);
            }
        }
    }
    void SetSpeedLimit(int limit) override { Speed(limit); }
    void Broadcast(const CMessage& m) override { Check(m.Type()==3 && m.Size()==23); }
    void Advance() {
        sim.mPausedBy=Paused()?1:-1;
        sim.mStopped=Stopped();
        SimDriverConsole::DebugDelay=Delay();
        auto delay=[&](U ms) { Check(!queue.FramePending());Wait(ms); };
        if (step%2) {
            queue.SetPhase(SimSaveDriver::Ready);
            SimDriverConsole::Interlocked=false;
            queue.Poll(publisher,delay);
            Check(!queue.FramePending());
            SimDriverConsole::Interlocked=true;
            queue.Poll(publisher,delay);
        } else queue.Step(publisher,delay);
        auto frame=queue.TryTakeFrame();
        Check(frame && frame->mPausedBy==sim.mPausedBy && frame->mStopped==Stopped());
        if (Pressure()) {
            Check(G(vm.Get())->gcstate==GCSpause);
            Check(!vm.Run(verify,"@verify"));
        }
        Check(!lua_gettop(vm.Get()));
    }
    void Status() {
        auto t=queue.Timing();
        auto* stat=EngineStats::Get().GetItem("Sim_Dispatch",false);
        Trace(t.samples.BeginIndex(),t.samples.EndIndex(),t.samples.Maximum(),
              t.over100,t.over500,t.over1000,t.speedLimit,U(stat->mValue.load()));
    }
};
} // namespace driverstep
int main(int argc,char** argv) {
    return driverstep::Cases<driverstep::Native>(argc,argv);
}
