#pragma once
#include "float_fixture.h"
#include <string>

namespace unittargetlua {
using U=std::uint32_t;
constexpr auto init=R"(
brain,other,actor,cargo,blip={},{},{},{},{}
local events=0
function cargo:OnAddToStorage(unit)
    assert(self==cargo and unit==actor)
    events=events+1
end
function sample()
    local m=unit_methods
    events=0
    local a=m.GetBlip(actor,1)
    local b=m.GetBlip(actor,'ARMY_1')
    assert(a==b and (a==nil or a==blip))
    assert(select('#',m.GetBlip(cargo,1))==1 and m.GetBlip(cargo,1)==nil)
    local slot=m.TransportHasSpaceFor(actor,cargo)
    local ok=m.TransportHasAvailableStorage(actor,cargo)
    local add=m.TransportAddUnitToStorage(actor,cargo)
    assert(ok==add and events==(add and 1 or 0))
    result=tostring(a==blip)..' '..tostring(slot)..' '..tostring(ok)..' '..events..
        ' '..tostring(m.TransportHasAvailableStorage(actor,cargo))
end
)";
struct Trial {
    bool carrier,found,canLoad,teleporter;
    int size,used,reserved,capacity;
    float time;
    explicit Trial(U i) : carrier(i%5!=0),found(i&1),canLoad(i&2),teleporter(i&4),
        size(int((i/2)%7)-1),used(int(i%3)),reserved(int((i/5)%4)),capacity(int((i/11)%11)),
        time(i&8 ? .75f:-1.f) {}
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unittargetlua
