#pragma once
#include "ability_modifiers_fixture.h"

namespace abilityorder {
using modifiers::Check;
using modifiers::Show;
using modifiers::U;
using floats::Bits;
inline constexpr U unitId=1037;
inline constexpr const char* keys[]={"numeric","named","bad","indirect","zero"};
inline constexpr const char* script=R"lua(
result=''
__blueprints={[0]={name='alpha'}}
numeric={AbilityId=0.5}
named={AbilityId='alpha'}
bad={AbilityId='wrong'}
indirect=setmetatable({}, {__index=named})
zero={AbilityId=0}
actor={}
function act(self,bp,phase,p)
  if self~=actor or bp~=__blueprints[0] then result=result..'bad' end
  result=result..phase
  if p then result=result..'!' end
end
actor.Launch=act
function import(path)
  result=result..'<'..path..'>'
  return {OnAbility=act}
end
)lua";
struct Input {
    U sender,id,key,tick;
    bool wire,immediate,authorized,allow,enabled,clear,module,duplicate,coolAfter;
    float duration,cooldown;
    explicit Input(U i,floats::Random& random) {
        U v=random.Next();
        wire=i&256;immediate=i&1;clear=i&2;module=i&4;duplicate=i&8;coolAfter=i&16;
        authorized=i%11!=10;allow=i%7!=6;enabled=i%9!=8;
        sender=1+(v&7);id=(sender<<24)+(i+23);tick=50+(v>>4)%7000;
        key=(i/8)%5;
        duration=float(v%4)*.1f;cooldown=float((v>>8)%3)*.2f;
    }
};
inline void Record(const char* bytes,U n) {
    std::putchar('[');
    for (U i=0;i<n;++i) std::printf("%02x",U(static_cast<unsigned char>(bytes[i])));
    std::putchar(']');
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0x87c520};
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Input t(i,random);
        Driver d(t);
        d.Tick(t.tick-1);
        d.Order(t);
        if (t.duplicate) d.Order(t);
        d.Deliver(t);
        d.Trace();
        for (U tick=t.tick;tick<t.tick+10;++tick) d.Tick(tick);
        d.Finish(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace abilityorder
