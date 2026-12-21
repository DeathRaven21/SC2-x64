#pragma once
#include "LuaBindings.h"
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>
#include <set>
#include <string>

namespace Moho {

extern const LuaBinding ScrTraceBinding;                                         // 0x4e8740
void RegisterScrTrace(lua_State*);

struct ScrPauseEvent {
    int type;
    std::string source;
    int line;
    std::unique_ptr<ScrPauseEvent> Clone() const;                                // 0x4e88b0
};

// wx application and event services used by the debugger. Post must enqueue
// the event without dispatching it during the call. A wait with timeout zero
// polls, and UINT32_MAX waits for the auto-reset event.
struct ScrPauseHost {
    using Handle=std::uintptr_t;
    virtual ~ScrPauseHost()=default;
    virtual int NewEventType()=0;
    virtual void Post(const ScrPauseEvent&)=0;
    virtual std::uint32_t ThreadId()=0;
    virtual Handle CreateEventHandle()=0;
    virtual void CloseEventHandle(Handle)=0;
    virtual bool Wait(Handle,std::uint32_t timeout)=0;
    virtual void Signal(Handle)=0;
    virtual bool Pending()=0;
    virtual void Dispatch()=0;
    virtual bool ProcessIdle()=0;
};

struct ScrPausedState {
    std::uint32_t threadId=0;
    lua_State* state=nullptr;
    lua_State* mainState=nullptr; // LuaPlus global_State::mainthread, not necessarily the paused coroutine
    std::uintptr_t detail=0;     // opaque argument in ECX at 0x4ea210
};

class ScrPauseQueue {
public:
    explicit ScrPauseQueue(ScrPauseHost& host,std::uint32_t mainThread)
        : mHost(host),mMainThread(mainThread),mEventType(host.NewEventType()) {}
    int EventType() const { return mEventType; }
    void Pause(lua_State* state,lua_State* mainState,std::uintptr_t detail,
               const std::string& source,int line);                             // 0x4ea210
    void Resume();                                                               // 0x4e9da0
    void Step();                                                                 // 0x4e9c40
    bool IsStepping(lua_State* mainState) const;
    std::size_t StepCount() const;
    ScrPausedState Current() const;
    std::size_t Size() const;

    // Caller inspects a paused VM under the same lock as Resume/Step.
    template<class F> void Inspect(F&& f) const {
        std::lock_guard<std::mutex> lock(mMutex);
        if (!mPaused.empty()) f(mPaused.back()->info);
    }

private:
    struct Thread {
        ScrPauseHost& host;
        ScrPauseHost::Handle event;
        ScrPausedState info;
        Thread(ScrPauseHost& h,ScrPausedState s)
            : host(h),event(h.CreateEventHandle()),info(s) {}
        ~Thread() { host.CloseEventHandle(event); }
        void Wait(bool main);
    };

    ScrPauseHost& mHost;
    std::uint32_t mMainThread;
    int mEventType;
    mutable std::mutex mMutex;
    std::list<std::shared_ptr<Thread>> mPaused;
    std::set<lua_State*> mStepping;
};

} // namespace Moho
