#pragma once
#include "ai_placement.h"
#include "skirmgrid_fixture.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/EntityDB.h"

namespace skirmgrid {
using namespace Moho;
struct Native : aiplacement::Native {
    EntityDB entities;
    AiSkirmishBase base;
    std::unique_ptr<AiSkirmishGlobalUtility> utility;
    std::vector<V> out;
    void Open(V center,bool allocated) {
        sim.mEntities=&entities;
        utility=allocated ? AiSkirmishGlobalUtility::Create(sim):std::make_unique<AiSkirmishGlobalUtility>(sim);
        sim.mSkirmish=utility.get();
        auto& g=*utility;
        Check(g.mSim==&sim && !g.mActive && g.mLandMap && g.mAmphibiousMap &&
              g.mResearchRequired && g.mFogOfWar);
        Check(entities.mEntitySets.mNext==&g.mWaiting && entities.mEntitySets.mPrev==&g.mWaiting);
        base.mState->mBrain=&game.self;
        base.mPosition=center;
        data.finds=0;
        data.lookup.clear();
    }
    void Close() {
        base.mState->mPositionSlots.clear();
        utility.reset();
        Check(entities.mEntitySets.Empty());
        sim.mSkirmish=nullptr;
        sim.mEntities=nullptr;
    }
    void Store(V p,int jumps,int step,bool water) {
        unsigned idx=utility->CachePositions(p,jumps,step,water);
        std::printf(" %u.%d.%s",idx,data.finds,data.lookup.c_str());
    }
    void Index(int jumps,int step) {
        std::printf(" %u",base.CachePositions(jumps,step));
    }
    void Grant(U k,U tick) {
        sim.mTick=int(tick);
        bool ok=utility->TryGrant(units[k]);
        std::printf(".%u.%u.%u",U(ok),U(utility->mWaiting.mMembers.size()),U(utility->mLastGranted));
    }
    void Show(U i) {
        auto& g=*utility;
        Points(g.mDepositPoints.data(),U(g.mDepositPoints.size()));
        for (auto& s:base.mState->mPositionSlots)
            std::printf(" %d.%d.%u",s.jumps,s.step,s.index);
        for (U j=0;j<=g.mPositions.size();++j) {
            bool ok=g.CopyPositions(j,out);
            Check(ok==(j<g.mPositions.size()));
            Points(out.data(),U(out.size()));
        }
        if (i%2) g.mPending.emplace_back(&units[2]);
    }
};
} // namespace skirmgrid
