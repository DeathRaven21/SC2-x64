#include "UserFramePump.h"
#include "GameRules.h"
#include "SimSaveDriver.h"
#include "StatValues.h"
#include "UICommandGraph.h"
#include "UserFrame.h"
#include "UserFrameTiming.h"
#include "UserLuaConsole.h"
#include "UserWorldInput.h"
#include <cmath>
extern "C" {
#include <lua.h>
#include <lstate.h>
#include <lgc.h>
}

namespace Moho {
namespace {
unsigned WholeTicks(float value) {
    // FRNDINT followed by a downward correction. An unordered comparison
    // subtracts one from the invalid FISTP result.
    if (std::isnan(value)) return 0x7fffffffu;
    if (value>=-0x1p31f && value<0x1p31f) return unsigned(int(std::floor(value)));
    return 0x80000000u;
}

void SetSyncCount(unsigned count) {
    auto& stats=EngineStats::Get();
    std::lock_guard guard(stats.mMutex);
    bool created=false;
    auto* item=stats.FindUnlocked("Sync_Count",true,&created);
    if (created) {
        item->SetType(STAT_TYPE_INT);
        SetStatMode(*item,STAT_PULSE_NONE);
    }
    item->mValue.store(int(count));
}
} // namespace

bool UserFramePump::Collection::Check(lua_State* L) {
    if (!L) return false;
    const unsigned bytes=LuaAllocatedBytes(L);
    if (L!=state || (G(L)->gcstate==GCSpause && bytes<baseline)) {
        state=L;
        baseline=bytes;
    }
    if (!LuaCollectionLimit(bytes,baseline,3.f)) return false;
    // LuaPlus option 11 finishes any active cycle before the full
    // collection. Match the simulation driver's collector on Lua 5.1.
    if (G(L)->gcstate!=GCSpause)
        while (!lua_gc(L,LUA_GCSTEP,0)) {}
    lua_gc(L,LUA_GCCOLLECT,1);
    baseline=LuaAllocatedBytes(L);
    return true;
}

bool UserFramePump::Held() const {
    auto* input=mOrders.view.world;
    return input && input->pad.thirdBlock;
}

float UserFramePump::Delay() const {
    return UserFrameTiming::Delay(&mOrders.driver,Held(),mFrames.tickComplete,mFrames.fraction);
}

unsigned UserFramePump::Advance(float elapsed,SimSaveDriver& driver,MohoAppHost& host,
                                unsigned hoveredId,CommandGhostResources* resources) {
    Source source{[&] { return driver.FramePending(); },
                  [&] { return driver.TakeFrame(host); }};
    return Advance(elapsed,source,hoveredId,resources);
}

unsigned UserFramePump::Advance(float elapsed,const Source& source,unsigned hoveredId,
                                CommandGhostResources* resources) {
    auto* shared=mShared ? mShared : UserLuaConsole::Current().Get();
    auto* L=mOrders.view.lua;
    if (!mUserGC.Check(L)) mSharedGC.Check(shared);
    if (mOrders.rules) mOrders.rules->UpdateState(L);

    if (mFrames.tickComplete && !UserFrameTiming::runFree)
        mFrames.fraction+=UserFrameTiming::Rate(&mOrders.driver)*elapsed*10.f;
    else mFrames.fraction=1.f;

    const int previous=mFrames.tick;
    const int target=int(unsigned(previous)+WholeTicks(mFrames.fraction));
    unsigned count=0;
    while (count<100) {
        // A local hold drains partial beats up to the next completed tick.
        // Otherwise the target stays fixed even if a frame changes speed.
        if (Held() ? mFrames.tickComplete :
            (mFrames.tick>=target && !UserFrameTiming::runFree)) break;
        if (!source.pending()) break;
        auto frame=source.take();
        if (!frame) break;
        mFrames.ApplyAt(*frame,mFrames.fraction);
        ++count;
    }
    SetSyncCount(count);
    if (!UserFrameTiming::runFree) {
        const auto advanced=int(unsigned(mFrames.tick)-unsigned(previous));
        float remainder=mFrames.fraction-float(advanced);
        if (!(remainder<1.f)) remainder=1.f;
        if (remainder<0.f) remainder=0.f;
        mFrames.fraction=remainder;
    }
    if (auto* input=mOrders.view.world)
        if (auto graph=input->ActiveGraph())
            graph->Update(unsigned(mFrames.tick),hoveredId,resources);
    mTasks.Tick();
    return count;
}
} // namespace Moho
