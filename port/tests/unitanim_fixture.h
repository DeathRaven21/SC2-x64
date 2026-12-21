#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace unitanim {
using U=std::uint32_t;
constexpr const char* init=R"lua(
brain,other={},{}
actor=setmetatable({},{__index=unit_methods})
function play(i,pass)
    local layer=i%2==0 and 'Base' or 'Override'
    local alt=i%2==0 and 'Override' or 'Base'
    if pass==0 then
        actor:PushAnimSet(false)
        actor:PushAnimPack('walk',i%3==0 and 'MISSING' or 'DIR/Raw',layer)
        actor:PushAnimSet({walk='dir/other',attack=false},layer)
        actor:PushAnimSet({attack='Dir/Pack'},alt)
        actor:PushAnimPack('unknown','dir/other',alt)
    elseif pass==1 then
        actor:PushAnimSet({walk='dir/other',attack={}},alt)
        actor:PopAnimPack('attack',alt)
        actor:PushAnimPack('attack','dir/other',layer)
    elseif pass==2 then
        actor:PopAnimSet(alt)
        actor:PushAnimSet({attack='Dir/Pack'},layer)
    else
        actor:PopAnimSet(layer)
        actor:PopAnimPack('absent',alt)
    end
    local events={'Walk','Fly','OnWalk','OnDeath','OnIdle','',false,57}
    local name=events[(i+pass)%8+1]
    if i%3==0 then
        actor:SendAnimEvent(name)
    elseif i%3==1 then
        actor:SendAnimEvent(name,pass)
    else
        actor:SendAnimEvent(name,'ignored','extra')
    end
end
)lua";
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        Driver d(i);
        d.map.Declare("walk");
        d.map.Declare("attack");
        for (U j=0;j<4;++j) {
            d.Play("play("+std::to_string(i)+","+std::to_string(j)+")");
            d.map.Trace("walk");
            d.map.Trace("attack");
            d.fsm.Trace();
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace unitanim
