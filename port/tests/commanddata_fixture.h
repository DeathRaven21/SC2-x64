#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
struct CapPlan {
    Plan p;
    U commands[3],toggles[3],army,blocked[3],build[4];
    bool available[3];
    explicit CapPlan(U n):p(n),army(n%6?255u-(n*17%64):0xffu) {
        for (U i=0;i<4;++i) {
            p.types[i]=((n>>i)&1) ? 29 : 2;
            build[i]=((n*79u+i*19)&255u) | (3u<<i);
        }
        for (U i=0;i<3;++i) {
            auto& u=p.units[i];
            u.category=i;
            u.queued=true;
            u.selected=false;
            u.count=0;
            if (n%3) {
                u.orders[u.count++]=n%4;
                if (n%5) u.orders[u.count++]=(n+i+1)%4;
            }
            commands[i]=(1u<<((n+i*5)%32)) | (i==1 ? n*0x3c7be41u : 0u);
            toggles[i]=(1u<<((n+i)%11)) | ((n*i*83)&511u);
            available[i]=(n+i)%9!=3;
            blocked[i]=(n*(37+i))&63u;
        }
    }
};

constexpr const char* initialize=R"lua(
a={} b={} c={} expired={}
function getData(units)
    local caps,toggles,category=GetUnitCommandData(units)
    assert(type(caps)=='table' and type(toggles)=='table' and type(category)=='userdata')
    local names=EntityCategoryGetUnitList(category)
    assert(EntityCategoryEmpty(category)==(#names==0))
    result=table.concat(caps,',')..'/'..table.concat(toggles,',')..'/'..table.concat(names,',')
end
)lua";
inline std::string Query(U n) {
    constexpr const char* groups[]={"a","b","c","a,b","c,b","a,b,c","b,c,a","a,a,c","",
                                    "expired","c,expired","b,a,expired","a,c,b,a"};
    return std::string("getData({")+groups[n%13]+"})";
}
} // namespace worldselect
