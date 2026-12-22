#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mauitest {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"maui fixture line %d\n",line);std::abort(); }
}
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline float Float(U u) { float x;std::memcpy(&x,&u,4);return x; }

// Supply a separate callable cache for each layout variable. No filesystem
// access or game UI initialization is needed for synthetic controls.
inline constexpr char intro[]=R"(
result=''
function emit(s) result=result..s end
function import(path)
    assert(path=='/lua/system/lazyvar.lua')
    return {Create=function(n)
        assert(n==0)
        local mt={}
        mt.__index=mt
        function mt:SetValue(v) self[1]=v end
        function mt:__call() return self[1] end
        return setmetatable({n},mt)
    end}
end
function box(c,x,y,w,h,d)
    c.Left:SetValue(x)
    c.Top:SetValue(y)
    c.Width:SetValue(w)
    c.Height:SetValue(h)
    c.Right:SetValue(x+w)
    c.Bottom:SetValue(y+h)
    c.Depth:SetValue(d)
end
)";
} // namespace mauitest
