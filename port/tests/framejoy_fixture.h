#pragma once
#include "joymapper_fixture.h"
#include "maui_host.h"

namespace mauitest {
struct JoySample {
    int type,button,stick,trigger;
    joymapper::State* live;
    joymapper::State state;
    float time;
};
struct Route {
    U i;
    bool Disabled() const { return i%23==19; }
    bool Focus() const { return i%7!=3; }
    bool Scene() const { return i%4!=3; }
    bool Consume() const { return i%4==1; }
    int Mode() const { return i%4>=2; }
    bool Drag() const { return i%5==2; }
};
inline constexpr char handlers[]=R"(
label={}
assert(InternalCreateText(label,view)==label)
function label:HandleEvent(e)
    emit('M'..tostring(e.Type)..','..e.KeyCode..','..e.RawKeyCode..','..e.MouseX..','..e.MouseY)
    emit(':'..tostring(e.JoystickAxis)..','..e.JoystickX..','..e.JoystickY..','..e.JoystickTrigger)
    emit(':'..tostring(e.JoystickButton)..','..tostring(e.Control==self))
    if e.Type=='JoystickIdleBeat' or e.Type=='JoystickWakeIdle' then emit(','..e.IdleTime) end
    for _,name in {'LeftShoulder','RightShoulder','LeftTrigger','RightTrigger','A'} do
        emit(e.Modifiers[name] and '1' or '0')
    end
    return e.KeyCode==2
end
function view:HandleEvent(e) emit('R') end
)";
inline void Trace(U type,U key,U x,U y,U flags,U button,U axis,U trigger,
                  U normal,U raw,U time,bool focus) {
    // The x86 producer writes time only for idle/wake and the unfiltered
    // pair only for stick events. Never compare remnants of its stack.
    if (type!=19 && type!=20) time=0;
    if (axis!=1 && axis!=2) raw=0;
    std::printf("S%u:%d,%x,%x,%x,%u,%u,%u,%x,%x,%x,%d ",type,int(key),x,y,flags,button,
                axis,trigger,normal,raw,time,focus);
}
template<class Host> int JoyCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    Host host;
    host.Run(frameSetup);
    host.Open(1);
    host.Run(handlers);
    floats::Random r{0x9b7b00};
    for (U i=0;i<n;++i) {
        host.Run("result=''");
        joymapper::State live{};
        JoySample e{int(i%12),int(r.Next()%14),int(r.Next()%2),int(r.Next()%2),&live,{},i*.1875f};
        joymapper::Randomize(r,e.state);
        joymapper::Randomize(r,live);
        if (i%7==1) e.state.leftTrigger.value=50;
        if (i%7==4) e.state.rightTrigger.value=51;
        if (i%13==0) e.button=2;
        host.Submit(Route{i},e);
        std::printf("%u %s\n",i,host.Result().c_str());
    }
    host.End();
    return 0;
}
} // namespace mauitest
