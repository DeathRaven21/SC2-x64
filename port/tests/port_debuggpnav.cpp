#include "../src/moho/AiNavigator.h"
#include "../src/moho/Camera.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/DebugGpNav.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationConsole.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "blueprint_types.h"
#include "debuggpnav_fixture.h"

namespace debuggpnav {
using namespace Moho;
SOCellPos Pos(Cell c) { return {c.x,c.z}; }
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Navigator final : IAiNavigator {
        EAiNavigatorStatus GetStatus() const override { return EAiNavigatorStatus(2); }
        void AbortMove(bool) override { std::abort(); }
        void SetSpeedThroughGoal(bool) override { std::abort(); }
        bool GetSpeedThroughGoal() const override { std::abort(); }
    } navigator;
    Sim sim;
    HeightMap heights{8,8};
    STIMap map{heights};
    draw::Camera camera;
    PathGrid costs,arrows;
    NavigationManager manager;
    NavigationPaths separate{manager};
    std::shared_ptr<NavigationGroup> groups[2];
    NavigationAgent* agents[2]{};
    std::shared_ptr<PlannedRoute> route;
    RUnitBlueprint bp{"navunit",&spec};
    Unit unit{&sim};
    CUnitCommandQueue queue{&unit};
    static void Init() {
        RegisterGpNavOverlay();
        using T=RDebugGpNav;
        auto* t=static_cast<RDebugOverlayClass*>(bptest::Describe<T>());
        bptest::CheckObject(t,gpg::RTYPE_Of<RDebugOverlayClass>());
        bptest::Constructors<T>();
        auto ref=gpg::REF_MakeDynamic(static_cast<T*>(nullptr));
        Check(!ref.mObj && ref.mType==t);
        auto place=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(t->mFuncs[3]);
        Check(place(&ref,nullptr)==&ref && !ref.mObj && ref.mType==t);
        std::printf("%s|%s\n",t->Label(),t->Help());
    }
    explicit Native(const Case& c) : costs{8,8,{},c.costs},arrows{8,8,{},c.arrows} {
        sim.mGroupPlanner=&manager;
        auto& paths=c.n%2 ? separate:manager.Paths();
        sim.mPathGrids=&paths.Grids();
        sim.mMap=&map;
        sim.mDebugCamera=&camera;
        SimConsoleCommands::Get().context.cursor=c.cursor;
        c.Terrain(heights);
        map.SetWater(true,c.water);
        camera.scaled={0,0,0,c.depth};
        camera.world.planes.resize(0,{});
        camera.world.Rebuild();
        SIM_RegisterVariables();
        const char* names[]{"gpnav_DebugPaths","gpnav_ShowCostField","gpnav_ShowFlowField",
                            "gpnav_ShowAgentIds","gpnav_ShowHGrid","gpnav_ShowPathWork","gpnav_ShowGroups"};
        for (U i=0;i<7;++i)
            static_cast<TSimConVar<bool>*>(CSimConCommand::Find(names[i]))->Get(sim)=c.enabled[i];
        if (c.showUnit) {
            unit.mConstant.mBlueprint=&bp;
            unit.mCommandQueue=&queue;
            unit.mNavigator=&navigator;
            sim.mDebugUnit.Set(&unit);
        }
        paths.CreateCosts(PMT_Land_Small_Water_Surface,8,8);
        route=paths.Create(PMT_Land_Small_Water_Surface,{2.3f,4.75f},0);
        auto& state=route->State();
        state.mCosts=&costs;
        state.mPreviousDirections=c.flow ? &arrows:nullptr;
        state.mDirections=c.published ? &arrows:nullptr;
        state.mRequested=Pos(c.requested);
        state.mGoalCell=Pos(c.goal);
        state.mFlags18=c.n%3==1 ? 0x41:0;
        state.mRemainingTicks=B(c.n%4);
        state.mEstimate=int(c.n)*3+1;
        state.mSolverId=c.n+8;
        for (U i=0;i<c.Starts();++i)
            state.mStarts[12-i]={{std::int16_t(4+i),std::int16_t(2+i)},std::uint16_t(i%2==0 ? 0xffff:68)};
        for (U i=0;i<2;++i) {
            groups[i]=manager.CreateGroup().lock();
            auto& g=*groups[i];
            g.mLeaderPosition={1.5f+i,2.25f+i};
            g.mLeaderCell=i || !c.PrevCell() ? SOCellPos{3,2}:SOCellPos{-1,-1};
            g.mState.mPreviousCell=c.HasGroupCell() ? SOCellPos{1,4}:SOCellPos{-1,-1};
            g.mForwardPoint={3.f+i,5.f+i};
            g.mState.mHeading=c.heading;
            g.mState.mGoalCell=c.hasGoal ? Pos(c.goal):SOCellPos{-1,-1};
            g.mPlacementFlags=c.placement;
            auto& a=manager.CreateAgent({c.position.x+i,c.position.z},{0,1});
            agents[i]=&a;
            a.mRadius=c.Radius(i);
            if (i || c.grouped) {
                a.JoinGroup(groups[0]);
                auto& slot=groups[0]->mState.mSlots[a.mSteering.mGroupIndex];
                slot.mUnknown14.x=i ? 1.f:-1.f;
                slot.mPrevious={2.3f+i,1.2f+i};
                slot.mGoal={-4.7f+i,6.5f+i};
                slot.mUnknown2C=.75f+i;
                slot.mFlags35=B((i+c.n)%3!=0);
            }
            if (c.HasGrid()) manager.ChangeAgentLayer(a,0);
        }
        auto& g=*groups[0];
        auto& a=*agents[0];
        g.mLeader=c.leader ? &a:nullptr;
        if (c.hasGroupPath) g.mState.mRoute=route;
        g.mState.mUnknown76=c.Slots();
        auto& selection=NavigationDebugCommands::Get();
        selection.manager=&manager;
        selection.debugAgent=c.selected ? a.mAgentId:0;
        a.mTag=c.tag;
        a.mSteering.mMaxSpeed=c.maxSpeed;
        a.mSteering.mSpeed=c.speed;
        a.mMotionFlags=c.ignore;
        a.mFlags=c.flags;
        a.mDirection={.33f,-.47f};
        a.mFacingX=.56f;a.mFacingZ=.92f;
        a.mGoalCell=c.hasGoal ? Pos(c.goal):SOCellPos{-1,-1};
        a.mSteering.mDistanceSquared=c.distance;
        a.mCosts=c.hasCost ? &costs:nullptr;
        if (c.hasAgentPath) a.mRoutes[c.n%2]=route;
        unit.mNavigationAgent=&a;
    }
    ~Native() {
        auto& selection=NavigationDebugCommands::Get();
        selection.manager=nullptr;
        selection.debugAgent=0;
        groups[0]->mState.mRoute.reset();
        agents[0]->mRoutes[0].reset();
        agents[0]->mRoutes[1].reset();
        route->State().mSolverId=0;
    }
    void Draw() {
        auto ref=gpg::RTYPE_Of<RDebugGpNav>()->NewRef();
        auto* listener=static_cast<RDebugOverlay*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RDebugOverlay>()).mObj);
        Check(listener && listener->Empty());
        listener->BeatComplete(sim);
        ref.Delete();
        Check(sim.mPendingRequest && sim.mPendingRequest.use_count()==1);
        auto& q=*sim.mPendingRequest;
        for (auto& p:q.screenText) Label(p.origin,p.text.c_str(),p.height,p.color);
        for (auto& p:q.labels) Label(p.origin,p.text.c_str(),p.height,p.color);
        Trace(q.lines.data(),U(q.lines.size()),q.quads.data(),U(q.quads.size()));
        q.Clear();
    }
    static void Finish() {}
};
} // namespace debuggpnav

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return debuggpnav::Run<debuggpnav::Native>(argc,argv);
}
