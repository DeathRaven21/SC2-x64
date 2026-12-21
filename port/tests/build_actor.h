#pragma once
#include "build_progress.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"

namespace buildprogress {
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    void AbortMove(bool flag) override { Show(0x950+flag); }
    void SetMoving(bool flag) noexcept override { Show(0x960+flag); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
};
struct Arm : CAiBuilderImpl {
    void SetBuildPosition(gpg::Vector3 p) override {
        Show(0x971);Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
    }
};
struct NativeBuild : Native {
    CUnitMotion motion{builder};
    Agent self,other;
    Navigator nav;
    Arm arm;
    CUnitGetBuiltTask parent;
    CTaskStage stage;
    CTaskThread* thread=stage.NewThread(&parent,false);
    STIMap map{32,32};
    gpg::BitArray2D clear{32,32},reserved{32,32};
    BuildOccupancy grid{map,clear,clear,nullptr,&reserved};
    explicit NativeBuild(const Sample& q):Native(q) {
        parent.mUnit=&builder;parent.mSim=&sim;
        sim.mMap=&map;sim.mOccupancy=&grid;
        map.SetPlayableArea({8,8,24,24});
        army.mVariable.mUnknown10C=n&16;
        builder.mVariable.mTransform28.rotation={1,0,0,0};
        builder.mVariable.mTransform28.position={16,2,16};
        builder.mNavigationAgent=&self;
        if (n&2) builder.mUnitMotion=&motion;
        if (n&4) builder.mBuilder=&arm;
        if (n&8) builder.mNavigator=&nav;
        maker.mFootprint={1,1,1,0,0,0,0};
        maker.mSizeY=4;bp.mSizeY=6;
        builder.mPendingCoords.position={16,2,16};
        actor.mPendingCoords.position={17,0,19};
    }
    ~NativeBuild() {
        stage.DestroyThreads();
        builder.mNavigationAgent=actor.mNavigationAgent=nullptr;
        builder.mUnitMotion=nullptr;builder.mBuilder=nullptr;builder.mNavigator=nullptr;
    }
    void MoveChild(CTask* task) {
        if (thread->mTaskTop==task) return;
        auto* move=dynamic_cast<CUnitMoveTask*>(thread->mTaskTop);
        Check(move && move->mParent==task);
        Show(0x981);Show(Bits(move->mGoal.x));Show(Bits(move->mGoal.y));
        Show(Bits(move->mRadiusSquared));Check(thread->PopTask());
        Check(thread->mTaskTop==task);
    }
    void ChildState() {
        Show(Bits(self.mHeading));Show(Bits(self.mFacingX));Show(Bits(self.mFacingZ));
        Show(thread->mWaiting);Show(thread->mPending);
        State();
    }
};
} // namespace buildprogress
