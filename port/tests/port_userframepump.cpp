#include "userframepump_fixture.h"
#include "ClientManager.h"
#include "CommandDB.h"
#include "EntityDB.h"
#include "ResearchDB.h"
#include "driver_app.h"
#include "GameRules.h"
#include "ScriptState.h"
#include "SimSaveDriver.h"
#include "StatValues.h"
#include "UserFrame.h"
#include "UserFramePump.h"
#include "UserFrameTiming.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace pump {
using namespace Moho;
struct Player : Calls {
    struct Manager : CClientManagerImpl {
        Calls& owner;
        explicit Manager(Calls& p) : CClientManagerImpl(0,0,false),owner(p) {}
        int EffectiveGameSpeed() const override { return owner.Speed(); }
    } manager{*this};
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    ScriptState ui,shared;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserUnit widget;
    WorldOrderServices services;
    UserWorldView world{orders};
    UserWorldInput input{world,services,widget};
    struct Rules final : RRuleGameRules {
        Player& owner;
        explicit Rules(Player& p) : owner(p) {}
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        void UpdateState(lua_State* L) override {
            Check(L==owner.ui.Get() && !owner.pending && !owner.speedChanges);
            ++owner.updates;
        }
    } rules{*this};
    std::unique_ptr<UserFrameReceiver> frames;
    struct Trace : CTask {
        Player& owner;
        explicit Trace(Player& p) : CTask(nullptr),owner(p) {}
        int Execute() override {
            auto& view=*owner.frames;
            auto* stat=EngineStats::Get().GetItem("Sync_Count",false);
            Check(stat!=nullptr && stat->mType==STAT_TYPE_INT);
            owner.Stage(view.tick,view.tickComplete,view.fraction,stat->mValue);
            return 1;
        }
    } trace{*this};
    CTaskStage tasks;
    std::unique_ptr<UserFramePump> pump;
    Player() {
        view.lua=ui.Get();
        orders.rules=&rules;
        frames=std::make_unique<UserFrameReceiver>(orders,128,128);
        pump=std::make_unique<UserFramePump>(orders,*frames,tasks,shared.Get());
        LiveQueue();
        tasks.NewThread(&trace,false);
    }
    void LiveQueue() {
        Sim sim;
        EntityDB entities;
        CCommandDB commands{&sim};
        CResearchCmdDB research{&sim};
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        SimFramePublisher publisher{sim};
        SimSaveDriver queue{driver,sim};
        drivertest::App app;
        sim.mTick=0;
        queue.PublishFrame(publisher);
        sim.mTick=1;
        sim.mTickComplete=true;
        queue.PublishFrame(publisher);
        sim.mTick=2;
        sim.mTickComplete=true;
        queue.PublishFrame(publisher);
        Check(pump->Advance(0,queue,app)==2);
        Check(frames->tick==1 && frames->tickComplete && frames->fraction==0);
        Check(queue.FramePending() && queue.PresentedBeat()==1);
        Check(pump->Delay()>0);
        Begin(10);
        Check(pump->Advance(.125f,queue,app)==1);
        Check(frames->tick==2 && !queue.FramePending() && queue.PresentedBeat()==2);
        Check(frames->fraction==.25f && updates==1);
    }
    void Advance(U i) {
        Begin(i);
        frames->tick=t.Start();
        frames->fraction=t.Fraction();
        frames->tickComplete=t.Complete();
        input.pad.thirdBlock=t.Held();
        UserFrameTiming::runFree=t.RunFree();
        if (i%97==4) {
            for (auto* vm:{&ui,&shared}) {
                lua_gc(vm->Get(),LUA_GCSTOP,0);
                Check(!vm->Run(allocate,"@pressure"));
                Check(LuaAllocatedBytes(vm->Get())>=262144);
            }
        }
        UserFramePump::Source source{
            [&] { Check(updates==1);return Pending(); },
            [&] {
                auto frame=std::make_unique<SimFrame>();
                frame->mTick=t.Tick(taken);
                frame->mTickComplete=t.Finished(taken);
                frame->mBeat=++taken;
                return frame;
            }
        };
        auto count=pump->Advance(t.Elapsed(),source);
        Check(count==taken);
        Summary(LuaAllocatedBytes(ui.Get())<262144,LuaAllocatedBytes(shared.Get())<262144);
    }
};
} // namespace pump
int main(int argc,char** argv) { return pump::Run<pump::Player>(argc,argv); }
