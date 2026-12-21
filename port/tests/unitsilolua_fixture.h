#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace unitsilolua {
using U=std::uint32_t;
constexpr auto init=R"(
brain,other,actor={},{},{}
local slots={'Tactical','AntiNuke','Nuke'}
local args={0,1,-2,3.75,-18.125,'57','-4.5','bad',false,2147483648,-2147483648}
local i=0
function sample()
    local m=unit_methods
    local name=slots[1+i%3]..'SiloAmmo'
    local change=(math.floor(i/3)%2==0 and 'Give' or 'Remove')..name
    local function counts()
        local a={}
        for n,key in ipairs(slots) do
            local count=m['Get'..key..'SiloAmmoCount']
            assert(select('#',count(actor))==1)
            a[n]=count(actor)
        end
        return table.concat(a,',')
    end
    result=counts()
    local arg=1+math.floor(i/6)%12
    assert(select('#',m[change](actor,args[arg]))==0)
    result=result..'/'..counts()
    if math.mod(i,5)~=1 then
        assert(select('#',m.StopSiloBuild(actor))==0)
    end
    i=i+1
end
)";
struct Trial {
    bool present;
    U ammo[3];
    explicit Trial(U i) : present(i%7!=2) {
        for (U j=0;j<3;++j) {
            U k=i+11*j;
            ammo[j]=i%5==0 ? 0x7fffffffu-(k%9) : i%5==1 ? 0x80000000u+(k%9):k%93;
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitsilolua
