#include "joystick_fixture.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/ScriptState.h"
#include <memory>
extern "C" {
#include <lua.h>
}

namespace joysticktest {
using namespace Moho;
using namespace gpg::ial;
struct Simulated : Device {
    struct Pad : Controller {
        U slot;
        Simulated* owner;
        Pad(U i,Simulated* device) : slot(i),owner(device) {}
        void Load(const Frame& frame) {
            current_=frame.current[slot];previous_=frame.previous[slot];
        }
        bool Poll() override {
            std::printf("read %u ",slot);
            return (owner->changed>>slot)&1;
        }
        void UpdateVibration() override {
            std::printf("write %u ",slot);
            Print(current_);
            current_.vibrationPending=false;
        }
    };
    U changed=0,polls=0,refreshes=0;
    DeviceContext context;
    DeviceContext& GetContext() override { return context; }
    U Status() const override { return 0; }
    U Poll() override { ++polls;return changed; }
    void Refresh() override { ++refreshes; }
    Pad& Get(U i) { return static_cast<Pad&>(context.GetController(i)); }
    void Load(const Frame& frame,U n) {
        changed=frame.changes;
        while (context.GetControllerCount()<n) context.AddController(new Pad(context.GetControllerCount(),this));
        for (U i=0;i<n;++i) Get(i).Load(frame);
    }
};

struct Native {
    Simulated device;
    Joystick stick{&device};
    ScriptState vm;
    std::unique_ptr<CJoyEventMapper> mapper;
    Native(bool remap,bool suppress) {
        stick.SetTimers(Timer);
        stick.SetIdleSuppressed(suppress);
        if (suppress) {
            stick.doubleClickMs=313.75f;
            stick.holdMs=257.125f;
        }
        stick.Bind(vm.Get());
        Run(mapping);
        if (remap) {
            mapper=std::make_unique<CJoyEventMapper>(vm.Get());
            stick.SetMapper(mapper.get());
        }
    }

    void Insertions(floats::Random& r) {
        JoystickEvents test;
        State s[16]{};
        for (int i=0;i<16;++i) {
            joymapper::Randomize(r,s[i]);
            JoystickEvent e(s[i]);
            e.type=1;e.button=i%14;
            unsigned at=i%3==0?i:r.Next()%(i+1);
            test.Insert(at,e);
            std::printf("%u ",unsigned(test.Entries().capacity()));
            for (const auto& item:test.Entries())
                std::printf("%d.%u.%d ",item.button,unsigned(item.live-s),int(item.live->left.x));
        }
        std::puts("");
    }
    void Run(const char* script) {
        auto n=lua_gettop(vm.Get());
        Check(!vm.Run(script,"@joystick") && n==lua_gettop(vm.Get()));
    }
    void Load(const Frame& frame,U n) { device.Load(frame,n); }
    void Listen(bool active) {
        if (!active) stick.SetHandler({});
        else stick.SetHandler([](JoystickEvent& e) { Event(e.type,e.Code(),e.time,e.state,*e.live); });
    }
    void Read() {
        auto* pad=stick.GetController();
        Check(pad);
        Print(pad->GetControllerState());Print(pad->GetPreviousControllerState());
        for (int k=0;k<=14;++k) {
            auto down=stick.ButtonDown(k);
            auto released=stick.ButtonReleased(k);
            std::printf("%d%d",int(down),int(released));
        }
        for (int k=2;k<=5;++k) {
            auto down=stick.TriggerDown(k);
            auto up=stick.TriggerUp(k);
            std::printf("%d%d",int(down),int(up));
        }
        auto& all=stick.Aggregate();
        std::printf(" %d ",int(all.Poll()));
        all.UpdateVibration();
        std::puts("");
    }
    void Select(U index) { stick.SetPrimary(index); }
    void Update(float dt) { stick.Update(dt); }
    void Tick(int id) { stick.OnTimer(id); }
    void Dispatch() { stick.Dispatch(); }
    void Flush() { stick.FlushInput(); }
    void Queue(int type,int index,State& s,float time) {
        JoystickEvent e(s);
        e.type=type;e.button=e.stick=e.trigger=index;e.time=time;
        stick.Queue(e);
    }
    void Dump() {
        auto s=stick.GetStatus();
        Status(s.primary,s.slot,s.doubleButton,s.holdButton,s.captured,s.vibrationEnabled,
               s.duration,s.elapsed,s.cooldown,s.idleTime,s.lastIdle,device.polls,device.refreshes);
        auto pending=stick.Pending();
        std::printf("%u ",unsigned(pending.size()));
        for (auto& e:pending) Event(e.type,e.Code(),e.time,e.state,*e.live);
        Print(stick.LastLiveState());
        for (U i=0;i<device.context.GetControllerCount();++i) Print(device.Get(i).GetControllerState());
        std::puts("");
    }
    void Ratios(float l,float r) { stick.SetMotorRatios(l,r); }
    void Raw(U l,U r,float time) { stick.Vibrate(l,r,time); }
    void Timed(float l,float r,float time) { stick.CreateVibrationEffect(l,r,time); }
    void Stop() { stick.KillVibrations(); }
};
} // namespace joysticktest
int main(int argc,char** argv) {
    using namespace joysticktest;
    Joystick stick;
    CJoyEventMapper oldMap(nullptr),newMap(nullptr);
    stick.SetMapper(&oldMap);
    stick.SetHandler([](JoystickEvent&) {},&oldMap);
    stick.SetMapper(&newMap);
    stick.SetHandler([](JoystickEvent&) {},&newMap);
    stick.ClearMapper(&oldMap);
    stick.ClearHandler(&oldMap);
    Check(stick.Mapper()==&newMap && stick.HandlerOwner()==&newMap);
    stick.ClearMapper(&newMap);
    stick.ClearHandler(&newMap);
    Check(!stick.Mapper() && !stick.HandlerOwner());
    return Run<Native>(argc,argv);
}
