#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace skirmopen {
using U=std::uint32_t;
inline constexpr U size=5;
inline std::string UnitVar(U j) { return "u"+std::to_string(j); }
struct Inputs {
    std::uint8_t water[64],land[64];
    float handicap[2]{};
    void Prepare(U i) {
        handicap[0]=i%7 ? (i%3 ? 1.f:-1.f):0.f;
        if (i%37==0) handicap[1]=-0.125f;
        for (U j=0;j<64;++j) {
            water[j]=(i+j)%11 ? (j%8>=3):0xff;
            land[j]=(i+j)%13 ? (j/8<4):0xff;
        }
    }
    void Write(const std::string& text) {
        std::printf("%s %g %g\n",text.c_str(),double(handicap[0]),double(handicap[1]));
    }
};

inline constexpr const char* init=R"lua(
brain,other,expired={},{},{}
local meta={__index=moho.platoon_methods}
pool,group=setmetatable({},meta),setmetatable({},meta)
for i=0,4 do _G['u'..i]={num=i} end
local saved={}
local insert=table.insert
local calls=0
table.insert=function(t,v)
    calls=calls+1
    return insert(t,v)
end
local function inspect(p)
    local values=p:GetPlatoonUnits()
    local text=values==saved[p] and 'same:' or 'new:'
    for i,u in ipairs(values) do text=text..u.num end
    saved[p]=values
    assert(rawequal(values,p:GetPlatoonUnits()))
    return text
end
function sample(i)
    calls=0
    local one,two=inspect(pool),inspect(group)
    local missing=moho.platoon_methods.GetPlatoonUnits
    assert(#missing(expired)==0 and missing(expired)~=missing(expired))
    local x,y=(i%13)-2.75,(i%9)-1.25
    local z,w=(i%8)+0.5,(i%5)*2.25
    local a=SourceAndDestPathableAmphibious(x,y,z,w)
    local b=SourceAndDestPathableLand(x,y,z,w)
    if i%8==0 then SetArmyHandicap(1) else SetArmyHandicap(1,(i%9-4)/8) end
    result=table.concat({i,one,two,calls,tostring(a),tostring(b)},' ')
end
)lua";

template<class D> int Cases(int argc,char** argv) {
    D test;
    auto n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) test.Trial(i);
    return 0;
}
} // namespace skirmopen