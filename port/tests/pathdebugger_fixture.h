#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace pathdebugger {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Describe(const char* name,const char* category,const char* help) {
    std::printf("[%s][%s][%s]\n",name,category,help);
}

constexpr const char script[]=R"(
local destroy = moho.PathDebugger_methods.Destroy
assert(type(destroy)=='function')
local function status(value,expected)
    local ok,err=pcall(destroy,value)
    assert(not ok and string.find(err,expected,1,true))
end
wrong={}
function badtype() status(wrong,"Incorrect type of game object") end
function start(n)
    status({},'Expected a game object')
    objects={}
    for j=1,n do
        local t={index=j}
        objects[j]=_c_CreatePathDebugger(t,{ignored=true})
        assert(rawequal(t,objects[j]) and t._c_object~=nil and not IsDestroyed(t))
    end
    first=objects[1]
end
function finish(n,step)
    for k=1,n do
        local i=step==0 and k or (n-k+1)
        local t=objects[i]
        assert(t.index==i and not IsDestroyed(t))
        if k%2==1 then destroy(t) else destroy(t._c_object) end
        assert(IsDestroyed(t))
        status(t,'Game object has been destroyed')
    end
end
)";
template<class T> int Run(int count) {
    for (int i=0;i<count;++i) {
        T test;
        test.Exec(script);
        test.WrongType();
        U n=1+(i*7)%17;
        char cmd[64];
        std::snprintf(cmd,sizeof(cmd),"start(%u)",n);
        test.Exec(cmd);
        std::printf("%d %u %u ",i,n,test.Count());
        test.Probe();
        std::snprintf(cmd,sizeof(cmd),"finish(%u,%d)",n,i&1);
        test.Exec(cmd);
        std::printf(" %u %d\n",test.Count(),test.Top());
        Check(test.Count()==0 && test.Top()==0);
    }
    return 0;
}
} // namespace pathdebugger
