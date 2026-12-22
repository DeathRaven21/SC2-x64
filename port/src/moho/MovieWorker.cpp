#include "MovieWorker.h"

namespace Moho {

MovieWorker::~MovieWorker() { Close(); }

void MovieWorker::Close() {
    if (!mHandle) return;
    // The player ordinarily waits in Stop() before destroying this object.
    // An early release or an interrupted open must also retire the callback.
    mClosing=true;
    mHost.Close(mHandle);
    mHandle=nullptr;
    mSource=nullptr;
}

void* MovieWorker::Start(MovieDecodeSource* source,int /*mode*/) { // 0xa6ea70, 0xa71c10
    Close();
    mClosing=false;
    mSource=source;
    mRequested=true;
    mHandle=mHost.BeginSuspended(*this,0x2800);
    if (mHandle) {
        mHost.Priority(mHandle,-1);
        mHost.Resume(mHandle);
    }
    return mHandle;
}

bool MovieWorker::Active() const {
    return mHandle && mHost.Active(mHandle);
}

unsigned MovieWorker::Run() {
    mRunning=true;
    while (!mClosing) {
        ++mIterations;
        // 0xa717d0. A stop request still permits the last decode work to drain.
        int more=mSource ? mSource->Decode() : 0;
        if (!mRequested && !more) break;
        mHost.SleepFor(1);
    }
    mSource=nullptr;
    mRunning=false;
    return 0;
}

} // namespace Moho
