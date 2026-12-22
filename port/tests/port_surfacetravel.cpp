#include "attack_path_host.h"
#include "surface_travel_fixture.h"
#include "../src/moho/PlatoonSurfaceTravel.h"
#include "../src/moho/PlatoonTeleport.h"
#include "../src/moho/PlatoonTransportTask.h"

namespace travel {
using namespace aibrain64;
struct Driver : attackPath::Native {
    Case t;
    Unit& gate=units[4];
    explicit Driver(Case test) : attackPath::Native({81}),t(test) {
        std::memset(grids.cost,0,sizeof(grids.cost));
        if (t.Block()) grids.cost[102*128+110]=255;
        for (int cell=0;cell<16;++cell)
            for (int k=0;k<10;++k) influence.mCells[cell].mObserved[1].mValues[k]=t.Threat(cell,k);
        gate.mVariable.mTransform28.position=cmdr::Vec(t.Device());
        types[4]->mAI.mBeaconRange=t.Range();
        if (t.Gate()) catalog.empty.mSet.Add(36);
        platoon.mFlag12F=t.Initial();
        Run(game.vm,t.Script());
        Check(platoon.Attach(Global(game.L,"p")));
    }
    void Debug() {
        DrawPlatoonCircle(platoon,cmdr::Vec(t.Stop(2)),t.Radius());
        std::printf("[%s] ",Result(game.vm).c_str());
        Check(!lua_gettop(game.L));
        if (!t.n) {
            Run(game.vm,"p.DrawDebugCircle=function() result='failed' error('circle test') end");
            DrawPlatoonCircle(platoon,cmdr::Vec(t.Stop(2)),t.Radius());
            Check(!lua_gettop(game.L) && Result(game.vm)=="failed");
            Run(game.vm,"p.DrawDebugCircle=function() result='continued' end");
            DrawPlatoonCircle(platoon,cmdr::Vec(t.Stop(2)),t.Radius());
            Check(!lua_gettop(game.L) && Result(game.vm)=="continued");
        }
    }
    void Travel() {
        auto& parent=*platoon.mController;
        auto* thread=parent.mThread;
        Check(!TryPlatoonGate(parent,{}));
        std::vector<gpg::Vector3> path;
        for (U i=0;i<t.Size();++i) path.push_back(cmdr::Vec(t.Stop(i)));
        bool used=t.Lift()?TryPlatoonLift(parent,path):TryPlatoonGate(parent,path);
        Value(used);
        auto* top=thread->mTaskTop;
        Check((top!=&parent)==used);
        if (used) {
            auto* task=dynamic_cast<PlatoonTask*>(top);
            Check(task && task->mParentResult==&parent.mResult);
            if (t.Lift()) {
                auto* lift=dynamic_cast<PlatoonTransportTask*>(task);
                Check(lift);
                Show(lift->mGoal);Show(lift->mPickup);Show(lift->mBase);
            } else {
                auto* transfer=dynamic_cast<PlatoonUseTeleportTask*>(task);
                Check(transfer);
                Show(transfer->mGoal);
            }
            Value(platoon.mFlag12F);Value(platoon.mFlag132);
            if (!t.Lift()) {
                auto& transfer=static_cast<PlatoonUseTeleportTask&>(*task);
                Value(transfer.mSquad);Value(transfer.mGate.Get()==&gate);
                gate.mVariable.mUnknown115=true;
            }
            Check(thread->PopTask());
        }
        Value(platoon.mFlag12F);
        Check(!gate.IUnit::mWeakHead);
    }
};
} // namespace travel

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return travel::Cases<travel::Driver>(argc>1?std::atoi(argv[1]):480);
}
