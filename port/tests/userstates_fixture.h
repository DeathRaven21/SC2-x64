#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct States {
    U i;
    bool Dead(U j) const { return (i>>j)&1; }
    bool Flag(U j,U bit) const { return (i*0x3b7a8c1u)>>(4*j+bit)&1; }
    U Layer(U j) const { return (i+j)%5 ? 4u : (i&1 ? 2u : 12u); }
    U High(U j) const { return U(Flag(j,4))<<13|U(Flag(j,5))<<14; }
};

constexpr char modes[]=R"lua(
local out={}
local function add(x) out[#out+1]=tostring(x) end
for _,t in ipairs({false,{}, {a},{b},{c},{c,a,b,a},{b,c}}) do
    add(GetIsPaused(t))
    add(GetIsAutoMode(t))
    add(GetIsAutoSurfaceMode(t))
    add(GetIsSubmerged(t))
    add(IsHunkered(t))
    add(IsJumping(t))
end
add(select('#',SetAutoMode({c,a,b,c},true)))
add(select('#',SetAutoMode({a,b},false)))
add(select('#',SetAutoSurfaceMode({a,c},0)))
add(select('#',SetAutoSurfaceMode({b,c})))
add(GetIsAutoMode({a,b,c}))
add(GetIsAutoSurfaceMode({c,b,a}))
result=table.concat(out,',')
)lua";

constexpr char calls[]=R"lua(
local a=select('#',ExecLuaInSim('probe',37))
local b=select('#',ExecLuaInSim('probe name longer than 15',{false,42,'ok'}))
local c=select('#',ExecLuaInSim(123,nil))
result=a..b..c
)lua";
} // namespace userlist
