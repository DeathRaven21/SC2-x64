#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/DebugCommandQueue.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "debugcmdqueue_fixture.h"
#include "gpg/Log.h"

namespace debugcmdqueue {
using namespace Moho;
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Agent final : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    struct Navigator final : IAiNavigator {
        EAiNavigatorStatus value{};
        EAiNavigatorStatus GetStatus() const override { return value; }
        void AbortMove(bool) override { std::abort(); }
        void SetSpeedThroughGoal(bool) override { std::abort(); }
        bool GetSpeedThroughGoal() const override { std::abort(); }
    } navigator;
    Sim sim;
    RUnitBlueprint bp;
    Unit unit{&sim};
    CUnitMotion motion;
    CUnitCommand commands[7];
    CUnitCommandQueue queue{&unit};

    explicit Native(const Case& c) : bp(c.name,&spec) {
        SIM_RegisterVariables();
        static_cast<TSimConVar<bool>*>(CSimConCommand::Find("ShowUnitSnapToGround"))->Get(sim)=c.ground;
        sim.mDebugUnit.Set(&unit);
        agent.mUnknown28=c.move;
        navigator.value=EAiNavigatorStatus(c.status);
        bp.mSizeX=c.sizeX;
        bp.mSizeZ=c.sizeZ;
        unit.mConstant.mBlueprint=&bp;
        unit.mCommandQueue=&queue;
        unit.mUnitMotion=&motion;
        unit.mNavigationAgent=c.agent ? &agent:nullptr;
        unit.mNavigator=&navigator;
        motion.mGroundNormal=c.normal;
        unit.mVariable.mTransform28={{c.rotation[0],c.rotation[1],c.rotation[2],c.rotation[3]},c.position};
        for (U j=0;j<c.count;++j) {
            commands[j].mVariable.mType=EUnitCommandType(c.type[j]);
            commands[j].mTarget=SCommandTarget(c.targets[j]);
            queue.mCommands.emplace_back(commands+j);
        }
    }
    ~Native() { queue.mCommands.clear(); }
    void Draw() {
        Check(sim.mDebugUnit.Get()==&unit);
        PrintDebugCommandQueue(*sim.mDebugUnit.Get());
        auto& out=sim.PendingDraw();
        for (auto& p:out.screenText) Screen(p.origin,p.text.c_str(),p.height,p.color);
        for (auto& p:out.lines) floats::Print(p);
        std::puts("");
    }
};
} // namespace debugcmdqueue

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    struct TestTarget final : gpg::LogTarget {
        void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
            std::printf("%d %s\n",category,text.c_str());
        }
    } target;
    gpg::GetLogBuffer()->AddTarget(&target);
    Moho::Sim sim;
    {
        Moho::Unit unit{&sim};
        sim.mDebugUnit.Set(&unit);
        Moho::PrintDebugCommandQueue(unit);
    }
    debugcmdqueue::Check(!sim.mDebugUnit.Get() && !sim.mPendingRequest);
    gpg::GetLogBuffer()->RemoveTarget(&target);
    return debugcmdqueue::Run<debugcmdqueue::Native>(argc,argv);
}
