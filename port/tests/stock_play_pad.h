#pragma once
#include "../src/moho/Joystick.h"
#include "../src/moho/WorldViewPad.h"
#include <array>
#include <cstdint>
#include <utility>

namespace stockplay {
// Window-thread timers for a dedicated joystick and one world view. The
// caller supplies a monotonic millisecond clock and owns input dispatch.
// Skipped render frames coalesce repeat polls into one physical sample.
class PadTimers {
    using Clock=std::uint64_t;
    using Joystick=Moho::Joystick;
    using Input=Moho::UserWorldInput;
    using Pad=Moho::WorldViewPad;
    static constexpr unsigned world=Joystick::HoldTimer+1;
    struct Timer {
        Clock due=0,period=0;
        void Start(Clock now,int delay,bool once=true) {
            Clock span=delay>0?Clock(delay):1;
            due=now+span;
            if (due<=now) due=0;
            period=once?0:span;
        }
    };
    static constexpr unsigned Index(Input::Timer timer) {
        // Input::Timer and WorldViewPad::Timer use different numeric orders.
        switch (timer) {
        case Input::Timer::Accept: return world+Pad::Accept;
        case Input::Timer::Context:return world+Pad::Context;
        case Input::Timer::Trigger:return world+Pad::Trigger;
        }
        return world;
    }

    Joystick& source;
    Input& input;
    Pad& axes;
    Clock now;
    std::array<Timer,world+Pad::Context+1> timers{};
    decltype(input.startTimer) start;
    decltype(input.stopTimer) stop;
    decltype(axes.restart) restart;

public:
    PadTimers(Joystick& joystick,Input& view,Pad& pad,Clock current)
        : source(joystick),input(view),axes(pad),now(current),
          start(std::move(input.startTimer)),stop(std::move(input.stopTimer)),
          restart(std::move(axes.restart)) {
        input.startTimer=[this](Input::Timer id,int ms) {
            if (id==Input::Timer::Context && !input.Services().controller && start)
                return start(id,ms);
            timers[Index(id)].Start(now,ms);
        };
        input.stopTimer=[this](Input::Timer id) {
            if (id==Input::Timer::Context && !input.Services().controller && stop)
                stop(id);
            timers[Index(id)]={};
        };
        axes.restart=[this](Pad::Timer id,int ms){ timers[world+id].Start(now,ms); };
        source.SetTimers([this](int id,int ms,bool once){
            if (unsigned(id)<world) timers[id].Start(now,ms,once);
        });
    }
    PadTimers(const PadTimers&)=delete;
    PadTimers& operator=(const PadTimers&)=delete;
    ~PadTimers() {
        source.SetTimers({});
        CancelWorld();
        input.startTimer=std::move(start);
        input.stopTimer=std::move(stop);
        axes.restart=std::move(restart);
    }

    void CancelWorld() {
        for (unsigned i=world;i<timers.size();++i) timers[i]={};
        axes.resetPending=false;
        Pad::held=0;
    }

    template<class Camera>
    void Advance(Clock current,Camera& camera) {
        if (current<now) return;
        now=current;
        // Process each earlier deadline before a later poll can replace it.
        for (;;) {
            unsigned next=unsigned(timers.size());
            for (unsigned i=0;i<timers.size();++i) {
                auto due=timers[i].due;
                if (due && due<=now && (next==timers.size() || due<timers[next].due)) next=i;
            }
            if (next==timers.size()) return;
            auto& timer=timers[next];
            if (timer.period) timer.due=now+timer.period-(now-timer.due)%timer.period;
            if (!timer.period || timer.due<=now) timer.due=0;
            if (next<world) source.OnTimer(int(next));
            else axes.Timeout(camera,next-world);
        }
    }
};
} // namespace stockplay
