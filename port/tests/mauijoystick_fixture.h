#pragma once
#include "joymapper_fixture.h"
#include "maui_host.h"

namespace mauitest {
inline constexpr char readJoystick[]=R"(
result=''
local function query(f,name)
    local q=f(name)
    assert(type(q)=='boolean')
    emit(q and '1' or '0')
end
for _,name in {'Start','Back','A','B','X','Y','LeftShoulder','RightShoulder','DPadUp',
               'DPadDown','DPadLeft','DPadRight','LeftThumb','RightThumb','None'} do
    query(IsJoystickButtonDown,name)
    query(IsJoystickButtonReleased,name)
end
emit(' ')
for _,name in {'None','LeftThumbstick','RightThumbstick','LeftTrigger','RightTrigger'} do
    query(IsJoystickTriggerDown,name)
    query(IsJoystickTriggerReleased,name)
end
)";
template<class Host> int JoystickCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    floats::Random random{0x597680};
    Host host;
    for (U i=0;i<n;++i) {
        const unsigned cutoffs[]{0,1,49,50,51,199,200,201,254,255};
        for (unsigned j=0;j<4;++j) {
            joymapper::State current{},previous{};
            joymapper::Randomize(random,current);
            joymapper::Randomize(random,previous);
            current.leftTrigger.value=std::uint8_t(cutoffs[(i+j)%10]);
            current.rightTrigger.value=std::uint8_t(cutoffs[(i*3+1+j)%10]);
            if (i%3==0) current.left.x=256;
            host.Sample(j,current,previous);
        }
        host.Slot(int(i%5)-1);
        host.Run(readJoystick);
        std::puts(host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
