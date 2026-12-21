#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace ornamentlua {
using U=unsigned;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"ornamentlua line %u\n",line); std::abort(); }
}
inline bool Resolve(const std::string& id) {
    std::printf("mesh[%s] ",id.c_str());
    return id!="/effects/missing";
}
inline void Describe(unsigned id,unsigned bone,unsigned scale,unsigned extra,unsigned flags) {
    std::printf("%u.%d.%08x.%08x.%04x ",id,int(bone),scale,extra,flags);
}
constexpr auto script=R"lua(
local m=moho.entity_methods
local function note(...)
    result=result..select('#',...)..'/'..tostring((...))..','
    return ...
end
function begin(n)
    result=''
    note(m.AttachOrnament(actor,'/effects/missing','root',1))
    a=note(m.AttachOrnament(actor,'/Effects/HunkerShield_mesh','-2',n%15*.125))
    b=note(m.AttachOrnament(actor,'/effects\\test','root',n%3==0 and '2' or n-30))
    c=note(m.AttachOrnament(actor,'DEFAULT','0'))
end
function change()
    note(m.RemoveOrnament(actor,b+.5))
    note(m.RemoveOrnament(actor,b))
    note(m.RemoveOrnament(actor,0))
end
function finish()
    note(m.RemoveOrnament(actor,a))
    note(m.RemoveOrnament(actor,c))
end
)lua";
template<class Driver> int Run(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):1024;
    Driver::Setup();
    {
        Driver d;
        for (unsigned i=0;i<n;++i) {
            d.Script("begin("+std::to_string(i)+")");d.Show();
            d.Script("change()");d.Show();
            d.Script("finish()");d.Show();
            std::puts(d.Result().c_str());
        }
    }
    Driver::Done();
    return 0;
}
} // namespace ornamentlua