#pragma once
#include "float_fixture.h"
#include <string>

namespace simcore {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"simcorelua line %d\n",line);
        std::abort();
    }
}
inline void Show(U n) { std::printf("%x ",n); }
inline void Message(const char* line) {
    std::putchar('[');
    for (;*line;++line) std::printf("%02x",unsigned(static_cast<unsigned char>(*line)));
    std::putchar(']');
}
inline constexpr const char* init=R"(
unit={code='u'}
second={code='s'}
prop={code='p'}
local function lookup(id)
    local a,b=GetEntityById(id),GetUnitById(id)
    return (a and a.code or '-')..(b and b.code or '-')
end
function begin(i,uid,pid,rid)
    result=table.concat({tostring(CheatsEnabled()),tostring(GetCurrentCommandSource()),
        tostring(IsGameOver()),lookup(uid),lookup(tonumber(uid)),lookup('  +'..uid..'zzz'),
        lookup(uid..'.875'),lookup(pid),lookup(tonumber(pid)),lookup(rid),
        lookup('0x10'),lookup('-42'),lookup(234567),lookup('invalid')},'/')
    local selected=DebugGetSelection()
    assert(type(selected)=='table' and DebugGetSelection()~=selected)
    result=result..'/'
    for _,v in ipairs(selected) do result=result..v.code end
    assert(select('#',GetEntityById(rid))==1)
    assert(select('#',GetCurrentCommandSource())==1)
    if i%3==0 then print() end
    print(string.rep('q',i%27),i,true,false,nil,i/8)
    print('line\nnext\t\003','a%%b','100%')
    if i%7==0 then print('\n\nend\n') end
    local old=tostring
    tostring=function(x) return 'custom' end
    print({},false)
    tostring=old
end
)";
struct Sample {
    U i;
    template<class Add> void Select(const U* ids,Add add) const {
        if (i%11==1) { add(ids[1]); return; } // A non-unit.
        if (i%11==2) { add(ids[2]); return; } // Reserved but not bound.
        if (i&1) add(ids[3]);
        if (i&2) add(ids[0]);
        if (i&4) add(ids[0]+170);
        if (i&8) add(ids[0]);
    }
    U Sender() const { return i%5==3 ? 0xff:i%3; }
    U Source(U j) const { return (i*11+j*5)%31; }
    int Pauses(U j) const { return int((i*7+j*3)%5)-1; }
    int Paused() const { return i%7 ? -1:int(i%3); }
    bool Cheats() const { return i%2; }
    bool Ended() const { return (i&4)!=0; }
    bool Stopped() const { return (i&8)!=0; }
    std::string Probe(const U* ids) const {
        return "begin("+std::to_string(i)+",'"+std::to_string(ids[0])+"','"+
            std::to_string(ids[1])+"','"+std::to_string(ids[2])+"')";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        d.Start(Sample{i});
        for (const char* text:{"assert(select('#',SimRequestPause())==0)","SimRequestPause(7)",
                               "assert(select('#',SimResume())==0)","SimRequestPause()","SimResume()"}) {
            d.Run(text);
            d.Trace();
        }
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace simcore
