#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mauilazy {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"mauilazy line %d\n",line);std::abort(); }
}
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline constexpr char script[]=R"(
reads=0
writes=0
imports=0
function import(path)
    assert(path=="/lua/system/lazyvar.lua")
    imports=imports+1
    return {Create=function(initial)
        assert(initial==0)
        local mt={}
        function mt:__index(k)
            if k==1 then return self.default end
            return mt[k]
        end
        function mt:__call()
            reads=reads+1
            if self.fail then error('compute') end
            return self.computed
        end
        function mt:SetValue(n)
            writes=writes+1
            if self.readonly then error('write') end
            self[1]=n
        end
        result=setmetatable({initial},mt)
        return result
    end}
end
)";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Driver d;
    d.Run(script);
    for (U i=0;i<count;++i) {
        d.Create();
        std::printf("%u %08x",i,Bits(d.Get()));
        d.Set((float(i)-96.f)*.125f);
        std::printf(" %08x",Bits(d.Get()));
        constexpr const char* changes[]{
            "result[1]=nil result.computed=42.5",
            "result[1]='13' result.computed=2",
            "result[1]=false result.computed=3",
            "result[1]=nil result.fail=true",
            "result[1]=nil result.computed='21'",
            "result[1]=nil result.default=11 result.computed=9",
            "result[1]=nil result.readonly=true result.computed=-20",
            "result[1]=nil result.computed=false",
            "result[1]=-1 result.readonly=true",
        };
        d.Run(changes[i%9]);
        std::printf(" %08x",Bits(d.Get()));
        d.Set(-.5f*float(i+1));
        std::printf(" %08x",Bits(d.Get()));
        d.Run("trace=imports..'/'..reads..'/'..writes");
        std::printf(" %s\n",d.Trace().c_str());
    }
    return 0;
}
} // namespace mauilazy
