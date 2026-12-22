#include "UIManager.h"
#include "CommandFeedback.h"
#include "MauiCursor.h"
#include "MauiFrame.h"
#include "StatValues.h"
#include "../gpg/FloatMath.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void CUIManager::Advance(float seconds,MauiPointer point,CommandFeedback& feedback,
                         EngineStats& stats) {
    const float dt=gpg::LoadX87(seconds);
    const unsigned count=unsigned(mFrames.size());
    for (unsigned i=0;i<count;++i)
        if (auto* frame=Frame(i)) frame->OnFrame(dt);
    if (auto* cursor=Cursor()) {
        point.screen=MousePosition();
        cursor->UpdateDevice(point);
    }
    // The scripts see the frame counters before the reset. Sampling for
    // the statistics log happens afterwards, including with no active VM.
    if (mState) {
        if (PushStatTable(mState,*stats.Root())) lua_setglobal(mState,"__EngineStats");
        mElapsed=gpg::AddOrdered(mElapsed,seconds);
    }
    PulseStats(*stats.Root(),STAT_PULSE_FRAME);
    if (stats.mLogging) {
        SampleStats(*stats.Root(),stats.mFrame);
        stats.mFrame=int(unsigned(stats.mFrame)+1);
    }
    feedback.Advance(dt);
}
} // namespace Moho