#include "../src/moho/ScrPause.h"
#include "../src/moho/ScriptState.h"
#include "scr_pause_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scrpause {
using namespace Moho;
struct Host final : ScrPauseHost {
    int NewEventType() override { return 10000; }
    void Post(const ScrPauseEvent& e) override {
        auto copy=e.Clone();
        Posted(copy->type,copy->source,copy->line);
    }
    U ThreadId() override { return current->thread; }
    Handle CreateEventHandle() override { return Created(); }
    void CloseEventHandle(Handle h) override { Closed(U(h)); }
    bool Wait(Handle h,U delay) override { return Waited(U(h),delay); }
    void Signal(Handle h) override { Signaled(U(h)); }
    bool Pending() override { return scrpause::Pending(); }
    void Dispatch() override { scrpause::Dispatch(); }
    bool ProcessIdle() override { return Idle(); }
};
static Host host;
static std::unique_ptr<ScrPauseQueue> queue;
static U owners[types];
static lua_State* Owner(U i) { return reinterpret_cast<lua_State*>(&owners[i]); }
static void Start() {
    ScriptState state;
    RegisterScrTrace(state.Get());
    std::printf("%s\n%s\n",ScrTraceBinding.name,ScrTraceBinding.help);
    Check(!state.Run("assert(Trace(true)==nil and Trace(false)==nil and Trace()==nil and Trace(9)==nil)","@trace"));
    Check(!ScrTraceBinding.callback(state.Get()) && !lua_gettop(state.Get()));
    queue=std::make_unique<ScrPauseQueue>(host,mainThread);
}
static void Finish() { queue.reset(); }
static unsigned Size() { return unsigned(queue->Size()); }
static unsigned Steps() { return unsigned(queue->StepCount()); }
static bool Stepping(U owner) { return queue->IsStepping(Owner(owner)); }
static void Pause(Frame& f) {
    queue->Pause(reinterpret_cast<lua_State*>(&f),Owner(f.owner),f.detail,f.source,f.line);
}
static void Resume(bool step) {
    if (step) queue->Step();
    else queue->Resume();
}
static void Inspect(const Frame& f) {
    auto it=queue->Current();
    Check(it.threadId==f.thread && it.state==reinterpret_cast<const lua_State*>(&f) &&
          it.mainState==Owner(f.owner) && it.detail==f.detail);
}
} // namespace scrpause
int main(int argc,char** argv) {
    return scrpause::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
