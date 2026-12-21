#include "ScrPause.h"

namespace Moho {

namespace {
int Trace(lua_State* state) {                                                     // 0x4e8710, 0x4e87a0
    // The shipped implementation reads the argument and drops the result.
    (void)LuaArgument(state,1).ToBoolean();
    return 0;
}
}

const LuaBinding ScrTraceBinding={
    "Trace","Trace(true) -- turns on debug tracing\nTrace(false) -- turns it off again",Trace
};
void RegisterScrTrace(lua_State* state) {
    RegisterLuaBindings(state,&ScrTraceBinding,1,nullptr);
}

std::unique_ptr<ScrPauseEvent> ScrPauseEvent::Clone() const {
    return std::make_unique<ScrPauseEvent>(*this);
}

void ScrPauseQueue::Thread::Wait(bool main) {
    if (!main) {                                                                 // 0x4e8be0
        host.Wait(event,UINT32_MAX);
        return;
    }
    bool idle=true;                                                              // 0x4e8ab0
    while (!host.Wait(event,0)) {
        if (host.Pending()) {
            host.Dispatch();
            idle=true;
        } else if (idle) {
            idle=host.ProcessIdle();
        }
    }
}

void ScrPauseQueue::Pause(lua_State* state,lua_State* mainState,std::uintptr_t detail,
                          const std::string& source,int line) {
    std::unique_lock<std::mutex> lock(mMutex);
    mHost.Post({mEventType,source,line});
    const bool main=mHost.ThreadId()==mMainThread;
    ScrPausedState info{main?mMainThread:mHost.ThreadId(),state,mainState,detail};
    auto paused=std::make_shared<Thread>(mHost,info);
    mPaused.push_back(paused);
    lock.unlock();
    // A nested pause can occur in the main thread's message pump. Keep the
    // event alive until both the waiter and the signaler have finished.
    paused->Wait(main);
}

void ScrPauseQueue::Resume() {
    std::lock_guard<std::mutex> lock(mMutex);
    if (mPaused.empty()) return;
    auto paused=mPaused.back();
    mPaused.pop_back();
    mHost.Signal(paused->event);
}

void ScrPauseQueue::Step() {
    std::lock_guard<std::mutex> lock(mMutex);
    if (mPaused.empty()) return;
    auto paused=mPaused.back();
    mPaused.pop_back();
    mStepping.insert(paused->info.mainState);
    mHost.Signal(paused->event);
}

bool ScrPauseQueue::IsStepping(lua_State* mainState) const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mStepping.count(mainState)!=0;
}
std::size_t ScrPauseQueue::StepCount() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mStepping.size();
}
ScrPausedState ScrPauseQueue::Current() const {
    ScrPausedState result;
    Inspect([&](ScrPausedState s) { result=s; });
    return result;
}
std::size_t ScrPauseQueue::Size() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mPaused.size();
}

} // namespace Moho
