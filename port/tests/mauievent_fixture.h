#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace mauevent {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"mauievent line %d\n",line);std::abort(); }
}

constexpr const char* script=R"lua(
result=''
view={}
local function dump(e)
    local mods=''
    local keys={'Shift','Ctrl','Alt','Left','Middle','Right','LeftShoulder',
                'RightShoulder','LeftTrigger','RightTrigger','A'}
    for i=1,11 do
        local value=e.Modifiers[keys[i]]
        assert(value==true or value==nil)
        mods=mods..(value and '1' or '0')
    end
    assert(e.Control==nil or e.Control==view)
    return e.Type..'/'..e.IdleTime..'/'..e.MouseX..','..e.MouseY..'/'..
           e.WheelRotation..','..e.WheelDelta..'/'..e.KeyCode..','..e.RawKeyCode..'/'..
           mods..'/'..e.JoystickAxis..'/'..e.JoystickX..','..e.JoystickY..','..
           e.JoystickTrigger..'/'..e.JoystickButton..'/'..tostring(e.Control~=nil)
end
function view:HandleRepeaterEvent(e)
    assert(self==view)
    result=result..'R'..dump(e)
    e.Modifiers.Shift=false
    return true
end
function view:HandleEvent(e)
    assert(self==view)
    result=result..'H'..dump(e)
    local mode=e.RawKeyCode%5
    if mode==1 then return true,false end
    if mode==2 then return 0 end
    if mode==3 then return false end
    if mode==4 then return nil end
end
)lua";

struct Sample {
    U type;
    float idle,x,y;
    int rotation,delta,key,raw;
    U modifiers;
    bool control,repeater;
    U axis,button;
    std::int16_t stickX,stickY;
    std::uint8_t trigger;
    explicit Sample(U i) {
        type=1+i%20;
        idle=.25f*float(i%31);
        x=float(i%801)-25.5f;
        y=float(i%603)*.5f;
        rotation=(int(i%5)-2)*120;
        delta=120;
        key=int(i%103);
        raw=int(i%131);
        modifiers=i*0x8911u;
        control=i%7<3;
        repeater=i%3==2;
        axis=(i/7)%5;
        button=(i/11)%15;
        stickX=std::int16_t((i*39)%65536u-32768u);
        stickY=std::int16_t(32767u-(i*17)%65536u);
        trigger=std::uint8_t(i);
    }
};
} // namespace mauevent
