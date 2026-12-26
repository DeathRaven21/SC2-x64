#pragma once
#include "joymapper_fixture.h"
#include <algorithm>

namespace joysticktest {
using joymapper::U;
using joymapper::State;
using joymapper::Check;
using joymapper::Print;
using floats::Bits;

struct Frame {
    State current[4]{},previous[4]{};
    U changes;
};

inline void Timer(int id,int ms,bool once) { std::printf("timer %d %d %d ",id,ms,int(once)); }
inline void Event(int type,int code,float time,const State& state,const State& live) {
    // Only the active code and idle/resume timestamp are initialized by Poll.
    std::printf("event %d %d %08x ",type,code,type>=9?Bits(time):0);
    Print(state);Print(live);
}
inline void Status(int primary,int slot,int dbl,int held,bool captured,bool enabled,float duration,
                   float elapsed,float cooldown,float idle,float lastIdle,U polls,U refreshes) {
    std::printf("status %d %d %d %d %d %d %08x %08x %08x %08x %08x %u %u\n",
                primary,slot,dbl,held,int(captured),int(enabled),Bits(duration),Bits(elapsed),
                Bits(cooldown),Bits(idle),Bits(lastIdle),polls,refreshes);
}

constexpr char mapping[]=R"(
function import(path)
    if path=='/lua/keymap/joyNames.lua' then
        return {joyNames={['02']='A',['04']='X',['0E']='L',['0F']='R',['10']='LT',['11']='RT'}}
    end
    return {JoystickButtonMap={A={remapTo='X'},X={remapTo='A'},L={remapTo='R'},RT={remapTo='LT'}}}
end
function rumble(...)
    for _,entry in pairs(__factory_objects) do
        if entry.CreateVibrationEffect then return entry.CreateVibrationEffect(...) end
    end
    error('joystick metatable missing')
end
)";

template<class Host> void Scenarios(U trial,floats::Random& r) {
    Host host(trial%2,trial%5==0);
    host.Insertions(r);
    State states[4]{};
    for (auto& s:states) joymapper::Randomize(r,s);
    U count=trial%20==0?0:1+r.Next()%4;
    Frame input{};
    input.changes=15;
    for (U i=0;i<count;++i) {
        input.current[i].connected=i==trial%count;
        input.current[i].buttons[2]=1;
        input.current[i].leftTrigger.value=static_cast<std::uint8_t>(49+trial%3);
        input.current[i].rightTrigger.value=static_cast<std::uint8_t>(199+trial%3);
    }
    host.Load(input,count);
    host.Read();
    host.Listen(false);
    host.Tick(0);
    host.Listen(true);
    host.Tick(0);
    host.Tick(2);
    host.Tick(0);
    host.Tick(1);
    host.Tick(2);
    host.Dump();
    host.Dispatch();
    host.Run("SetPrimaryJoystick()");
    host.Read();
    host.Run("ReleasePrimaryJoystick()");
    if (count) host.Select(trial%count);
    host.Read();
    for (int i=0;i<3;++i) {
        for (U j=0;j<count;++j) {
            joymapper::Randomize(r,input.current[j]);
            joymapper::Randomize(r,input.previous[j]);
        }
        input.changes=r.Next()&15;
        host.Load(input,count);
        host.Tick(0);
        if (i==1) host.Tick(2);
        host.Update(float(i)*0.125f);
        host.Dump();
    }
    if (trial%3==0) host.Flush();
    host.Dispatch();
    host.Dispatch();

    for (int i=0;i<38;++i) host.Queue(i%4+1,i%14,states[i&3],float(i));
    host.Queue(5,0,states[2],-1);
    host.Flush();
    host.Queue(5,1,states[0],1);
    host.Queue(6,1,states[1],2);
    host.Queue(5,1,states[2],3);
    host.Queue(6,1,states[3],4);
    host.Queue(7,0,states[0],5);
    host.Queue(1,2,states[0],6);
    host.Flush();
    host.Dump();
    host.Dispatch();
    for (float dt:{5.0f,0.125f,1.0f,0.25f}) {
        host.Update(dt);
        host.Dispatch();
    }
    host.Queue(2,2,states[0],7);
    host.Dispatch();
    host.Dump();

    host.Ratios(0.123f,1.2f);
    host.Update(0);
    auto l=r.Next()&65535,rMotor=r.Next()&65535;
    host.Raw(l,rMotor,0.5f);
    host.Update(0.5f);
    host.Dump();
    host.Update(0.125f);
    host.Dump();
    host.Run("DisableVibrations() rumble(0.5,1,0.25) EnableVibrations()");
    host.Update(2);
    host.Run("rumble('0.3125',2,1.5)");
    host.Update(0.5f);
    host.Dump();
    host.Run("KillVibrations()");
    host.Update(-0.25f);
    host.Dump();
    host.Update(2.5f);
    host.Run("rumble() rumble(false,nil,1) rumble(1)");
    host.Update(2.5f);
    float left=(int(r.Next()%200)-50)*0.01f;
    float right=(int(r.Next()%200)-50)*0.01f;
    host.Timed(left,right,trial%3==0?-0.125f:0.0625f);
    host.Update(0.0625f);
    host.Dump();
    host.Update(0.0625f);
    host.Stop();
    host.Dump();
}
// Send the warning's device changes through both PC and player polling.
// The rendered test also checks the dialog and the simulation clock.
template<class Host> void WarningInput() {
    Host host(false,false);
    host.Listen(true);
    Frame input{};
    auto next=[&](bool connected,bool accept,bool cancel) {
        auto& pad=input.current[0];
        input.previous[0]=pad;
        pad.connected=connected;
        pad.buttons[gpg::ial::Controller::A]=accept;
        pad.buttons[gpg::ial::Controller::B]=cancel;
        input.changes=1;
        host.Load(input,1);
        host.Tick(0);
        host.Dispatch();
        host.Dump();
    };
    next(true,false,false);
    host.Select(0);
    next(true,true,false);
    next(false,true,false);
    next(true,true,false);
    next(true,false,false);
    next(true,false,true);
    next(true,false,false);
}

template<class Host> int Run(int argc,char** argv) {
    std::puts("warning input");
    WarningInput<Host>();
    auto n=argc>1?std::atoi(argv[1]):512;
    floats::Random r{0x9a3d50};
    for (int i=0;i<n;++i) {
        std::printf("\ntrial %d\n",i);
        Scenarios<Host>(U(i),r);
    }
    return 0;
}
} // namespace joysticktest
