#pragma once
#include "../src/moho/AnimTree.h"
#include "../src/moho/AnimationManipulator.h"
#include "../src/moho/UnitAnimationMap.h"
#include "animfsm_fixture.h"

namespace animfsm {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    UnitAnimationMap map;
    CAnimationManipulator player;
    CAnimTree tree;
    explicit Native(U i) {
        RAnimTreeBlueprint bp("tree",&spec);
        bp.mStartStateID=Start(i);
        for (int j=0;j<count;++j) {
            auto& s=bp.mAnimTreeStates.emplace_back();
            s.mStateName=names[j];
            s.mStateID=j;
            s.mParentID=parent[j];
            s.mNodeType=EAnimNodeTypes(Type(i,j));
            int f=Flags(i,j);
            s.mNodeData={bool(f&1),bool(f&2),bool(f&4),bool(f&8),j-1};
            for (auto edge:Edges(j)) s.mTransitions.push_back({edge.event,edge.target});
        }
        if (!i) {
            CAnimTree check;
            UnitAnimationMap names;
            auto& states=bp.mAnimTreeStates;
            states[4].mParentID=-1;
            check.Initialize(bp,&player,names);
            if (!check.Dispatch("Fly") || check.StateName()!="Fly" || check.InState(0)) std::abort();
            states[4].mParentID=4;
            try {
                check.Initialize(bp,&player,names);
                std::abort();
            } catch (const std::invalid_argument&) {}
            if (check.Dispatch("Fly") || check.StateName()!="None") std::abort();
            states[4].mParentID=parent[4];
        }
        player.mSerial=42;
        tree.Initialize(bp,&player,map);
    }
    bool Send(const char* name,int serial,const char* detail,int value) {
        return tree.Dispatch(name,serial,detail,value);
    }
    void TrimOverrides() {
        auto& m=tree.mOverrides;
        auto first=m.begin(),last=m.end();
        ++first;--last;
        auto result=m.erase(first,last);
        if (result!=last || m.size()!=2) std::abort();
    }
    void Trace() {
        std::printf("%s,%u,%d,%d,%s,%d,%s,%d,%u,%d%d/",tree.StateName().c_str(),
            U(map.mEntries.size()),tree.mCurrent,tree.mCursor,tree.mEvent.c_str(),tree.mSerial,
            tree.mDetail.c_str(),tree.mValue,U(tree.mOverrides.size()),player.mLooping,player.mPaused);
        for (auto& node:tree.mStates) {
            int flags=node.mData.mLooping+2*node.mData.mScaleByMovementSpeed+
                      4*node.mData.mPlaybackWithMovementDir+8*node.mData.mRandomStartFrame;
            std::printf("%d%d%x%d.",node.mHistory,node.mLeaf,flags,node.mStartFrame);
            for (int j:node.mPath) std::printf("%d",j);
            std::printf("/");
        }
        for (int j=0;j<count;++j) std::printf("%d",tree.InState(j));
        for (auto id:tree.mVisited) std::printf("%d",id);
    }
};
} // namespace animfsm
