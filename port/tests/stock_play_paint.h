#pragma once
#include "../src/moho/StretchCursor.h"
#include "../src/moho/WorldViewPad.h"
#include <cstdint>
#include <stdexcept>

namespace stockplay {
// The mouse owns its context timer while a map button is down. XInput
// polling is suspended during that capture and may never have started.
class AttackPaint {
    using Input=Moho::UserWorldInput;
    using Timer=Input::Timer;
    Moho::ReticleHost host;
    Moho::UIReticleManager brush{host};
    const std::uint64_t* clock=nullptr;
    std::uint64_t deadline=0;
    std::uint64_t Now() const { return clock?*clock:GetTickCount64(); }
public:
    void Bind(Input& input,lua_State* L,const std::uint64_t* testClock=nullptr) {
        clock=testClock;
        host.world=&input;
        host.lua=L;
        if (!brush.Initialize()) throw std::runtime_error("Loading paint settings");
        // Only ContextMouse arms this timer. A panel, placement or captured
        // drag that consumes a right press never gets here.
        input.startTimer=[this](Timer id,int ms) {
            if (id!=Timer::Context) return;
            host.input.right=true;
            deadline=Now()+std::uint64_t(ms>0?ms:1);
        };
        input.stopTimer=[this](Timer id) {
            if (id!=Timer::Context) return;
            deadline=0;
            host.input.right=false;
            // ContextMouse still needs areaSelection to consume the release.
        };
        input.cancelArea=[this] { brush.SetArea(0); };
    }
    ~AttackPaint() {
        if (!host.world) return;
        Cancel();
        host.world->startTimer={};
        host.world->stopTimer={};
        host.world->cancelArea={};
    }
    void Cancel() {
        if (!host.input.right) return;
        host.input.right=false;
        deadline=0;
        host.world->context={};
        if (host.world->areaSelection) host.world->CancelArea();
    }
    template<class Camera>
    void Advance(Moho::WorldViewPad& axes,Camera& camera,bool available,bool shift,float elapsed) {
        if (!host.input.right) return;
        if (!available) { Cancel();return; }
        if (deadline) {
            if (Now()<deadline) return;
            deadline=0;
            axes.Timeout(camera,Moho::WorldViewPad::Context);
        }
        host.input.shift=shift;
        brush.Update(elapsed);
    }
    const Moho::UIReticleManager& Brush() const { return brush; }
};
} // namespace stockplay
