#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace uiframes {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char setup[]=R"(
first={id='a'}
second={id='b'}
function import(path) return {Create=function(n) return {n} end} end
function capture(...)
    local count=select('#',...)
    result=result..'/'..count
    for i=1,count do
        local v=select(i,...)
        result=result..':'..(type(v)=='table' and v.id or tostring(v))
    end
end
)";
constexpr const char script[]=R"(
result=''
capture(GetNumRootFrames(-42))
local function empty(fn)
    local n=select('#',fn())
    local ret=fn()
    capture(n,type(ret),ret==fn)
end
empty(GetNumRootFrames)
empty(GetFrame)
capture(GetFrame(0))
capture(GetFrame(1.7))
capture(GetFrame('2'))
capture(GetFrame(false))
capture(GetFrame(nil))
capture(GetFrame(0,13))
capture(ClearFrame(1.5))
capture(ClearFrame(nil))
capture(ClearFrame())
capture(ClearFrame(-3.2,1))
capture(ClearFrame('2'))
capture(ExitApplication())
capture(ExitGame())
capture(RestartSession())
)";
struct Trial {
    U i;
    bool Ready() const { return i/19%3!=0; }
    int Phase() const { return int(i%19)-3; }
    bool Restart() const { return i/19%2; }
    U Count() const { return 3+i%3; }
    U Slot(U index) const { return (i/5+index)%4; }
};
inline void Clear(int head) { std::printf(" c%d",head); }
inline void Exit() { std::printf(" exit"); }
inline void Quit(int reason,bool now) { std::printf(" quit(%d,%d)",reason,now); }
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        d.Run({i});
    }
    return 0;
}
} // namespace uiframes
